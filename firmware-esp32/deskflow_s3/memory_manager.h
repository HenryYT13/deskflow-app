#ifndef DESKFLOW_MEMORY_MANAGER_H
#define DESKFLOW_MEMORY_MANAGER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "s3_hardware_config.h"

/**
 * Logical memory regions supported across current and future DeskFlow hardware:
 * - InternalSram:  Fast, zero-cache-miss internal SRAM (always DMA capable)
 * - OnboardPsram:  Primary SPI0/MSPI cache-mapped PSRAM (e.g., N16R8 8 MB Octal)
 * - ExternalPsram: Expanded off-package/module PSRAM (e.g., N32R16V 16 MB or custom 32 MB OPI PCB)
 */
enum class MemoryRegion : uint8_t {
  InternalSram = 0,
  OnboardPsram = 1,
  ExternalPsram = 2,
  Any = 255
};

enum class AllocPolicy : uint8_t {
  PreferInternal = 0,          // Internal SRAM first, PSRAM fallback
  InternalDmaOnly = 1,         // Strict internal DMA SRAM (no PSRAM fallback)
  PreferPsram = 2,             // PSRAM first, internal SRAM fallback
  PsramOnly = 3,               // Strict PSRAM (fails if PSRAM unavailable)
  PreferExternalPsram = 4,     // Expanded external PSRAM first -> onboard PSRAM -> internal
  AutoLargeToPsram = 5         // Threshold-based: small -> internal, >=4 KB -> PSRAM
};

struct MemoryRegionInfo {
  MemoryRegion region = MemoryRegion::InternalSram;
  const char* name = "unknown";
  bool available = false;
  bool cacheMapped = false;
  bool dmaCapable = false;
  size_t totalBytes = 0;
  size_t freeBytes = 0;
  size_t usedBytes = 0;
  size_t largestFreeBlock = 0;
  size_t minFreeEver = 0;
  uint8_t fragmentationPct = 0;
};

struct MemoryStats {
  MemoryRegionInfo internalSram;
  MemoryRegionInfo onboardPsram;
  MemoryRegionInfo externalPsram;
  size_t totalSystemBytes = 0;
  size_t freeSystemBytes = 0;
  uint32_t allocCount = 0;
  uint32_t freeCount = 0;
  uint32_t activeAllocations = 0;
  uint32_t fallbackCount = 0;
  uint32_t failureCount = 0;
};

typedef void (*MemoryFailureHandler)(size_t requestedBytes, AllocPolicy policy, const char* tag);

/**
 * Scalable capability-based MemoryManager for DeskFlow ESP32-S3 and future RAM-expanded PCBs.
 *
 * Isolates memory allocation policies from application logic so adding higher-capacity
 * PSRAM (16 MB WROOM-2 or 32 MB external OPI PCB) does not require rewriting features.
 */
class MemoryManager {
 public:
  static bool begin();
  static bool isInitialized();
  static bool isPSRAMAvailable();
  static bool isExternalRAMAvailable();

  // Policy-driven allocation API
  static void* allocate(size_t size,
                        AllocPolicy policy = AllocPolicy::AutoLargeToPsram,
                        const char* tag = nullptr);
  static void* allocateInternal(size_t size,
                                bool dmaRequired = false,
                                const char* tag = nullptr);
  static void* allocatePSRAM(size_t size,
                             bool allowInternalFallback = true,
                             const char* tag = nullptr);
  static void* allocateExternal(size_t size,
                                bool allowOnboardPsramFallback = true,
                                const char* tag = nullptr);
  static void* allocateDma(size_t size,
                           bool requireInternalSram = true,
                           const char* tag = nullptr);
  static void* reallocate(void* ptr,
                          size_t newSize,
                          AllocPolicy policy = AllocPolicy::PreferPsram,
                          const char* tag = nullptr);
  static size_t allocationSize(void* ptr);
  static void free(void* ptr);

  static MemoryStats getStats();
  static size_t getMemoryRegions(MemoryRegionInfo* outRegions, size_t maxRegions);
  static size_t largestFreeBlock(MemoryRegion region);
  static uint8_t fragmentationPercent(MemoryRegion region);
  static void setFailureHandler(MemoryFailureHandler handler);

  static const char* regionName(MemoryRegion region);

#ifdef DESKFLOW_HOST_TEST
  // Deterministic simulation controls for host-side unit tests
  static void resetForTest(bool psramPresent,
                           size_t internalBytes,
                           size_t psramBytes,
                           size_t externalBytes = 0);
#endif

 private:
  static void* platformAllocRegion(size_t size,
                                   MemoryRegion region,
                                   bool dmaRequired,
                                   size_t alignment);
  static void platformFree(void* ptr, MemoryRegion region);
  static void recordAllocation(void* ptr, size_t size, MemoryRegion region, const char* tag);
  static bool removeAllocation(void* ptr, MemoryRegion* outRegion);
  static uint8_t computeFragPct(size_t freeBytes, size_t largestBlock);
};

// ArduinoJson compatible Allocator backed by PSRAM with internal fallback
struct PsramJsonAllocator {
  void* allocate(size_t size) {
    return MemoryManager::allocatePSRAM(size, true, "json");
  }
  void deallocate(void* ptr) {
    MemoryManager::free(ptr);
  }
  void* reallocate(void* ptr, size_t newSize) {
    return MemoryManager::reallocate(ptr, newSize, AllocPolicy::PreferPsram, "json");
  }
};

#endif  // DESKFLOW_MEMORY_MANAGER_H
