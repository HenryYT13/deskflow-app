#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#define DESKFLOW_HOST_TEST 1
#include "../deskflow_s3/s3_runtime_diag.h"

using namespace deskflow::diag;

static std::string readFile(const std::string& path) {
  std::ifstream in(path);
  assert(in.good() && "Failed to open source file for contract verification");
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

static void testLogRingBufferWraparound() {
  LogRingBuffer<32> ring;
  assert(ring.size() == 0);
  ring.appendStr("hello ");
  ring.appendStr("world\n");
  char out[64];
  size_t n = ring.copyOut(out, sizeof(out));
  assert(n == 12);
  assert(std::string(out) == "hello world\n");

  // Overflow past 32 bytes: keeps exact trailing 32 bytes with zero allocation
  ring.appendStr("0123456789ABCDEFGHIJKLMNOPQRSTUV");
  n = ring.copyOut(out, sizeof(out));
  assert(n == 32);
  assert(std::string(out) == "0123456789ABCDEFGHIJKLMNOPQRSTUV");

  // Append 4 more bytes -> oldest 4 bytes dropped
  ring.appendStr("WXYZ");
  n = ring.copyOut(out, sizeof(out));
  assert(n == 32);
  assert(std::string(out) == "456789ABCDEFGHIJKLMNOPQRSTUVWXYZ");

  // Clear resets cleanly
  ring.clear();
  assert(ring.size() == 0);
  n = ring.copyOut(out, sizeof(out));
  assert(n == 0);
  assert(out[0] == '\0');
}

static void testLoopDiagTrackerAttribution() {
  LoopDiagTracker tr;
  tr.slowThresholdMs = 250;

  // Fast loop: 12ms total
  tr.beginLoop(1000);
  tr.enterPhase(LoopPhase::Buttons, 1001);
  tr.enterPhase(LoopPhase::Display, 1002);
  tr.enterPhase(LoopPhase::WifiMqtt, 1010);
  tr.endLoop(1012);
  assert(tr.loopCount == 1);
  assert(tr.slowLoopCount == 0);
  assert(tr.lastLoopMs == 12);
  assert(tr.maxLoopMs == 12);
  assert(tr.worstPhase == LoopPhase::Display);
  assert(tr.worstPhaseMs == 8);
  assert(tr.consumeWindowMaxMs() == 12);
  assert(tr.consumeWindowMaxMs() == 0);

  // Slow loop: WifiMqtt takes 320ms
  tr.beginLoop(2000);
  tr.enterPhase(LoopPhase::Display, 2005);
  tr.enterPhase(LoopPhase::WifiMqtt, 2015);
  tr.enterPhase(LoopPhase::Watchdog, 2335);
  tr.endLoop(2340);
  assert(tr.loopCount == 2);
  assert(tr.slowLoopCount == 1);
  assert(tr.maxLoopMs == 340);
  assert(tr.worstPhase == LoopPhase::WifiMqtt);
  assert(tr.worstPhaseMs == 320);
  assert(tr.lastSlowPhase == LoopPhase::WifiMqtt);
  assert(tr.lastSlowMs == 340);
  assert(std::string(loopPhaseName(tr.worstPhase)) == "wifi_mqtt");
}

static void testResetReasonNames() {
  assert(std::string(resetReasonName(1)) == "POWERON");
  assert(std::string(resetReasonName(4)) == "PANIC");
  assert(std::string(resetReasonName(6)) == "TASK_WDT");
  assert(std::string(resetReasonName(9)) == "BROWNOUT");
}

static void testConcurrencyAndNonBlockingContracts() {
  const std::string ino = readFile("firmware-esp32/deskflow_s3/deskflow_s3.ino");
  const std::string audioCpp = readFile("firmware-esp32/deskflow_s3/audio_manager.cpp");
  const std::string apCpp = readFile("firmware-esp32/deskflow_s3/airplay_receiver.cpp");
  const std::string raopC = readFile("firmware-esp32/deskflow_s3/airplay_raop.c");
  const std::string dispCpp = readFile("firmware-esp32/deskflow_s3/s3_display_manager.cpp");
  const std::string sdCpp = readFile("firmware-esp32/deskflow_s3/sd_card_driver.cpp");
  const std::string s3V24 = readFile("firmware-esp32/deskflow_s3/v24_views.h");
  const std::string classicV24 = readFile("firmware-esp32/khkt/v24_views.h");

  // 1. HWCDC non-blocking Serial TX must be configured on ESP32-S3 USB CDC
  assert(ino.find("Serial.setTxTimeoutMs(0);") != std::string::npos);

  // 2. Zero unbounded portMAX_DELAY mutex waits in audio/airplay/display/sd subsystems
  assert(audioCpp.find("portMAX_DELAY") == std::string::npos);
  assert(apCpp.find("portMAX_DELAY") == std::string::npos);
  assert(raopC.find("portMAX_DELAY") == std::string::npos);
  assert(dispCpp.find("portMAX_DELAY") == std::string::npos);
  assert(sdCpp.find("portMAX_DELAY") == std::string::npos);

  // 3. Never forcibly vTaskDelete(handle) from stopOutputTask() (prevents permanent mutex leak)
  assert(audioCpp.find("vTaskDelete(handle)") == std::string::npos);

  // 4. AirPlay RTSP accepted client sockets must set SO_RCVTIMEO and SO_SNDTIMEO
  assert(raopC.find("setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO") != std::string::npos);
  assert(raopC.find("setsockopt(client_sock, SOL_SOCKET, SO_SNDTIMEO") != std::string::npos);

  // 5. df_raop_get_stats() must guard ctx->rtp with ctx->lock
  size_t statsPos = raopC.find("bool df_raop_get_stats(");
  assert(statsPos != std::string::npos);
  std::string statsFn = raopC.substr(statsPos, 450);
  assert(statsFn.find("df_sem_take_bounded(mctx->lock") != std::string::npos);

  // 6. Zero unbounded getLocalTime(&ti) (5000ms default) in v24_views.h
  assert(s3V24.find("getLocalTime(&ti)") == std::string::npos);
  assert(classicV24.find("getLocalTime(&ti)") == std::string::npos);
  assert(s3V24.find("getLocalTime(&ti, 5)") != std::string::npos);
  assert(classicV24.find("getLocalTime(&ti, 5)") != std::string::npos);

  // 7. Dirty-checked NVS writes in saveDonateCache() & diagnostic heartbeat present
  size_t donatePos = ino.find("void saveDonateCache()");
  assert(donatePos != std::string::npos);
  std::string donateFn = ino.substr(donatePos, 500);
  assert(donateFn.find("nvsPutStringIfChanged(\"don_bits\"") != std::string::npos);
  assert(donateFn.find("prefs.put") == std::string::npos);
  assert(ino.find("[HB] up=%lus") != std::string::npos);
  assert(ino.find("esp_reset_reason()") != std::string::npos);
}

int main() {
  testLogRingBufferWraparound();
  testLoopDiagTrackerAttribution();
  testResetReasonNames();
  testConcurrencyAndNonBlockingContracts();
  std::cout << "PASS: All ESP32-S3 freeze-stability, bounded-lock, and heartbeat tests passed." << std::endl;
  return 0;
}
