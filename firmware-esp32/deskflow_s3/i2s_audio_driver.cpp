#include "i2s_audio_driver.h"
#include <string.h>
#if defined(ESP32)
#include <driver/gpio.h>
#endif

AudioFormatConfig I2sAudioDriver::sanitizeConfig(const AudioFormatConfig& raw) {
  AudioFormatConfig cfg = raw;
  if (cfg.sampleRate < 8000 || cfg.sampleRate > 48000) {
    cfg.sampleRate = DESKFLOW_AUDIO_SAMPLE_RATE;
  }
  if (cfg.bitsPerSample != 16 && cfg.bitsPerSample != 24 && cfg.bitsPerSample != 32) {
    cfg.bitsPerSample = 16;
  }
  if (cfg.channels != 1 && cfg.channels != 2) {
    cfg.channels = 1;
  }
  if (cfg.dmaBufCount < 2 || cfg.dmaBufCount > 16) {
    cfg.dmaBufCount = DESKFLOW_AUDIO_DMA_BUF_COUNT;
  }
  if (cfg.dmaBufLen < 64 || cfg.dmaBufLen > 1024) {
    cfg.dmaBufLen = DESKFLOW_AUDIO_DMA_BUF_LEN;
  }
  size_t bytesPerFrame = static_cast<size_t>(cfg.channels) * (cfg.bitsPerSample / 8U);
  if (bytesPerFrame == 0) bytesPerFrame = 2;
  uint16_t maxFramesPerDesc = static_cast<uint16_t>(4092U / bytesPerFrame);
  if (cfg.dmaBufLen > maxFramesPerDesc) {
    cfg.dmaBufLen = maxFramesPerDesc;
  }
  return cfg;
}

void I2sAudioDriver::ensureAmpPinSafeLow() {
#if defined(ESP32)
  const auto pin = static_cast<gpio_num_t>(I2S_AMP_EN_PIN);
  gpio_set_level(pin, I2S_AMP_ACTIVE_HIGH ? 0 : 1);
#endif
  pinMode(I2S_AMP_EN_PIN, OUTPUT);
  digitalWrite(I2S_AMP_EN_PIN, I2S_AMP_ACTIVE_HIGH ? LOW : HIGH);
  _ampEnabled = false;
}

bool I2sAudioDriver::begin(const AudioFormatConfig& cfg) {
  ensureAmpPinSafeLow();
  _config = sanitizeConfig(cfg);

#if !DESKFLOW_ENABLE_AUDIO
  _initialized = false;
  return false;
#else
  if (_initialized) {
    end();
  }

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  i2s_chan_config_t chanCfg = I2S_CHANNEL_DEFAULT_CONFIG(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT), I2S_ROLE_MASTER);
  chanCfg.dma_desc_num = _config.dmaBufCount;
  chanCfg.dma_frame_num = _config.dmaBufLen;
  chanCfg.auto_clear = true; // Zeros on empty descriptors; underrun is counted in on_sent.

  if (i2s_new_channel(&chanCfg, &_txHandle, nullptr) != ESP_OK) {
    _txHandle = nullptr;
    _initialized = false;
    return false;
  }

  i2s_data_bit_width_t bitWidth = I2S_DATA_BIT_WIDTH_16BIT;
  if (_config.bitsPerSample == 24) bitWidth = I2S_DATA_BIT_WIDTH_24BIT;
  else if (_config.bitsPerSample == 32) bitWidth = I2S_DATA_BIT_WIDTH_32BIT;

  i2s_slot_mode_t slotMode = (_config.channels == 2) ? I2S_SLOT_MODE_STEREO : I2S_SLOT_MODE_MONO;

  i2s_std_config_t stdCfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(_config.sampleRate),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(bitWidth, slotMode),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = static_cast<gpio_num_t>(I2S_BCLK_PIN),
      .ws = static_cast<gpio_num_t>(I2S_LRCLK_PIN),
      .dout = static_cast<gpio_num_t>(I2S_DOUT_PIN),
      .din = I2S_GPIO_UNUSED,
      .invert_flags = {
        .mclk_inv = false,
        .bclk_inv = false,
        .ws_inv = false
      }
    }
  };
  stdCfg.slot_cfg.slot_mask = (_config.channels == 1) ? I2S_STD_SLOT_LEFT : I2S_STD_SLOT_BOTH;

  if (i2s_channel_init_std_mode(_txHandle, &stdCfg) != ESP_OK) {
    i2s_del_channel(_txHandle);
    _txHandle = nullptr;
    _initialized = false;
    return false;
  }

  _queuedBytes = 0;
  _underrunCount = 0;
  _dmaSentCount = 0;
  _underrunCallbackArmed = false;
  i2s_event_callbacks_t cbs = {};
  cbs.on_sent = &I2sAudioDriver::onDmaSent;
  if (i2s_channel_register_event_callback(_txHandle, &cbs, this) == ESP_OK) {
    _underrunCallbackArmed = true;
  }

  if (i2s_channel_enable(_txHandle) != ESP_OK) {
    i2s_del_channel(_txHandle);
    _txHandle = nullptr;
    _initialized = false;
    return false;
  }
#else
  i2s_bits_per_sample_t bps = I2S_BITS_PER_SAMPLE_16BIT;
  if (_config.bitsPerSample == 24) bps = I2S_BITS_PER_SAMPLE_24BIT;
  else if (_config.bitsPerSample == 32) bps = I2S_BITS_PER_SAMPLE_32BIT;

  i2s_config_t i2sCfg = {};
  i2sCfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
  i2sCfg.sample_rate = _config.sampleRate;
  i2sCfg.bits_per_sample = bps;
  i2sCfg.channel_format = (_config.channels == 2) ? I2S_CHANNEL_FMT_RIGHT_LEFT : I2S_CHANNEL_FMT_ONLY_LEFT;
  i2sCfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  i2sCfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  i2sCfg.dma_buf_count = _config.dmaBufCount;
  i2sCfg.dma_buf_len = _config.dmaBufLen;
  i2sCfg.use_apll = false;
  i2sCfg.tx_desc_auto_clear = true;
  i2sCfg.fixed_mclk = 0;

  if (i2s_driver_install(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT), &i2sCfg, 0, nullptr) != ESP_OK) {
    _initialized = false;
    return false;
  }

  i2s_pin_config_t pinCfg = {};
  pinCfg.mck_io_num = I2S_PIN_NO_CHANGE;
  pinCfg.bck_io_num = I2S_BCLK_PIN;
  pinCfg.ws_io_num = I2S_LRCLK_PIN;
  pinCfg.data_out_num = I2S_DOUT_PIN;
  pinCfg.data_in_num = I2S_PIN_NO_CHANGE;

  if (i2s_set_pin(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT), &pinCfg) != ESP_OK) {
    i2s_driver_uninstall(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT));
    _initialized = false;
    return false;
  }
  i2s_zero_dma_buffer(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT));
  _underrunCallbackArmed = false;
#endif

  _queuedBytes = 0;
  _underrunCount = 0;
  _dmaSentCount = 0;
  _initialized = true;
  return true;
#endif
}

#if DESKFLOW_ENABLE_AUDIO && defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
bool IRAM_ATTR I2sAudioDriver::onDmaSent(i2s_chan_handle_t, i2s_event_data_t* event, void* userCtx) {
  auto* self = static_cast<I2sAudioDriver*>(userCtx);
  if (self == nullptr) return false;
  const size_t n = (event != nullptr) ? event->size : 0;
  self->_dmaSentCount++;
  if (n == 0) return false;
  if (self->_queuedBytes >= n) {
    self->_queuedBytes -= n;
  } else {
    self->_queuedBytes = 0;
    if (self->_ampEnabled) {
      self->_underrunCount++;
    }
  }
  return false;
}
#endif

void I2sAudioDriver::end() {
  setAmplifierEnabled(false);

#if DESKFLOW_ENABLE_AUDIO
  if (!_initialized) return;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  if (_txHandle != nullptr) {
    i2s_channel_disable(_txHandle);
    i2s_del_channel(_txHandle);
    _txHandle = nullptr;
  }
#else
  i2s_driver_uninstall(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT));
#endif
#endif
  _initialized = false;
}

bool I2sAudioDriver::reconfigure(const AudioFormatConfig& cfg) {
  end();
  return begin(cfg);
}

size_t I2sAudioDriver::writeSamples(const void* data, size_t byteCount, uint32_t maxWaitMs) {
#if !DESKFLOW_ENABLE_AUDIO
  (void)data;
  (void)byteCount;
  (void)maxWaitMs;
  return 0;
#else
  if (!_initialized || data == nullptr || byteCount == 0) return 0;
  size_t written = 0;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  if (_txHandle == nullptr) return 0;
  esp_err_t err = i2s_channel_write(_txHandle, data, byteCount, &written, maxWaitMs);
  if (err != ESP_OK && err != ESP_ERR_TIMEOUT) { end(); return 0; }
#else
  TickType_t waitTicks = (maxWaitMs == 0) ? 0 : pdMS_TO_TICKS(maxWaitMs);
  esp_err_t err = i2s_write(static_cast<i2s_port_t>(DESKFLOW_AUDIO_I2S_PORT), data, byteCount, &written, waitTicks);
  if (err != ESP_OK && err != ESP_ERR_TIMEOUT) { end(); return 0; }
#endif
  if (written > 0) {
    _queuedBytes += written;
  }
  return written;
#endif
}

size_t I2sAudioDriver::writeSilenceFrames(size_t frameCount) {
#if !DESKFLOW_ENABLE_AUDIO
  (void)frameCount;
  return 0;
#else
  if (!_initialized || frameCount == 0) return 0;
  uint8_t zeros[256];
  memset(zeros, 0, sizeof(zeros));

  size_t bytesPerFrame = static_cast<size_t>(_config.channels) * (_config.bitsPerSample / 8U);
  if (bytesPerFrame == 0) bytesPerFrame = 2;
  size_t remaining = frameCount * bytesPerFrame;
  size_t totalWritten = 0;

  while (remaining > 0) {
    size_t chunk = (remaining > sizeof(zeros)) ? sizeof(zeros) : remaining;
    size_t w = writeSamples(zeros, chunk, 0);
    totalWritten += w;
    if (w < chunk) break;
    remaining -= chunk;
  }
  return totalWritten;
#endif
}

void I2sAudioDriver::setAmplifierEnabled(bool enabled) {
#if DESKFLOW_ENABLE_EXTERNAL_SPEAKER && DESKFLOW_ENABLE_AUDIO
  bool active = enabled && _initialized;
  digitalWrite(I2S_AMP_EN_PIN,
               (active == (I2S_AMP_ACTIVE_HIGH != 0)) ? HIGH : LOW);
  _ampEnabled = active;
#else
  (void)enabled;
  _ampEnabled = false;
#endif
}
