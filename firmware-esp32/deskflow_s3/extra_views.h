#ifndef EXTRA_VIEWS_H
#define EXTRA_VIEWS_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <DeskFlowPeriodicTable.h>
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
extern bool stationEnglish;

// Quick Formulas & Periodic Table State
int formulaTab = 0; // 0 = Formulas, 1 = Periodic Table (118 elements)
int formulaIdx = 0;

inline int periodicCellX(uint8_t col) { return 3 + static_cast<int>(col) * 13; }
inline int periodicCellY(uint8_t row) { return (row < 7) ? (43 + static_cast<int>(row) * 13) : (138 + static_cast<int>(row - 7) * 13); }

inline void drawPeriodicTableCell(const deskflow::chemistry::PeriodicElement& e, bool selected) {
  const int x = periodicCellX(e.col);
  const int y = periodicCellY(e.row);
  const uint16_t col = deskflow::chemistry::categoryColor565(e.cat);
  if (selected) {
    tft->fillRect(x, y, 12, 12, 0xFFFF);
    tft->drawRect(x, y, 12, 12, COL_AMBER);
    tft->fillRect(x + 3, y + 3, 6, 6, col);
  } else {
    tft->fillRect(x, y, 12, 12, col);
    tft->drawRect(x, y, 12, 12, COL_BG);
  }
}

inline void drawPeriodicDetailCard(const deskflow::chemistry::PeriodicElement& e) {
  const uint16_t catCol = deskflow::chemistry::categoryColor565(e.cat);
  char massBuf[16];
  deskflow::chemistry::formatAtomicMass(e, massBuf, sizeof(massBuf));

  // Header counter update
  tft->fillRect(172, 27, 64, 14, COL_BG);
  char idxBuf[16];
  snprintf(idxBuf, sizeof(idxBuf), "%u/118", static_cast<unsigned>(e.z));
  drawUtf8Text(176, 29, String(idxBuf), 1, COL_AMBER, COL_BG, 60);

  // Bottom inspector card (y = 170..268)
  tft->fillRoundRect(8, 170, 224, 98, 8, COL_CARD);
  tft->drawRoundRect(8, 170, 224, 98, 8, catCol);

  // Left element badge tile
  tft->fillRoundRect(16, 178, 70, 82, 6, catCol);
  tft->setTextSize(1);
  tft->setTextColor(0x0000, catCol);
  tft->setCursor(21, 182);
  tft->print(static_cast<int>(e.z));

  tft->setTextSize(3);
  const int symLen = strlen(e.sym);
  const int symW = symLen * 18;
  tft->setCursor(16 + (70 - symW) / 2, 198);
  tft->print(e.sym);

  tft->setTextSize(1);
  const int massW = strlen(massBuf) * 6;
  tft->setCursor(16 + (70 - massW) / 2, 244);
  tft->print(massBuf);

  // Right details
  drawUtf8Text(94, 178, String(e.name), 1, COL_WHITE, COL_CARD, 132);
  drawUtf8Text(94, 198, String(deskflow::chemistry::categoryName(e.cat, stationEnglish)), 1, catCol, COL_CARD, 132);

  char gpBuf[40];
  if (e.group > 0) {
    snprintf(gpBuf, sizeof(gpBuf), stationEnglish ? "Grp %u  |  Per %u" : "Nhóm %u • Chu kỳ %u",
             static_cast<unsigned>(e.group), static_cast<unsigned>(e.period));
  } else {
    snprintf(gpBuf, sizeof(gpBuf), stationEnglish ? "f-block | Per %u" : "Khối f • Chu kỳ %u",
             static_cast<unsigned>(e.period));
  }
  drawUtf8Text(94, 218, String(gpBuf), 1, COL_CYAN, COL_CARD, 132);

  char metaBuf[44];
  snprintf(metaBuf, sizeof(metaBuf), "M=%s u • %s",
           massBuf, deskflow::chemistry::phaseName(e.phase, stationEnglish));
  drawUtf8Text(94, 238, String(metaBuf), 1, COL_GREEN, COL_CARD, 132);
}

inline void drawFormulasView(bool viewChanged) {
  static int lastTab = -1, lastIdx = -1;
  if (viewChanged) { lastTab = -1; lastIdx = -1; }
  if (!viewChanged && lastTab == formulaTab && lastIdx == formulaIdx) return;

  const bool sameTabStep = (!viewChanged && lastTab == formulaTab && lastIdx >= 0);
  const int prevIdx = lastIdx;
  lastTab = formulaTab;
  lastIdx = formulaIdx;

  if (formulaTab == 0) {
    tft->fillRect(0, 26, 240, 268, COL_BG);
    printCenteredText(tr("CÔNG THỨC NHANH", "QUICK FORMULAS"), 32, 1, COL_CYAN, COL_BG);
    tft->fillRoundRect(14, 52, 212, 206, 10, COL_CARD);
    tft->drawRoundRect(14, 52, 212, 206, 10, COL_BORDER);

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
    const int fIdx = ((formulaIdx % 8) + 8) % 8;
    const FItem& it = ITEMS[fIdx];
    tft->fillRoundRect(24, 64, 78, 18, 4, COL_CYAN);
    drawUtf8Text(30, 68, it.subj, 1, COL_BG, COL_CYAN, 70);
    drawUtf8Text(150, 68, String(fIdx + 1) + "/8", 1, COL_MUTED, COL_CARD, 60);
    drawUtf8Text(24, 94, it.title, 1, COL_AMBER, COL_CARD, 192);
    tft->drawFastHLine(24, 114, 192, COL_BORDER);
    printCenteredText(it.f1, 134, 1, COL_WHITE, COL_CARD);
    printCenteredText(it.f2, 166, 1, COL_GREEN, COL_CARD);
    printCenteredText(tr("<< / >> Đổi mục  |  PLAY Đổi tab", "<< / >> Item  |  PLAY Tab"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  // Tab 1: Full 118-element Periodic Table (18 columns x 9 rows) + Live Element Inspector
  const int curIdx = ((formulaIdx % deskflow::chemistry::kElementCount) + deskflow::chemistry::kElementCount) %
                     deskflow::chemistry::kElementCount;
  if (!sameTabStep) {
    tft->fillRect(0, 26, 240, 268, COL_BG);
    drawUtf8Text(8, 29, tr("BẢNG TUẦN HOÀN 118", "PERIODIC TABLE 118"), 1, COL_CYAN, COL_BG, 164);

    // Draw all 118 elements in the standard 18x9 periodic table layout
    for (int i = 0; i < deskflow::chemistry::kElementCount; ++i) {
      drawPeriodicTableCell(deskflow::chemistry::kPeriodicElements[i], i == curIdx);
    }
    // f-block link markers at (row=5, col=2) and (row=6, col=2)
    tft->drawRect(periodicCellX(2) + 1, periodicCellY(5) + 1, 10, 10, deskflow::chemistry::categoryColor565(deskflow::chemistry::CAT_LANTHANIDE));
    tft->drawRect(periodicCellX(2) + 1, periodicCellY(6) + 1, 10, 10, deskflow::chemistry::categoryColor565(deskflow::chemistry::CAT_ACTINIDE));

    printCenteredText(tr("<< / >> Nguyên tố  |  PLAY Tab", "<< / >> Element  |  PLAY Tab"), 274, 1, COL_MUTED, COL_BG);
  } else {
    const int oldIdx = ((prevIdx % deskflow::chemistry::kElementCount) + deskflow::chemistry::kElementCount) %
                       deskflow::chemistry::kElementCount;
    if (oldIdx != curIdx) {
      drawPeriodicTableCell(deskflow::chemistry::kPeriodicElements[oldIdx], false);
      drawPeriodicTableCell(deskflow::chemistry::kPeriodicElements[curIdx], true);
    }
  }
  drawPeriodicDetailCard(deskflow::chemistry::kPeriodicElements[curIdx]);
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
