#ifndef EXTRA_VIEWS_H
#define EXTRA_VIEWS_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "clock_styles.h"
#include "memory_manager.h"
#include "s3_display_manager.h"
#include "airplay_receiver.h"

extern Adafruit_ST7789* hwTft;
extern Adafruit_GFX* tft;
extern void printCenteredText(String text, int y, int size, uint16_t color, uint16_t bg);
extern void drawUtf8Text(int x, int y, const String& text, int size, uint16_t fg, uint16_t bg, int maxW);
extern void triggerBuzz(unsigned long durationMs, bool force);
extern const char* tr(const char* vi, const char* en);
extern String getFormattedRealTime(bool withAmPm);

// Quick Formulas & Periodic Table State
int formulaTab = 0; // 0 = Formulas, 1 = Periodic Table
int formulaIdx = 0;

inline void drawFormulasView(bool viewChanged) {
  static int lastTab = -1, lastIdx = -1;
  if (viewChanged) { lastTab = -1; lastIdx = -1; }
  if (!viewChanged && lastTab == formulaTab && lastIdx == formulaIdx) return;
  lastTab = formulaTab; lastIdx = formulaIdx;

  tft->fillRect(0, 26, 240, 268, COL_BG);
  printCenteredText(formulaTab == 0 ? tr("CÔNG THỨC NHANH", "QUICK FORMULAS") : tr("BẢNG TUẦN HOÀN", "PERIODIC TABLE"), 32, 1, COL_CYAN, COL_BG);

  tft->fillRoundRect(14, 52, 212, 206, 10, COL_CARD);
  tft->drawRoundRect(14, 52, 212, 206, 10, COL_BORDER);

  if (formulaTab == 0) {
    struct FItem { const char* subj; const char* title; const char* f1; const char* f2; };
    static const FItem ITEMS[8] = {
      {"Toán học", "Phương trình bậc 2", "delta = b^2 - 4ac", "x = (-b +- sqrt(d))/(2a)"},
      {"Toán học", "Hệ thức Vi-ét", "x1 + x2 = -b / a", "x1 * x2 = c / a"},
      {"Toán học", "Tam giác vuông", "a^2 + b^2 = c^2", "sin^2(a) + cos^2(a) = 1"},
      {"Vật lí", "Định luật Ôm & Công suất", "I = U / R   |   P = U * I", "Q = I^2 * R * t"},
      {"Vật lí", "Cơ năng & Động năng", "Wd = 1/2 m*v^2", "Wt = m*g*h  |  v = v0 + a*t"},
      {"Vật lí", "Thấu kính & Sóng", "1/f = 1/d + 1/d'", "lambda = v * T = v / f"},
      {"Hóa học", "Số mol & Nồng độ", "n = m/M = V(dkc)/24.79", "CM = n / V   |  C% = mct/mdd"},
      {"Hóa học", "Tỉ khối & Khí lí tưởng", "d(A/B) = M_A / M_B", "p * V = n * R * T"},
    };
    const FItem& it = ITEMS[formulaIdx % 8];
    tft->fillRoundRect(24, 64, 78, 18, 4, COL_CYAN);
    drawUtf8Text(30, 68, it.subj, 1, COL_BG, COL_CYAN, 70);
    drawUtf8Text(150, 68, String((formulaIdx % 8) + 1) + "/8", 1, COL_MUTED, COL_CARD, 60);
    drawUtf8Text(24, 94, it.title, 1, COL_AMBER, COL_CARD, 192);
    tft->drawFastHLine(24, 114, 192, COL_BORDER);
    printCenteredText(it.f1, 134, 1, COL_WHITE, COL_CARD);
    printCenteredText(it.f2, 166, 1, COL_GREEN, COL_CARD);
  } else {
    struct Elem { uint8_t z; const char* sym; const char* name; const char* mass; const char* val; };
    static const Elem ELS[12] = {
      {1, "H", "Hydro", "1.0", "Hoa tri: I"},
      {6, "C", "Cacbon", "12.0", "Hoa tri: II, IV"},
      {7, "N", "Nito", "14.0", "Hoa tri: III, V"},
      {8, "O", "Oxi", "16.0", "Hoa tri: II"},
      {11, "Na", "Natri", "23.0", "Hoa tri: I"},
      {12, "Mg", "Magie", "24.0", "Hoa tri: II"},
      {13, "Al", "Nhom", "27.0", "Hoa tri: III"},
      {16, "S", "Luu huynh", "32.0", "Hoa tri: II, IV, VI"},
      {17, "Cl", "Clo", "35.5", "Hoa tri: I"},
      {20, "Ca", "Canxi", "40.0", "Hoa tri: II"},
      {26, "Fe", "Sat", "56.0", "Hoa tri: II, III"},
      {29, "Cu", "Dong", "64.0", "Hoa tri: I, II"},
    };
    const Elem& e = ELS[formulaIdx % 12];
    drawUtf8Text(24, 66, "Z = " + String(e.z), 1, COL_MUTED, COL_CARD, 80);
    drawUtf8Text(155, 66, String((formulaIdx % 12) + 1) + "/12", 1, COL_MUTED, COL_CARD, 60);
    printCenteredText(e.sym, 96, 4, COL_AMBER, COL_CARD);
    printCenteredText(e.name, 152, 2, COL_WHITE, COL_CARD);
    printCenteredText(String("M = ") + e.mass + " g/mol  |  " + e.val, 192, 1, COL_GREEN, COL_CARD);
  }
  printCenteredText(tr("<< / >> Đổi mục  |  PLAY Đổi tab", "<< / >> Item  |  PLAY Tab"), 272, 1, COL_MUTED, COL_BG);
}

// Matrix Digital Rain Screensaver Clock
inline void drawMatrixRainView(bool viewChanged) {
  static int colY[15] = {0};
  static unsigned long lastFrame = 0;
  if (viewChanged) {
    tft->fillRect(0, 26, 240, 268, COL_BG);
    for (int i = 0; i < 15; i++) colY[i] = random(30, 260);
  }
  if (millis() - lastFrame < 80) return;
  lastFrame = millis();

  static const char HEX_POOL[] = "0123456789ABCDEF$*";
  tft->setTextSize(1);
  for (int i = 0; i < 15; i++) {
    int x = 8 + i * 15;
    int prevY = colY[i] - 36;
    if (prevY >= 28 && prevY < 280) {
      tft->fillRect(x, prevY, 8, 10, COL_BG);
    }
    colY[i] += 10;
    if (colY[i] > 280) colY[i] = 30;
    if (!(colY[i] >= 106 && colY[i] <= 178 && x >= 34 && x <= 198)) {
      tft->setTextColor(COL_GREEN, COL_BG);
      tft->setCursor(x, colY[i]);
      tft->print(HEX_POOL[random(sizeof(HEX_POOL) - 1)]);
    }
  }
  // Center floating clock box
  tft->fillRoundRect(34, 108, 172, 68, 8, COL_CARD);
  tft->drawRoundRect(34, 108, 172, 68, 8, COL_GREEN);
  printCenteredText(getFormattedRealTime(true), 124, 3, COL_GREEN, COL_CARD);
  printCenteredText("MATRIX NODE // LIVE", 156, 1, COL_MUTED, COL_CARD);
}

// Spotify Vinyl Spinning Disc Player View (with native AirPlay source + rotating Spotify album art)
extern struct ServerStats srvStats;
extern AirPlayReceiver airplayReceiver;
extern uint16_t vinylCoverRgb565[DESKFLOW_VINYL_COVER_SIZE * DESKFLOW_VINYL_COVER_SIZE];
extern bool vinylCoverReady;
extern uint32_t vinylCoverVersion;

inline void drawVinylCoverDisc(int cx, int cy, float angleDeg) {
  constexpr int R_ART = 32;
  constexpr int R_ART_SQ = R_ART * R_ART;
  constexpr int R_HOLE_SQ = 25;  // r = 5 spindle hole
  constexpr int R_RIM_SQ = 36;   // r = 6 spindle rim
  const float rad = angleDeg * 0.0174532925f;
  const float scale = 23.5f / static_cast<float>(R_ART);
  const int32_t cQ12 = static_cast<int32_t>(cosf(rad) * scale * 4096.0f);
  const int32_t sQ12 = static_cast<int32_t>(sinf(rad) * scale * 4096.0f);
  const int32_t centerQ12 = (DESKFLOW_VINYL_COVER_SIZE - 1) * 2048 + 2048;

  uint16_t rowBuf[2 * R_ART + 1];
  for (int dy = -R_ART; dy <= R_ART; ++dy) {
    const int dy2 = dy * dy;
    int maxDx = 0;
    while ((maxDx + 1) * (maxDx + 1) + dy2 <= R_ART_SQ) ++maxDx;
    const int span = maxDx * 2 + 1;
    int32_t uQ12 = (-maxDx) * cQ12 + dy * sQ12 + centerQ12;
    int32_t vQ12 = -(-maxDx) * sQ12 + dy * cQ12 + centerQ12;
    for (int i = 0; i < span; ++i) {
      const int dx = -maxDx + i;
      const int d2 = dx * dx + dy2;
      if (d2 <= R_HOLE_SQ) {
        rowBuf[i] = COL_BG;
      } else if (d2 <= R_RIM_SQ) {
        rowBuf[i] = COL_BORDER;
      } else {
        int sx = uQ12 >> 12;
        int sy = vQ12 >> 12;
        if (sx < 0) sx = 0;
        else if (sx >= DESKFLOW_VINYL_COVER_SIZE) sx = DESKFLOW_VINYL_COVER_SIZE - 1;
        if (sy < 0) sy = 0;
        else if (sy >= DESKFLOW_VINYL_COVER_SIZE) sy = DESKFLOW_VINYL_COVER_SIZE - 1;
        rowBuf[i] = vinylCoverRgb565[sy * DESKFLOW_VINYL_COVER_SIZE + sx];
      }
      uQ12 += cQ12;
      vQ12 -= sQ12;
    }
    if (s3Display.isDoubleBuffered() && tft == s3Display.renderTarget()) {
      s3Display.canvas()->drawRGBBitmapFast(cx - maxDx, cy + dy, rowBuf, span, 1);
    } else {
      tft->drawRGBBitmap(cx - maxDx, cy + dy, rowBuf, span, 1);
    }
  }
  tft->drawCircle(cx, cy, R_ART + 1, COL_BORDER);
}

inline void drawSpotifyVinylView(bool viewChanged) {
  static float angleDeg = 0.0f;
  static unsigned long lastSpin = 0;
  static String lastSig = "";
  static int lastPct = -1;
  static uint32_t lastCoverVer = 0;
  static bool lastCoverReady = false;

  const bool apActive = airplayReceiver.isSessionActive();
  AirPlaySnapshot ap = apActive ? airplayReceiver.snapshot() : AirPlaySnapshot{};

  String displayTrack;
  String displayArtist;
  String displayBadge;
  int displayPct = srvStats.progressPct;
  bool shouldSpin = srvStats.spotifyPlaying;

  if (apActive) {
    const char* stLbl = (ap.state == AirPlayState::Playing)
                            ? tr("ĐANG PHÁT", "PLAYING")
                            : (ap.state == AirPlayState::Paused
                                   ? tr("TẠM DỪNG", "PAUSED")
                                   : (ap.state == AirPlayState::Buffering
                                          ? tr("ĐANG TẢI", "BUFFERING")
                                          : tr("ĐÃ KẾT NỐI", "CONNECTED")));
    displayBadge = String("AIRPLAY • ") + stLbl + " • " + String(ap.volumePct) + "%";
    displayTrack = (ap.title[0] != '\0') ? String(ap.title) : String(tr("Âm thanh AirPlay", "AirPlay Audio"));
    if (ap.artist[0] != '\0') {
      displayArtist = String(ap.artist);
    } else if (ap.codec[0] != '\0') {
      displayArtist = String("AirPlay 1 • ") + String(ap.codec);
    } else {
      displayArtist = String("AirPlay 1 (RAOP)");
    }
    displayPct = (ap.durationSec > 0) ? static_cast<int>(ap.progressPct) : static_cast<int>(ap.volumePct);
    shouldSpin = (ap.state == AirPlayState::Playing);
  } else {
    displayTrack = srvStats.currentTrack;
    displayArtist = srvStats.currentArtist;
    displayBadge = "";
  }

  const bool useCoverArt = (!apActive && vinylCoverReady);
  constexpr int cx = 120;
  constexpr int cy = 122;

  String sig = String(apActive ? "1|" : "0|") + displayBadge + "|" + displayTrack + "|" + displayArtist;
  if (viewChanged || sig != lastSig) {
    lastSig = sig;
    lastPct = -1;
    lastCoverVer = vinylCoverVersion;
    lastCoverReady = useCoverArt;
    tft->fillRect(0, 26, 240, 268, COL_BG);
    if (apActive) {
      printCenteredText(displayBadge, 32, 1, COL_CYAN, COL_BG);
    }
    // Vinyl base circle + LP grooves clear of r=45 marker & r=32 cover label
    tft->fillCircle(cx, cy, 62, 0x10A2);
    tft->drawCircle(cx, cy, 62, apActive ? COL_CYAN : COL_BORDER);
    tft->drawCircle(cx, cy, 56, 0x2965);
    tft->drawCircle(cx, cy, 51, 0x2965);
    tft->drawCircle(cx, cy, 39, 0x2965);
    if (useCoverArt) {
      drawVinylCoverDisc(cx, cy, angleDeg);
    } else {
      tft->fillCircle(cx, cy, 20, apActive ? COL_CYAN : COL_AMBER);
      tft->fillCircle(cx, cy, 5, COL_BG);
    }
    // Tonearm
    tft->drawLine(196, 62, 168, 114, COL_WHITE);
    tft->drawLine(197, 62, 169, 114, COL_WHITE);
    tft->fillCircle(196, 62, 6, COL_MUTED);
    // Track text
    drawUtf8Text(16, 198, displayTrack, 1, COL_WHITE, COL_BG, 208);
    drawUtf8Text(16, 218, displayArtist, 1, COL_MUTED, COL_BG, 208);
    printCenteredText(tr("<< Trước  |  PLAY  |  >> Tiếp", "<< Prev  |  PLAY  |  >> Next"), 272, 1, COL_MUTED, COL_BG);
  } else if (useCoverArt != lastCoverReady || (useCoverArt && vinylCoverVersion != lastCoverVer)) {
    lastCoverReady = useCoverArt;
    lastCoverVer = vinylCoverVersion;
    if (useCoverArt) {
      drawVinylCoverDisc(cx, cy, angleDeg);
    } else {
      tft->fillCircle(cx, cy, 33, 0x10A2);
      tft->fillCircle(cx, cy, 20, apActive ? COL_CYAN : COL_AMBER);
      tft->fillCircle(cx, cy, 5, COL_BG);
    }
  }

  if (shouldSpin && (millis() - lastSpin >= 100)) {
    lastSpin = millis();
    // Erase old marker dot, advance angle, draw glowing dot on LP groove
    int oldX = cx + (int)(cosf(angleDeg * 0.01745f) * 45);
    int oldY = cy + (int)(sinf(angleDeg * 0.01745f) * 45);
    tft->fillCircle(oldX, oldY, 3, 0x10A2);
    angleDeg = fmodf(angleDeg + 15.0f, 360.0f);
    int newX = cx + (int)(cosf(angleDeg * 0.01745f) * 45);
    int newY = cy + (int)(sinf(angleDeg * 0.01745f) * 45);
    tft->fillCircle(newX, newY, 3, COL_CYAN);
    if (useCoverArt) {
      drawVinylCoverDisc(cx, cy, angleDeg);
    }
  }

  if (displayPct != lastPct) {
    lastPct = displayPct;
    tft->fillRoundRect(20, 244, 200, 8, 4, COL_CARD);
    int w = (200 * constrain(lastPct, 0, 100)) / 100;
    if (w > 4) tft->fillRoundRect(20, 244, w, 8, 4, apActive ? COL_CYAN : COL_GREEN);
  }
}

// GitHub Contributions & CI Screen State
String ghUsername = "HenryYT13";
int ghRepos = 0;
int ghFollowers = 0;
String ghLatestRepo = "deskflow-app";
String ghCiStatus = "PASS";
bool ghDirty = true;

inline void drawGitHubView(bool viewChanged) {
  if (!viewChanged && !ghDirty) return;
  ghDirty = false;
  tft->fillRect(0, 26, 240, 268, COL_BG);
  printCenteredText("GITHUB // @" + ghUsername, 32, 1, COL_CYAN, COL_BG);

  tft->fillRoundRect(14, 52, 212, 82, 8, COL_CARD);
  tft->drawRoundRect(14, 52, 212, 82, 8, COL_BORDER);
  drawUtf8Text(24, 62, "Repos: " + String(ghRepos) + "  |  Followers: " + String(ghFollowers), 1, COL_WHITE, COL_CARD, 192);
  drawUtf8Text(24, 82, "Latest: " + ghLatestRepo, 1, COL_AMBER, COL_CARD, 192);

  uint16_t ciCol = (ghCiStatus == "PASS") ? COL_GREEN : ((ghCiStatus == "FAIL") ? 0xF800 : COL_AMBER);
  tft->fillRoundRect(24, 104, 108, 20, 4, ciCol);
  drawUtf8Text(30, 109, "CI: " + ghCiStatus, 1, COL_BG, ciCol, 96);

  // Activity Heatmap Grid (14 cols x 5 rows)
  tft->fillRoundRect(14, 144, 212, 104, 8, COL_CARD);
  tft->drawRoundRect(14, 144, 212, 104, 8, COL_BORDER);
  drawUtf8Text(24, 152, "Contributions", 1, COL_MUTED, COL_CARD, 120);
  uint16_t shades[4] = {0x1945, 0x03A0, 0x05E0, 0x07E0};
  int seedBase = ghRepos * 7 + ghFollowers * 3 + ghLatestRepo.length();
  for (int c = 0; c < 14; c++) {
    for (int r = 0; r < 5; r++) {
      int lv = (seedBase + c * 5 + r * 3) % 4;
      tft->fillRoundRect(24 + c * 14, 170 + r * 14, 11, 11, 2, shades[lv]);
    }
  }
  printCenteredText("Synced from GitHub API", 268, 1, COL_MUTED, COL_BG);
}

// Full-Res 240x320 Strip Offscreen Screenshot Capture (2 passes x 240x160 -> RGB565 RLE -> HTTPS Upload)
class FullStripCaptureGFX : public Adafruit_GFX {
public:
  uint16_t* buf;
  int yOffset;
  int stripH;
  FullStripCaptureGFX(uint16_t* b, int yOff, int h) : Adafruit_GFX(240, 320), buf(b), yOffset(yOff), stripH(h) {}
  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    int ly = y - yOffset;
    if (x >= 0 && x < 240 && ly >= 0 && ly < stripH) buf[ly * 240 + x] = color;
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
    int x0 = max(0, (int)x), y0 = max(0, (int)y - yOffset);
    int x1 = min(239, (int)x + w - 1), y1 = min(stripH - 1, (int)y + h - 1 - yOffset);
    for (int yy = y0; yy <= y1; yy++)
      for (int xx = x0; xx <= x1; xx++)
        buf[yy * 240 + xx] = color;
  }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override { fillRect(x, y, w, 1, color); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) override { fillRect(x, y, 1, h, color); }
  void fillScreen(uint16_t color) override {
    for (int i = 0; i < 240 * stripH; i++) buf[i] = color;
  }
};

extern S3DisplayManager s3Display;
extern void drawPhysicalScreen();
extern String lastRenderedView;
extern String lastMenuSignature;
extern PubSubClient mqtt;
extern void addLog(String tag, String msg);

inline void captureAndUploadScreenshot() {
  if (WiFi.status() != WL_CONNECTED || !hwTft) return;

  // ESP32-S3 Fast Path: encode directly from PSRAM framebuffer in a single pass
  if (s3Display.isDoubleBuffered()) {
    constexpr size_t MAX_RLE_BYTES = 160UL * 1024UL;
    uint8_t* rleBuf = static_cast<uint8_t*>(
        MemoryManager::allocatePSRAM(MAX_RLE_BYTES, true, "shot_rle"));
    if (rleBuf != nullptr) {
      size_t rleLen = s3Display.encodeRleFrame(rleBuf, MAX_RLE_BYTES);
      if (rleLen > 0) {
        WiFiClientSecure client;
        HTTPClient http;
        if (deskflow::station::beginHttps(http, client, deskflow::station::HttpsRoute::screenshot)) {
          client.setTimeout(4);
          http.setTimeout(4000);
          http.addHeader("Content-Type", "application/octet-stream");
          int code = http.POST(rleBuf, rleLen);
          addLog("SHOT", "S3 1-pass PSRAM shot " + String(rleLen) + "B -> HTTP " + String(code));
          http.end();
        }
      }
      MemoryManager::free(rleBuf);
      return;
    }
  }

  // Fallback strip capture if PSRAM framebuffer is unavailable
  const int STRIP_H = 40;
  uint16_t* fb = static_cast<uint16_t*>(
      MemoryManager::allocate(240 * STRIP_H * sizeof(uint16_t), AllocPolicy::PreferInternal, "shot_strip"));
  if (!fb) { addLog("SHOT", "Out of heap for 240x320 capture"); return; }

  std::vector<uint8_t> rle;
  rle.reserve(8192);

  Adafruit_GFX* saved = tft;
  String savedLastView = lastRenderedView;
  String savedMenuSig = lastMenuSignature;

  for (int pass = 0; pass < 8; pass++) {
    memset(fb, 0, 240 * STRIP_H * sizeof(uint16_t));
    FullStripCaptureGFX cap(fb, pass * STRIP_H, STRIP_H);
    tft = &cap;
    lastRenderedView = "";
    lastMenuSignature = "";
    drawPhysicalScreen();
    tft = saved;
    yield();

    int total = 240 * STRIP_H;
    int i = 0;
    while (i < total) {
      uint16_t px = fb[i];
      uint8_t cnt = 1;
      while (i + cnt < total && cnt < 250 && fb[i + cnt] == px) cnt++;
      rle.push_back(cnt);
      rle.push_back((uint8_t)(px >> 8));
      rle.push_back((uint8_t)(px & 0xFF));
      i += cnt;
    }
    yield();
  }
  lastRenderedView = savedLastView;
  lastMenuSignature = savedMenuSig;
  MemoryManager::free(fb);

  {
    WiFiClientSecure client;
    HTTPClient http;
    if (deskflow::station::beginHttps(http, client, deskflow::station::HttpsRoute::screenshot)) {
      client.setTimeout(4);
      http.setTimeout(4000);
      http.addHeader("Content-Type", "application/octet-stream");
      int code = http.POST(rle.data(), rle.size());
      addLog("SHOT", "Uploaded " + String(rle.size()) + "B 240x320 -> HTTP " + String(code));
      http.end();
    }
  }
}

#endif
