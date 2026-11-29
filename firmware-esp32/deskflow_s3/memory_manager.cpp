#include "memory_manager.h"

#include <stdlib.h>
#include <string.h>

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
#include <esp_heap_caps.h>
#include <esp_system.h>
#if __has_include(<esp_psram.h>)
#include <esp_psram.h>
#endif
#if __has_include(<freertos/FreeRTOS.h>)
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#endif
#endif

namespace {

constexpr size_t AUTO_PSRAM_THRESHOLD_BYTES = 4096U;
constexpr size_t MAX_TRACKED_ALLOCS = 96U;

struct TrackedAllocEntry {
  void* ptr = nullptr;
  size_t size = 0;
  MemoryRegion region = MemoryRegion::InternalSram;
  const char* tag = nullptr;
  bool active = false;
};

struct MemoryManagerState {
  bool initialized = false;
  bool psramAvailable = false;
  bool externalRamAvailable = false;

  uint32_t allocCount = 0;
  uint32_t freeCount = 0;
  uint32_t activeAllocations = 0;
  uint32_t fallbackCount = 0;
  uint32_t failureCount = 0;
  MemoryFailureHandler failureHandler = nullptr;

#if DESKFLOW_ENABLE_MEM_TRACKING
  TrackedAllocEntry entries[MAX_TRACKED_ALLOCS] = {};
#endif

#ifdef DESKFLOW_HOST_TEST
  size_t simTotal[3] = { 320U * 1024U, 8U * 1024U * 1024U, 0U };
  size_t simUsed[3] = { 0U, 0U, 0U };
  size_t simMinFree[3] = { 320U * 1024U, 8U * 1024U * 1024U, 0U };
#endif
};

MemoryManagerState g_mem;

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
portMUX_TYPE g_memMux = portMUX_INITIALIZER_UNLOCKED;
#define MEM_LOCK()   portENTER_CRITICAL(&g_memMux)
#define MEM_UNLOCK() portEXIT_CRITICAL(&g_memMux)
#else
#define MEM_LOCK()   do {} while (0)
#define MEM_UNLOCK() do {} while (0)
#endif

void notifyFailure(size_t size, AllocPolicy policy, const char* tag) {
  MEM_LOCK();
  ++g_mem.failureCount;
  MemoryFailureHandler cb = g_mem.failureHandler;
  MEM_UNLOCK();
  if (cb != nullptr) {
    cb(size, policy, tag);
  }
}

}  // namespace

const char* MemoryManager::regionName(MemoryRegion region) {
  switch (region) {
    case MemoryRegion::InternalSram:  return "internal_sram";
    case MemoryRegion::OnboardPsram:  return "onboard_psram";
    case MemoryRegion::ExternalPsram: return "external_psram";
    case MemoryRegion::Any:           return "any";
    default:                          return "unknown";
  }
}

uint8_t MemoryManager::computeFragPct(size_t freeBytes, size_t largestBlock) {
  if (freeBytes == 0 || largestBlock >= freeBytes) return 0;
  size_t frag = ((freeBytes - largestBlock) * 100U) / freeBytes;
  return (frag > 100U) ? 100U : static_cast<uint8_t>(frag);
}

bool MemoryManager::begin() {
  if (g_mem.initialized) return true;

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  g_mem.psramAvailable = psramFound() && (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0);
  // On current ESP32-S3 modules (N16R8 / N32R16V) or bare SoC custom PCBs, all cache-mapped
  // SPI0 RAM exposes under MALLOC_CAP_SPIRAM. Future secondary regions above 8 MB are surfaced
  // through profile/board descriptor when > 8 MiB mapped PSRAM is detected.
#if DESKFLOW_S3_BOARD_PROFILE >= DESKFLOW_S3_BOARD_N32R16V
  g_mem.externalRamAvailable = g_mem.psramAvailable &&
      (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > (8U * 1024U * 1024U));
#else
  g_mem.externalRamAvailable = false;
#endif
#endif

  g_mem.initialized = true;
  return true;
}

bool MemoryManager::isInitialized() {
  return g_mem.initialized;
}

bool MemoryManager::isPSRAMAvailable() {
  if (!g_mem.initialized) begin();
  return g_mem.psramAvailable;
}

bool MemoryManager::isExternalRAMAvailable() {
  if (!g_mem.initialized) begin();
  return g_mem.externalRamAvailable;
}

#ifdef DESKFLOW_HOST_TEST
void MemoryManager::resetForTest(bool psramPresent,
                                 size_t internalBytes,
                                 size_t psramBytes,
                                 size_t externalBytes) {
  g_mem = MemoryManagerState{};
  g_mem.initialized = true;
  g_mem.psramAvailable = psramPresent && (psramBytes > 0);
  g_mem.externalRamAvailable = psramPresent && (externalBytes > 0);
  g_mem.simTotal[0] = internalBytes;
  g_mem.simTotal[1] = g_mem.psramAvailable ? psramBytes : 0;
  g_mem.simTotal[2] = g_mem.externalRamAvailable ? externalBytes : 0;
  for (int i = 0; i < 3; ++i) {
    g_mem.simUsed[i] = 0;
    g_mem.simMinFree[i] = g_mem.simTotal[i];
  }
}
#endif

void* MemoryManager::platformAllocRegion(size_t size,
                                         MemoryRegion region,
                                         bool dmaRequired,
                                         size_t alignment) {
  if (size == 0) return nullptr;

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  uint32_t caps = MALLOC_CAP_8BIT;
  if (region == MemoryRegion::InternalSram) {
    caps |= MALLOC_CAP_INTERNAL;
    if (dmaRequired) caps |= MALLOC_CAP_DMA;
  } else if (region == MemoryRegion::OnboardPsram || region == MemoryRegion::ExternalPsram) {
    if (!g_mem.psramAvailable) return nullptr;
    caps |= MALLOC_CAP_SPIRAM;
    if (dmaRequired) caps |= MALLOC_CAP_DMA;
  }
  if (alignment > sizeof(void*)) {
    return heap_caps_aligned_alloc(alignment, size, caps);
  }
  return heap_caps_malloc(size, caps);
#else
  (void)dmaRequired;
  (void)alignment;
  int idx = static_cast<int>(region);
  if (idx < 0 || idx > 2) return nullptr;
  if (g_mem.simUsed[idx] + size > g_mem.simTotal[idx]) {
    return nullptr;
  }
  void* p = ::malloc(size);
  if (p != nullptr) {
    g_mem.simUsed[idx] += size;
    size_t rem = g_mem.simTotal[idx] - g_mem.simUsed[idx];
    if (rem < g_mem.simMinFree[idx]) g_mem.simMinFree[idx] = rem;
  }
  return p;
#endif
}

void MemoryManager::platformFree(void* ptr, MemoryRegion region) {
  (void)region;
  if (ptr == nullptr) return;
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  heap_caps_free(ptr);
#else
  ::free(ptr);
#endif
}

void MemoryManager::recordAllocation(void* ptr, size_t size, MemoryRegion region, const char* tag) {
  MEM_LOCK();
  ++g_mem.allocCount;
  ++g_mem.activeAllocations;
#if DESKFLOW_ENABLE_MEM_TRACKING
  for (size_t i = 0; i < MAX_TRACKED_ALLOCS; ++i) {
    if (!g_mem.entries[i].active) {
      g_mem.entries[i].ptr = ptr;
      g_mem.entries[i].size = size;
      g_mem.entries[i].region = region;
      g_mem.entries[i].tag = tag;
      g_mem.entries[i].active = true;
      break;
    }
  }
#else
  (void)ptr;
  (void)size;
  (void)region;
  (void)tag;
#endif
  MEM_UNLOCK();
}

bool MemoryManager::removeAllocation(void* ptr, MemoryRegion* outRegion) {
  if (ptr == nullptr) return false;
  MEM_LOCK();
  ++g_mem.freeCount;
  if (g_mem.activeAllocations > 0) --g_mem.activeAllocations;

  bool found = false;
  MemoryRegion reg = MemoryRegion::InternalSram;
#if DESKFLOW_ENABLE_MEM_TRACKING
  for (size_t i = 0; i < MAX_TRACKED_ALLOCS; ++i) {
    if (g_mem.entries[i].active && g_mem.entries[i].ptr == ptr) {
      reg = g_mem.entries[i].region;
#ifdef DESKFLOW_HOST_TEST
      int idx = static_cast<int>(reg);
      if (idx >= 0 && idx <= 2) {
        g_mem.simUsed[idx] = (g_mem.simUsed[idx] >= g_mem.entries[i].size)
                                 ? (g_mem.simUsed[idx] - g_mem.entries[i].size)
                                 : 0;
      }
#endif
      g_mem.entries[i] = TrackedAllocEntry{};
      found = true;
      break;
    }
  }
#endif
  MEM_UNLOCK();
  if (outRegion != nullptr) *outRegion = reg;
  return found;
}

size_t MemoryManager::allocationSize(void* ptr) {
  if (ptr == nullptr) return 0;
#if DESKFLOW_ENABLE_MEM_TRACKING
  MEM_LOCK();
  for (size_t i = 0; i < MAX_TRACKED_ALLOCS; ++i) {
    if (g_mem.entries[i].active && g_mem.entries[i].ptr == ptr) {
      size_t sz = g_mem.entries[i].size;
      MEM_UNLOCK();
      return sz;
    }
  }
  MEM_UNLOCK();
#endif
  return 0;
}

void* MemoryManager::allocateInternal(size_t size, bool dmaRequired, const char* tag) {
  if (!g_mem.initialized) begin();
  size_t align = dmaRequired ? 16U : sizeof(void*);
  void* ptr = platformAllocRegion(size, MemoryRegion::InternalSram, dmaRequired, align);
  if (ptr != nullptr) {
    recordAllocation(ptr, size, MemoryRegion::InternalSram, tag);
  } else {
    notifyFailure(size, dmaRequired ? AllocPolicy::InternalDmaOnly : AllocPolicy::PreferInternal, tag);
  }
  return ptr;
}

void* MemoryManager::allocatePSRAM(size_t size, bool allowInternalFallback, const char* tag) {
  if (!g_mem.initialized) begin();
  void* ptr = nullptr;
  MemoryRegion chosen = MemoryRegion::OnboardPsram;

  if (g_mem.psramAvailable) {
    ptr = platformAllocRegion(size, MemoryRegion::OnboardPsram, false, 16U);
  }
  if (ptr == nullptr && allowInternalFallback) {
    chosen = MemoryRegion::InternalSram;
    ptr = platformAllocRegion(size, MemoryRegion::InternalSram, false, sizeof(void*));
    if (ptr != nullptr) {
      MEM_LOCK();
      ++g_mem.fallbackCount;
      MEM_UNLOCK();
    }
  }
  if (ptr != nullptr) {
    recordAllocation(ptr, size, chosen, tag);
  } else {
    notifyFailure(size, allowInternalFallback ? AllocPolicy::PreferPsram : AllocPolicy::PsramOnly, tag);
  }
  return ptr;
}

void* MemoryManager::allocateExternal(size_t size, bool allowOnboardPsramFallback, const char* tag) {
  if (!g_mem.initialized) begin();
  void* ptr = nullptr;
  MemoryRegion chosen = MemoryRegion::ExternalPsram;

  if (g_mem.externalRamAvailable) {
    ptr = platformAllocRegion(size, MemoryRegion::ExternalPsram, false, 16U);
  }
  if (ptr == nullptr && allowOnboardPsramFallback && g_mem.psramAvailable) {
    chosen = MemoryRegion::OnboardPsram;
    ptr = platformAllocRegion(size, MemoryRegion::OnboardPsram, false, 16U);
    if (ptr != nullptr) {
      MEM_LOCK();
      ++g_mem.fallbackCount;
      MEM_UNLOCK();
    }
  }
  if (ptr != nullptr) {
    recordAllocation(ptr, size, chosen, tag);
  } else {
    notifyFailure(size, AllocPolicy::PreferExternalPsram, tag);
  }
  return ptr;
}

void* MemoryManager::allocateDma(size_t size, bool requireInternalSram, const char* tag) {
  if (!g_mem.initialized) begin();
  if (requireInternalSram) {
    return allocateInternal(size, true, tag);
  }
  void* ptr = platformAllocRegion(size, MemoryRegion::InternalSram, true, 16U);
  MemoryRegion chosen = MemoryRegion::InternalSram;
  if (ptr == nullptr && g_mem.psramAvailable) {
    chosen = MemoryRegion::OnboardPsram;
    ptr = platformAllocRegion(size, MemoryRegion::OnboardPsram, true, 16U);
    if (ptr != nullptr) {
      MEM_LOCK();
      ++g_mem.fallbackCount;
      MEM_UNLOCK();
    }
  }
  if (ptr != nullptr) {
    recordAllocation(ptr, size, chosen, tag);
  } else {
    notifyFailure(size, AllocPolicy::InternalDmaOnly, tag);
  }
  return ptr;
}

void* MemoryManager::allocate(size_t size, AllocPolicy policy, const char* tag) {
  if (!g_mem.initialized) begin();
  switch (policy) {
    case AllocPolicy::InternalDmaOnly:
      return allocateInternal(size, true, tag);

    case AllocPolicy::PreferInternal: {
      void* p = platformAllocRegion(size, MemoryRegion::InternalSram, false, sizeof(void*));
      if (p != nullptr) {
        recordAllocation(p, size, MemoryRegion::InternalSram, tag);
        return p;
      }
      return allocatePSRAM(size, false, tag);
    }

    case AllocPolicy::PreferPsram:
      return allocatePSRAM(size, true, tag);

    case AllocPolicy::PsramOnly:
      return allocatePSRAM(size, false, tag);

    case AllocPolicy::PreferExternalPsram: {
      void* p = allocateExternal(size, true, tag);
      if (p != nullptr) return p;
      return allocateInternal(size, false, tag);
    }

    case AllocPolicy::AutoLargeToPsram:
    default:
      if (size >= AUTO_PSRAM_THRESHOLD_BYTES && g_mem.psramAvailable) {
        return allocatePSRAM(size, true, tag);
      }
      return allocate(size, AllocPolicy::PreferInternal, tag);
  }
}

void* MemoryManager::reallocate(void* ptr, size_t newSize, AllocPolicy policy, const char* tag) {
  if (ptr == nullptr) return allocate(newSize, policy, tag);
  if (newSize == 0) {
    free(ptr);
    return nullptr;
  }
  size_t oldSize = allocationSize(ptr);
  void* next = allocate(newSize, policy, tag);
  if (next == nullptr) return nullptr;
  if (oldSize > 0) {
    size_t copyBytes = (oldSize < newSize) ? oldSize : newSize;
    ::memcpy(next, ptr, copyBytes);
  }
  free(ptr);
  return next;
}

void MemoryManager::free(void* ptr) {
  if (ptr == nullptr) return;
  MemoryRegion reg = MemoryRegion::InternalSram;
  removeAllocation(ptr, &reg);
  platformFree(ptr, reg);
}

MemoryStats MemoryManager::getStats() {
  if (!g_mem.initialized) begin();
  MemoryStats stats;

  MemoryRegionInfo regions[3];
  getMemoryRegions(regions, 3);
  stats.internalSram = regions[0];
  stats.onboardPsram = regions[1];
  stats.externalPsram = regions[2];
  stats.totalSystemBytes = regions[0].totalBytes + regions[1].totalBytes + regions[2].totalBytes;
  stats.freeSystemBytes = regions[0].freeBytes + regions[1].freeBytes + regions[2].freeBytes;

  MEM_LOCK();
  stats.allocCount = g_mem.allocCount;
  stats.freeCount = g_mem.freeCount;
  stats.activeAllocations = g_mem.activeAllocations;
  stats.fallbackCount = g_mem.fallbackCount;
  stats.failureCount = g_mem.failureCount;
  MEM_UNLOCK();
  return stats;
}

size_t MemoryManager::getMemoryRegions(MemoryRegionInfo* outRegions, size_t maxRegions) {
  if (!g_mem.initialized) begin();
  if (outRegions == nullptr || maxRegions == 0) return 0;

  MemoryRegionInfo internal{};
  internal.region = MemoryRegion::InternalSram;
  internal.name = regionName(MemoryRegion::InternalSram);
  internal.available = true;
  internal.cacheMapped = false;
  internal.dmaCapable = true;

  MemoryRegionInfo onboard{};
  onboard.region = MemoryRegion::OnboardPsram;
  onboard.name = regionName(MemoryRegion::OnboardPsram);
  onboard.available = g_mem.psramAvailable;
  onboard.cacheMapped = g_mem.psramAvailable;
  onboard.dmaCapable = g_mem.psramAvailable;

  MemoryRegionInfo external{};
  external.region = MemoryRegion::ExternalPsram;
  external.name = regionName(MemoryRegion::ExternalPsram);
  external.available = g_mem.externalRamAvailable;
  external.cacheMapped = g_mem.externalRamAvailable;
  external.dmaCapable = g_mem.externalRamAvailable;

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  multi_heap_info_t info{};
  heap_caps_get_info(&info, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  internal.totalBytes = heap_caps_get_total_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  internal.freeBytes = info.total_free_bytes;
  internal.usedBytes = (internal.totalBytes > internal.freeBytes) ? (internal.totalBytes - internal.freeBytes) : 0;
  internal.largestFreeBlock = info.largest_free_block;
  internal.minFreeEver = info.minimum_free_bytes;
  internal.fragmentationPct = computeFragPct(internal.freeBytes, internal.largestFreeBlock);

  if (g_mem.psramAvailable) {
    multi_heap_info_t pinfo{};
    heap_caps_get_info(&pinfo, MALLOC_CAP_SPIRAM);
    size_t totalPsram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    if (g_mem.externalRamAvailable && totalPsram > (8U * 1024U * 1024U)) {
      // Split logical telemetry between baseline 8 MB window and expanded >8 MB headroom
      onboard.totalBytes = 8U * 1024U * 1024U;
      external.totalBytes = totalPsram - onboard.totalBytes;
      size_t proportionalFree = pinfo.total_free_bytes;
      onboard.freeBytes = (proportionalFree > onboard.totalBytes) ? onboard.totalBytes : proportionalFree;
      external.freeBytes = (proportionalFree > onboard.freeBytes) ? (proportionalFree - onboard.freeBytes) : 0;
      onboard.usedBytes = onboard.totalBytes - onboard.freeBytes;
      external.usedBytes = external.totalBytes - external.freeBytes;
      onboard.largestFreeBlock = pinfo.largest_free_block;
      external.largestFreeBlock = pinfo.largest_free_block;
      onboard.minFreeEver = pinfo.minimum_free_bytes;
      external.minFreeEver = pinfo.minimum_free_bytes;
    } else {
      onboard.totalBytes = totalPsram;
      onboard.freeBytes = pinfo.total_free_bytes;
      onboard.usedBytes = (onboard.totalBytes > onboard.freeBytes) ? (onboard.totalBytes - onboard.freeBytes) : 0;
      onboard.largestFreeBlock = pinfo.largest_free_block;
      onboard.minFreeEver = pinfo.minimum_free_bytes;
    }
    onboard.fragmentationPct = computeFragPct(onboard.freeBytes, onboard.largestFreeBlock);
    external.fragmentationPct = computeFragPct(external.freeBytes, external.largestFreeBlock);
  }
#else
  MemoryRegionInfo* arr[3] = { &internal, &onboard, &external };
  for (int i = 0; i < 3; ++i) {
    arr[i]->totalBytes = g_mem.simTotal[i];
    arr[i]->usedBytes = g_mem.simUsed[i];
    arr[i]->freeBytes = (g_mem.simTotal[i] >= g_mem.simUsed[i]) ? (g_mem.simTotal[i] - g_mem.simUsed[i]) : 0;
    arr[i]->largestFreeBlock = arr[i]->freeBytes;
    arr[i]->minFreeEver = g_mem.simMinFree[i];
    arr[i]->fragmentationPct = computeFragPct(arr[i]->freeBytes, arr[i]->largestFreeBlock);
  }
#endif

  size_t count = (maxRegions < 3) ? maxRegions : 3;
  if (count >= 1) outRegions[0] = internal;
  if (count >= 2) outRegions[1] = onboard;
  if (count >= 3) outRegions[2] = external;
  return count;
}

size_t MemoryManager::largestFreeBlock(MemoryRegion region) {
  MemoryRegionInfo regions[3];
  getMemoryRegions(regions, 3);
  int idx = static_cast<int>(region);
  if (idx >= 0 && idx <= 2) return regions[idx].largestFreeBlock;
  return 0;
}

uint8_t MemoryManager::fragmentationPercent(MemoryRegion region) {
  MemoryRegionInfo regions[3];
  getMemoryRegions(regions, 3);
  int idx = static_cast<int>(region);
  if (idx >= 0 && idx <= 2) return regions[idx].fragmentationPct;
  return 0;
}

void MemoryManager::setFailureHandler(MemoryFailureHandler handler) {
  MEM_LOCK();
  g_mem.failureHandler = handler;
  MEM_UNLOCK();
}
