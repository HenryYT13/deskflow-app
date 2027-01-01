#include "s3_display_manager.h"
#include <string.h>

// ---------------- S3PsramCanvas ----------------

S3PsramCanvas::S3PsramCanvas() : Adafruit_GFX(WIDTH_PX, HEIGHT_PX) {}

S3PsramCanvas::~S3PsramCanvas() {
  releaseBuffer();
}

bool S3PsramCanvas::allocateBuffer() {
  if (_buffer != nullptr) return true;
#if DESKFLOW_ENABLE_PSRAM_FRAMEBUFFER
  _buffer = static_cast<uint16_t*>(
      MemoryManager::allocatePSRAM(FRAME_BYTES, false, "tft_front_fb"));
#endif
  if (_buffer != nullptr) {
    ::memset(_buffer, 0, FRAME_BYTES);
    return true;
  }
  return false;
}

void S3PsramCanvas::releaseBuffer() {
  if (_buffer != nullptr) {
    MemoryManager::free(_buffer);
    _buffer = nullptr;
  }
}

void S3PsramCanvas::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (_buffer == nullptr) return;
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;

  // Respect Adafruit_GFX rotation mapping if rotated, fast-path rotation 0
  int16_t tx = x;
  int16_t ty = y;
  switch (rotation) {
    case 1:
      tx = WIDTH_PX - 1 - y;
      ty = x;
      break;
    case 2:
      tx = WIDTH_PX - 1 - x;
      ty = HEIGHT_PX - 1 - y;
      break;
    case 3:
      tx = y;
      ty = HEIGHT_PX - 1 - x;
      break;
    default:
      break;
  }
  if (tx < 0 || ty < 0 || tx >= WIDTH_PX || ty >= HEIGHT_PX) return;
  _buffer[static_cast<size_t>(ty) * WIDTH_PX + tx] = color;
}

void S3PsramCanvas::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  if (_buffer == nullptr || w <= 0 || h <= 0) return;
  if (rotation != 0) {
    Adafruit_GFX::fillRect(x, y, w, h, color);
    return;
  }
  int32_t x0 = x;
  int32_t y0 = y;
  int32_t x1 = x0 + w;
  int32_t y1 = y0 + h;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > WIDTH_PX) x1 = WIDTH_PX;
  if (y1 > HEIGHT_PX) y1 = HEIGHT_PX;
  if (x0 >= x1 || y0 >= y1) return;

  for (int32_t row = y0; row < y1; ++row) {
    uint16_t* dst = &_buffer[static_cast<size_t>(row) * WIDTH_PX + x0];
    int32_t count = x1 - x0;
    for (int32_t i = 0; i < count; ++i) {
      dst[i] = color;
    }
  }
}

void S3PsramCanvas::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  fillRect(x, y, w, 1, color);
}

void S3PsramCanvas::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  fillRect(x, y, 1, h, color);
}

void S3PsramCanvas::fillScreen(uint16_t color) {
  if (_buffer == nullptr) return;
  uint32_t packed = (static_cast<uint32_t>(color) << 16) | color;
  uint32_t* p32 = reinterpret_cast<uint32_t*>(_buffer);
  size_t pairs = FRAME_PIXELS / 2U;
  for (size_t i = 0; i < pairs; ++i) {
    p32[i] = packed;
  }
}

void S3PsramCanvas::drawRGBBitmapFast(int16_t x, int16_t y, const uint16_t* bitmap, int16_t w, int16_t h) {
  if (_buffer == nullptr || bitmap == nullptr || w <= 0 || h <= 0) return;
  if (rotation != 0) {
    drawRGBBitmap(x, y, const_cast<uint16_t*>(bitmap), w, h);
    return;
  }
  int32_t x0 = x;
  int32_t y0 = y;
  int32_t srcX = 0;
  int32_t srcY = 0;
  int32_t copyW = w;
  int32_t copyH = h;
  if (x0 < 0) { srcX = -x0; copyW += x0; x0 = 0; }
  if (y0 < 0) { srcY = -y0; copyH += y0; y0 = 0; }
  if (x0 + copyW > WIDTH_PX) copyW = WIDTH_PX - x0;
  if (y0 + copyH > HEIGHT_PX) copyH = HEIGHT_PX - y0;
  if (copyW <= 0 || copyH <= 0) return;

  for (int32_t r = 0; r < copyH; ++r) {
    uint16_t* dst = &_buffer[static_cast<size_t>(y0 + r) * WIDTH_PX + x0];
    const uint16_t* src = &bitmap[static_cast<size_t>(srcY + r) * w + srcX];
    ::memcpy(dst, src, static_cast<size_t>(copyW) * sizeof(uint16_t));
  }
}

// ---------------- S3DisplayManager ----------------

S3DisplayManager::~S3DisplayManager() {
  end();
}

bool S3DisplayManager::begin(Adafruit_ST7789* hwTft) {
  end();
  _hwTft = hwTft;
  _doubleBuffered = false;

#if DESKFLOW_ENABLE_PSRAM_FRAMEBUFFER
  if (MemoryManager::isPSRAMAvailable() && _canvas.allocateBuffer()) {
    _prevFrame = static_cast<uint16_t*>(
        MemoryManager::allocatePSRAM(S3PsramCanvas::FRAME_BYTES, false, "tft_prev_fb"));
    _bounceBuf = static_cast<uint16_t*>(
        MemoryManager::allocateInternal(
            static_cast<size_t>(S3PsramCanvas::WIDTH_PX) * BOUNCE_ROWS * sizeof(uint16_t),
            true,
            "tft_dma_bounce"));

    if (_prevFrame != nullptr && _bounceBuf != nullptr) {
      ::memset(_prevFrame, 0xA5, S3PsramCanvas::FRAME_BYTES);
      _doubleBuffered = true;
      _forceFullNext = true;
      _dirtyPending = true;
      return true;
    }
  }
#endif

  // Graceful fallback to direct ST7789 drawing if PSRAM is absent or allocation fails
  end();
  _hwTft = hwTft;
  return false;
}

void S3DisplayManager::end() {
  _canvas.releaseBuffer();
  if (_prevFrame != nullptr) {
    MemoryManager::free(_prevFrame);
    _prevFrame = nullptr;
  }
  if (_bounceBuf != nullptr) {
    MemoryManager::free(_bounceBuf);
    _bounceBuf = nullptr;
  }
  _doubleBuffered = false;
}

Adafruit_GFX* S3DisplayManager::renderTarget() {
  if (_doubleBuffered && _canvas.hasBuffer()) {
    return &_canvas;
  }
  return _hwTft;
}

void S3DisplayManager::forceFullPresent() {
  _forceFullNext = true;
  _dirtyPending = true;
}

bool S3DisplayManager::flushBand(int16_t minX, int16_t yStart, int16_t spanW, int16_t spanH) {
  if (_hwTft == nullptr || !_canvas.hasBuffer() || _bounceBuf == nullptr) return false;
  if (spanW <= 0 || spanH <= 0 || spanH > static_cast<int16_t>(BOUNCE_ROWS)) return false;

  const uint16_t* src = _canvas.buffer();
  for (int16_t r = 0; r < spanH; ++r) {
    const uint16_t* rowSrc = &src[static_cast<size_t>(yStart + r) * S3PsramCanvas::WIDTH_PX + minX];
    uint16_t* rowDst = &_bounceBuf[static_cast<size_t>(r) * spanW];
    ::memcpy(rowDst, rowSrc, static_cast<size_t>(spanW) * sizeof(uint16_t));
    if (_prevFrame != nullptr) {
      uint16_t* prevRow = &_prevFrame[static_cast<size_t>(yStart + r) * S3PsramCanvas::WIDTH_PX + minX];
      ::memcpy(prevRow, rowSrc, static_cast<size_t>(spanW) * sizeof(uint16_t));
    }
  }

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  bool locked = false;
  if (_spiMutex != nullptr) {
    locked = (xSemaphoreTake(_spiMutex, pdMS_TO_TICKS(250)) == pdTRUE);
    if (!locked) {
      ++_stats.spiLockTimeouts;
      return false;
    }
  }
#endif
  _hwTft->drawRGBBitmap(minX, yStart, _bounceBuf, spanW, spanH);
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (locked) xSemaphoreGive(_spiMutex);
#endif
  return true;
}

bool S3DisplayManager::present(bool forceFull) {
  if (!_doubleBuffered || _hwTft == nullptr || !_canvas.hasBuffer() || _prevFrame == nullptr) {
    return false;
  }

  unsigned long startMs = millis();
  bool doFull = forceFull || _forceFullNext;
  _forceFullNext = false;
  _dirtyPending = false;

  const uint16_t* cur = _canvas.buffer();
  uint32_t dirtyRows = 0;
  uint32_t dirtyPixels = 0;

  if (doFull) {
    for (int16_t y = 0; y < S3PsramCanvas::HEIGHT_PX; y += static_cast<int16_t>(BOUNCE_ROWS)) {
      int16_t rows = S3PsramCanvas::HEIGHT_PX - y;
      if (rows > static_cast<int16_t>(BOUNCE_ROWS)) rows = static_cast<int16_t>(BOUNCE_ROWS);
      flushBand(0, y, S3PsramCanvas::WIDTH_PX, rows);
    }
    dirtyRows = S3PsramCanvas::HEIGHT_PX;
    dirtyPixels = S3PsramCanvas::FRAME_PIXELS;
  } else {
    // Group dirty rows into bands up to BOUNCE_ROWS tall with tight horizontal bounds
    int16_t bandY0 = -1;
    int16_t bandY1 = -1;
    int16_t bandMinX = S3PsramCanvas::WIDTH_PX;
    int16_t bandMaxX = -1;

    for (int16_t y = 0; y < S3PsramCanvas::HEIGHT_PX; ++y) {
      size_t rowOff = static_cast<size_t>(y) * S3PsramCanvas::WIDTH_PX;
      const uint32_t* cur32 = reinterpret_cast<const uint32_t*>(&cur[rowOff]);
      const uint32_t* prev32 = reinterpret_cast<const uint32_t*>(&_prevFrame[rowOff]);

      int16_t rowMinX = S3PsramCanvas::WIDTH_PX;
      int16_t rowMaxX = -1;
      constexpr int16_t PAIRS = S3PsramCanvas::WIDTH_PX / 2;
      for (int16_t p = 0; p < PAIRS; ++p) {
        if (cur32[p] != prev32[p]) {
          int16_t px = p * 2;
          if (px < rowMinX) rowMinX = px;
          rowMaxX = px + 1;
        }
      }

      if (rowMaxX >= rowMinX) {
        ++dirtyRows;
        if (bandY0 < 0) {
          bandY0 = y;
          bandY1 = y;
          bandMinX = rowMinX;
          bandMaxX = rowMaxX;
        } else if ((y - bandY0) < static_cast<int16_t>(BOUNCE_ROWS)) {
          bandY1 = y;
          if (rowMinX < bandMinX) bandMinX = rowMinX;
          if (rowMaxX > bandMaxX) bandMaxX = rowMaxX;
        } else {
          int16_t spanW = bandMaxX - bandMinX + 1;
          int16_t spanH = bandY1 - bandY0 + 1;
          flushBand(bandMinX, bandY0, spanW, spanH);
          dirtyPixels += static_cast<uint32_t>(spanW) * spanH;

          bandY0 = y;
          bandY1 = y;
          bandMinX = rowMinX;
          bandMaxX = rowMaxX;
        }
      } else if (bandY0 >= 0) {
        int16_t spanW = bandMaxX - bandMinX + 1;
        int16_t spanH = bandY1 - bandY0 + 1;
        flushBand(bandMinX, bandY0, spanW, spanH);
        dirtyPixels += static_cast<uint32_t>(spanW) * spanH;
        bandY0 = -1;
      }
    }

    if (bandY0 >= 0) {
      int16_t spanW = bandMaxX - bandMinX + 1;
      int16_t spanH = bandY1 - bandY0 + 1;
      flushBand(bandMinX, bandY0, spanW, spanH);
      dirtyPixels += static_cast<uint32_t>(spanW) * spanH;
    }
  }

  ++_stats.totalFlushes;
  if (dirtyRows == 0) {
    ++_stats.skippedCleanFlushes;
  }
  _stats.lastDirtyRows = dirtyRows;
  _stats.lastDirtyPixels = dirtyPixels;
  _stats.lastFlushMs = static_cast<uint32_t>(millis() - startMs);
  if (_stats.lastFlushMs > _stats.maxFlushMs) {
    _stats.maxFlushMs = _stats.lastFlushMs;
  }
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  static unsigned long lastReportMs = 0;
  if (millis() - lastReportMs >= 30000UL) {
    lastReportMs = millis();
    Serial.printf("[DISP] flushes=%lu skipped=%lu rows=%lu pixels=%lu last_ms=%lu\n",
                  static_cast<unsigned long>(_stats.totalFlushes),
                  static_cast<unsigned long>(_stats.skippedCleanFlushes),
                  static_cast<unsigned long>(_stats.lastDirtyRows),
                  static_cast<unsigned long>(_stats.lastDirtyPixels),
                  static_cast<unsigned long>(_stats.lastFlushMs));
  }
#endif
  return true;
}

size_t S3DisplayManager::encodeRleFrame(uint8_t* outBuf, size_t maxBytes) const {
  if (!_canvas.hasBuffer() || outBuf == nullptr || maxBytes < 3) return 0;
  const uint16_t* fb = _canvas.buffer();
  size_t total = S3PsramCanvas::FRAME_PIXELS;
  size_t i = 0;
  size_t outPos = 0;

  while (i < total && (outPos + 3) <= maxBytes) {
    uint16_t px = fb[i];
    uint8_t cnt = 1;
    while ((i + cnt) < total && cnt < 250 && fb[i + cnt] == px) {
      ++cnt;
    }
    outBuf[outPos++] = cnt;
    outBuf[outPos++] = static_cast<uint8_t>(px >> 8);
    outBuf[outPos++] = static_cast<uint8_t>(px & 0xFF);
    i += cnt;
  }
  return outPos;
}
