#ifndef DESKFLOW_S3_DISPLAY_MANAGER_H
#define DESKFLOW_S3_DISPLAY_MANAGER_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <stddef.h>
#include <stdint.h>
#include "s3_hardware_config.h"
#include "memory_manager.h"

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

/**
 * 16-bit RGB565 offscreen canvas backed by MemoryManager (PSRAM on ESP32-S3).
 * Subclasses Adafruit_GFX so all existing Clock, View, and Arcade renderers
 * draw into PSRAM with zero SPI flickering or partial-frame tearing.
 */
class S3PsramCanvas : public Adafruit_GFX {
 public:
  static constexpr int16_t WIDTH_PX = 240;
  static constexpr int16_t HEIGHT_PX = 320;
  static constexpr size_t FRAME_PIXELS = static_cast<size_t>(WIDTH_PX) * HEIGHT_PX;
  static constexpr size_t FRAME_BYTES = FRAME_PIXELS * sizeof(uint16_t);  // 153,600 bytes

  S3PsramCanvas();
  ~S3PsramCanvas() override;

  bool allocateBuffer();
  void releaseBuffer();
  bool hasBuffer() const { return _buffer != nullptr; }

  uint16_t* buffer() { return _buffer; }
  const uint16_t* buffer() const { return _buffer; }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override;
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override;
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) override;
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override;
  void fillScreen(uint16_t color) override;
  void drawRGBBitmapFast(int16_t x, int16_t y, const uint16_t* bitmap, int16_t w, int16_t h);

 private:
  uint16_t* _buffer = nullptr;
};

struct S3DisplayFlushStats {
  uint32_t totalFlushes = 0;
  uint32_t skippedCleanFlushes = 0;
  uint32_t lastDirtyRows = 0;
  uint32_t lastDirtyPixels = 0;
  uint32_t lastFlushMs = 0;
  uint32_t maxFlushMs = 0;
  uint32_t spiLockTimeouts = 0;
};

/**
 * Coordinates PSRAM double/differential framebuffering + Internal SRAM DMA bounce
 * flushing onto Adafruit_ST7789 over ESP32-S3 native FSPI (SPI2).
 */
class S3DisplayManager {
 public:
  static constexpr uint16_t BOUNCE_ROWS = 16;  // 240 * 16 * 2 = 7,680 B internal SRAM

  S3DisplayManager() = default;
  ~S3DisplayManager();

  bool begin(Adafruit_ST7789* hwTft);
  void end();

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  void setSpiMutex(SemaphoreHandle_t mutex) { _spiMutex = mutex; }
#endif

  bool isDoubleBuffered() const { return _doubleBuffered; }
  Adafruit_GFX* renderTarget();
  S3PsramCanvas* canvas() { return &_canvas; }

  void markDirty() { _dirtyPending = true; }
  void forceFullPresent();

  // Pushes only changed scanline bounding spans to ST7789 via internal DMA bounce buffer.
  bool present(bool forceFull = false);

  // Encodes the entire 240x320 PSRAM buffer in 1 pass (RLE: [count, hi, lo]).
  // Caller provides PSRAM-backed output buffer or queries returned byte size.
  size_t encodeRleFrame(uint8_t* outBuf, size_t maxBytes) const;

  S3DisplayFlushStats stats() const { return _stats; }

 private:
  bool flushBand(int16_t minX, int16_t yStart, int16_t spanW, int16_t spanH);

  Adafruit_ST7789* _hwTft = nullptr;
  S3PsramCanvas _canvas;
  uint16_t* _prevFrame = nullptr;   // 153,600 B PSRAM shadow for dirty diff
  uint16_t* _bounceBuf = nullptr;   // 7,680 B Internal SRAM DMA bounce buffer
  bool _doubleBuffered = false;
  bool _dirtyPending = true;
  bool _forceFullNext = true;
  S3DisplayFlushStats _stats{};

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  SemaphoreHandle_t _spiMutex = nullptr;
#endif
};

#endif  // DESKFLOW_S3_DISPLAY_MANAGER_H
