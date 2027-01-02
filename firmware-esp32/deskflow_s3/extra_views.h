#ifndef EXTRA_VIEWS_H
#define EXTRA_VIEWS_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <DeskFlowPeriodicTable.h>
#include <DeskFlowKnttFormulas.h>
#include <DeskFlowMathRender.h>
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

// Hierarchical Formulas (SGK KNTT 2027 vs Custom) & 118-Element Periodic Table State
enum FormulaScreenLevel : uint8_t {
  FLEVEL_ROOT = 0,
  FLEVEL_BAND = 1,
  FLEVEL_GRADE = 2,
  FLEVEL_SUBJECT = 3,
  FLEVEL_KNTT_VIEW = 4,
  FLEVEL_CUSTOM_VIEW = 5,
  FLEVEL_PERIODIC = 6
};

struct CustomFormulaItem {
  char subject[24];
  char title[48];
  char formula[116];
  char note[96];
};

static constexpr int kMaxCustomFormulas = 12;
CustomFormulaItem customFormulas[kMaxCustomFormulas];
int customFormulaCount = 0;

FormulaScreenLevel formulaLevel = FLEVEL_ROOT;
int formulaCursor = 0;
int formulaSelectedBand = 1; // Default highlight: K6 - K9
uint8_t formulaSelectedGrade = 8;
uint8_t formulaSelectedSubjectId = 0;
int formulaItemIdx = 0;
int periodicElementIdx = 0;
uint32_t formulaStateVersion = 1;

inline void syncCustomFormulasFromJson(JsonArrayConst arr) {
  int count = 0;
  for (JsonVariantConst v : arr) {
    if (count >= kMaxCustomFormulas) break;
    const char* s = v["s"] | (v["subject"] | "Khác");
    const char* t = v["t"] | (v["title"] | "");
    const char* f = v["f"] | (v["formula"] | "");
    const char* n = v["n"] | (v["note"] | "");
    if (!t[0] && !f[0]) continue;
    strlcpy(customFormulas[count].subject, s, sizeof(customFormulas[count].subject));
    strlcpy(customFormulas[count].title, t, sizeof(customFormulas[count].title));
    strlcpy(customFormulas[count].formula, f, sizeof(customFormulas[count].formula));
    strlcpy(customFormulas[count].note, n, sizeof(customFormulas[count].note));
    count++;
  }
  customFormulaCount = count;
  if (customFormulaCount == 0) {
    formulaItemIdx = 0;
  } else if (formulaLevel == FLEVEL_CUSTOM_VIEW && formulaItemIdx >= customFormulaCount) {
    formulaItemIdx = 0;
  }
  formulaStateVersion++;
}

inline int formulaOptionCountForLevel() {
  switch (formulaLevel) {
    case FLEVEL_ROOT: return 3;
    case FLEVEL_BAND: return deskflow::kntt::kBandCount + 1;
    case FLEVEL_GRADE: {
      const auto& b = deskflow::kntt::kGradeBands[formulaSelectedBand];
      return static_cast<int>(b.endGrade - b.startGrade + 1) + 1;
    }
    case FLEVEL_SUBJECT: {
      uint8_t subjIds[deskflow::kntt::kSubjectCount];
      int nSubj = deskflow::kntt::subjectsForGrade(formulaSelectedGrade, subjIds, deskflow::kntt::kSubjectCount);
      return (nSubj > 0) ? (nSubj + 1) : 1;
    }
    default: return 1;
  }
}

inline void handleFormulasNext() {
  if (formulaLevel == FLEVEL_KNTT_VIEW) {
    const int n = deskflow::kntt::countForGradeSubject(formulaSelectedGrade, formulaSelectedSubjectId);
    if (n > 0) formulaItemIdx = (formulaItemIdx + 1) % n;
  } else if (formulaLevel == FLEVEL_CUSTOM_VIEW) {
    if (customFormulaCount > 0) formulaItemIdx = (formulaItemIdx + 1) % customFormulaCount;
  } else if (formulaLevel == FLEVEL_PERIODIC) {
    periodicElementIdx = (periodicElementIdx + 1) % deskflow::chemistry::kElementCount;
  } else {
    const int n = formulaOptionCountForLevel();
    if (n > 0) formulaCursor = (formulaCursor + 1) % n;
  }
  formulaStateVersion++;
}

inline void handleFormulasPrev() {
  if (formulaLevel == FLEVEL_KNTT_VIEW) {
    const int n = deskflow::kntt::countForGradeSubject(formulaSelectedGrade, formulaSelectedSubjectId);
    if (n > 0) formulaItemIdx = (formulaItemIdx - 1 + n) % n;
  } else if (formulaLevel == FLEVEL_CUSTOM_VIEW) {
    if (customFormulaCount > 0) formulaItemIdx = (formulaItemIdx - 1 + customFormulaCount) % customFormulaCount;
  } else if (formulaLevel == FLEVEL_PERIODIC) {
    periodicElementIdx = (periodicElementIdx - 1 + deskflow::chemistry::kElementCount) % deskflow::chemistry::kElementCount;
  } else {
    const int n = formulaOptionCountForLevel();
    if (n > 0) formulaCursor = (formulaCursor - 1 + n) % n;
  }
  formulaStateVersion++;
}

inline void handleFormulasPlay() {
  switch (formulaLevel) {
    case FLEVEL_ROOT:
      if (formulaCursor == 0) {
        formulaLevel = FLEVEL_BAND;
        formulaCursor = 1; // Highlight K6 - K9 first since it has 435 formulas
      } else if (formulaCursor == 1) {
        formulaLevel = FLEVEL_CUSTOM_VIEW;
        formulaItemIdx = 0;
      } else {
        formulaLevel = FLEVEL_PERIODIC;
      }
      break;
    case FLEVEL_BAND:
      if (formulaCursor >= 0 && formulaCursor < deskflow::kntt::kBandCount) {
        formulaSelectedBand = formulaCursor;
        formulaLevel = FLEVEL_GRADE;
        formulaCursor = 0;
      } else {
        formulaLevel = FLEVEL_ROOT;
        formulaCursor = 0;
      }
      break;
    case FLEVEL_GRADE: {
      const auto& b = deskflow::kntt::kGradeBands[formulaSelectedBand];
      const int nGrades = static_cast<int>(b.endGrade - b.startGrade + 1);
      if (formulaCursor >= 0 && formulaCursor < nGrades) {
        formulaSelectedGrade = static_cast<uint8_t>(b.startGrade + formulaCursor);
        formulaLevel = FLEVEL_SUBJECT;
        formulaCursor = 0;
      } else {
        formulaLevel = FLEVEL_BAND;
        formulaCursor = formulaSelectedBand;
      }
      break;
    }
    case FLEVEL_SUBJECT: {
      uint8_t subjIds[deskflow::kntt::kSubjectCount];
      const int nSubj = deskflow::kntt::subjectsForGrade(formulaSelectedGrade, subjIds, deskflow::kntt::kSubjectCount);
      if (nSubj > 0 && formulaCursor >= 0 && formulaCursor < nSubj) {
        formulaSelectedSubjectId = subjIds[formulaCursor];
        formulaItemIdx = 0;
        formulaLevel = FLEVEL_KNTT_VIEW;
      } else {
        const auto& b = deskflow::kntt::kGradeBands[formulaSelectedBand];
        formulaLevel = FLEVEL_GRADE;
        formulaCursor = constrain(static_cast<int>(formulaSelectedGrade) - static_cast<int>(b.startGrade),
                                  0, static_cast<int>(b.endGrade - b.startGrade));
      }
      break;
    }
    case FLEVEL_KNTT_VIEW:
      formulaLevel = FLEVEL_SUBJECT;
      break;
    case FLEVEL_CUSTOM_VIEW:
      formulaLevel = FLEVEL_ROOT;
      formulaCursor = 1;
      break;
    case FLEVEL_PERIODIC:
      formulaLevel = FLEVEL_ROOT;
      formulaCursor = 2;
      break;
  }
  formulaStateVersion++;
}

inline int drawMathTextWrapped(int x, int y, const char* text, int maxW, int maxLines, int lineH, uint16_t fg, uint16_t bg, bool largeFont = false) {
  if (!tft || !text || !text[0] || maxLines <= 0) return y;
  auto drawSingleGlyph = [](const VnFont& font, int gx, int gy, int yShift, uint16_t cp, uint16_t cfg, uint16_t cbg) -> int {
    char u8[4] = {0, 0, 0, 0};
    if (cp < 0x80) {
      u8[0] = static_cast<char>(cp);
    } else if (cp < 0x800) {
      u8[0] = static_cast<char>(0xC0 | (cp >> 6));
      u8[1] = static_cast<char>(0x80 | (cp & 0x3F));
    } else {
      u8[0] = static_cast<char>(0xE0 | (cp >> 12));
      u8[1] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
      u8[2] = static_cast<char>(0x80 | (cp & 0x3F));
    }
    vnDrawText(tft, font, gx, max(0, gy - yShift), u8, cfg, cbg);
    const VnGlyph* g = vnFindGlyph(font, cp);
    if (!g) g = vnFindGlyph(font, '?');
    return g ? static_cast<int>(pgm_read_byte(&g->xAdv)) : 6;
  };
  auto measurePx12 = [](uint16_t cp) -> int {
    const VnGlyph* g = vnFindGlyph(vnFont12, cp);
    if (!g) g = vnFindGlyph(vnFont12, '?');
    return g ? static_cast<int>(pgm_read_byte(&g->xAdv)) : 6;
  };
  auto drawPx12 = [](int gx, int gy, uint16_t cp, uint16_t cfg, uint16_t cbg) -> int {
    char u8[4] = {0, 0, 0, 0};
    if (cp < 0x80) u8[0] = static_cast<char>(cp);
    else if (cp < 0x800) { u8[0] = static_cast<char>(0xC0 | (cp >> 6)); u8[1] = static_cast<char>(0x80 | (cp & 0x3F)); }
    else { u8[0] = static_cast<char>(0xE0 | (cp >> 12)); u8[1] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); u8[2] = static_cast<char>(0x80 | (cp & 0x3F)); }
    vnDrawText(tft, vnFont12, gx, max(0, gy - 5), u8, cfg, cbg);
    const VnGlyph* g = vnFindGlyph(vnFont12, cp);
    if (!g) g = vnFindGlyph(vnFont12, '?');
    return g ? static_cast<int>(pgm_read_byte(&g->xAdv)) : 6;
  };
  auto measureBase = [largeFont](uint16_t cp) -> int {
    const VnFont& f = largeFont ? vnFont17 : vnFont12;
    const VnGlyph* g = vnFindGlyph(f, cp);
    if (!g) g = vnFindGlyph(f, '?');
    return g ? static_cast<int>(pgm_read_byte(&g->xAdv)) : (largeFont ? 9 : 6);
  };
  auto drawBase = [largeFont, drawSingleGlyph](int gx, int gy, uint16_t cp, uint16_t cfg, uint16_t cbg) -> int {
    return drawSingleGlyph(largeFont ? vnFont17 : vnFont12, gx, gy, largeFont ? 7 : 5, cp, cfg, cbg);
  };
  auto drawPx = [](int px, int py, uint16_t col) { tft->drawPixel(px, py, col); };
  auto drawHL = [](int px, int py, int w, uint16_t col) { tft->drawFastHLine(px, py, w, col); };
  auto drawLn = [](int x0, int y0, int x1, int y1, uint16_t col) { tft->drawLine(x0, y0, x1, y1, col); };
  return deskflow::math::drawMathWrapped(
      x, y, text, maxW, maxLines, lineH, fg, bg,
      measureBase, drawBase, drawPx, drawHL, drawLn,
      largeFont, largeFont ? +measurePx12 : nullptr, largeFont ? +drawPx12 : nullptr);
}

inline int drawAutoSizedMathFormula(int x, int y, const char* text, int maxW, int availH, uint16_t fg, uint16_t bg) {
  if (!tft || !text || !text[0]) return y;
  auto measure17 = [](uint16_t cp) -> int {
    const VnGlyph* g = vnFindGlyph(vnFont17, cp);
    if (!g) g = vnFindGlyph(vnFont17, '?');
    return g ? static_cast<int>(pgm_read_byte(&g->xAdv)) : 9;
  };
  auto measure12 = [](uint16_t cp) -> int {
    const VnGlyph* g = vnFindGlyph(vnFont12, cp);
    if (!g) g = vnFindGlyph(vnFont12, '?');
    return g ? static_cast<int>(pgm_read_byte(&g->xAdv)) : 6;
  };
  auto nopDraw = [](int, int, uint16_t, uint16_t, uint16_t) -> int { return 0; };
  auto nopPx = [](int, int, uint16_t) {};
  auto nopHL = [](int, int, int, uint16_t) {};
  auto nopLn = [](int, int, int, int, uint16_t) {};

  const int maxLargeLines = max(1, availH / 26);
  int lines17 = 0;
  deskflow::math::drawMathWrapped(
      x, y, text, maxW, maxLargeLines, 26, fg, bg,
      measure17, nopDraw, nopPx, nopHL, nopLn,
      true, +measure12, nullptr, false, &lines17);

  if (lines17 <= maxLargeLines) {
    return drawMathTextWrapped(x, y, text, maxW, maxLargeLines, 26, fg, bg, true);
  }
  const int maxSmallLines = max(1, availH / 19);
  return drawMathTextWrapped(x, y, text, maxW, maxSmallLines, 19, fg, bg, false);
}

inline int drawWrappedUtf8(int x, int y, const char* text, int maxW, int maxLines, int lineH, uint16_t fg, uint16_t bg) {
  if (!text || !text[0] || maxLines <= 0) return y;
  String src(text);
  src.trim();
  int len = src.length();
  int pos = 0;
  int linesDrawn = 0;

  while (pos < len && linesDrawn < maxLines) {
    while (pos < len && src[pos] == ' ') pos++;
    if (pos >= len) break;

    int lastGoodEnd = pos;
    int lastSpaceEnd = -1;
    int i = pos;
    while (i < len) {
      uint8_t c = static_cast<uint8_t>(src[i]);
      int charLen = 1;
      if ((c & 0xE0) == 0xC0) charLen = 2;
      else if ((c & 0xF0) == 0xE0) charLen = 3;
      else if ((c & 0xF8) == 0xF0) charLen = 4;
      if (i + charLen > len) charLen = len - i;

      String cand = src.substring(pos, i + charLen);
      if (vnTextWidth(vnFont12, cand.c_str()) > maxW) break;
      lastGoodEnd = i + charLen;
      if (src[i] == ' ') lastSpaceEnd = i;
      i += charLen;
    }

    int splitEnd = lastGoodEnd;
    if (lastGoodEnd < len && lastSpaceEnd > pos) {
      splitEnd = lastSpaceEnd;
    }
    if (splitEnd <= pos) {
      // Advance at least one UTF-8 character to avoid infinite loop
      uint8_t c = static_cast<uint8_t>(src[pos]);
      int charLen = ((c & 0xE0) == 0xC0) ? 2 : (((c & 0xF0) == 0xE0) ? 3 : (((c & 0xF8) == 0xF0) ? 4 : 1));
      splitEnd = min(len, pos + charLen);
    }

    String line = src.substring(pos, splitEnd);
    line.trim();
    const bool hasMore = (splitEnd < len);
    if (linesDrawn == maxLines - 1 && hasMore) {
      drawUtf8Text(x, y, line + "...", 1, fg, bg, maxW);
    } else {
      drawUtf8Text(x, y, line, 1, fg, bg, maxW);
    }
    y += lineH;
    linesDrawn++;
    pos = splitEnd;
  }
  return y;
}

inline void drawFormulaMenuRow(int y, int h, const String& label, const String& badge, bool selected, uint16_t accent) {
  const uint16_t fillCol = selected ? COL_CARD : COL_BG;
  const uint16_t borderCol = selected ? accent : COL_BORDER;
  tft->fillRoundRect(10, y, 220, h, 7, fillCol);
  tft->drawRoundRect(10, y, 220, h, 7, borderCol);
  if (selected) {
    tft->fillRect(10, y + 4, 3, h - 8, accent);
  }
  const int textY = y + (h - 10) / 2;
  int badgeW = 0;
  if (badge.length() > 0) {
    badgeW = vnTextWidth(vnFont12, badge.c_str()) + 8;
    drawUtf8Text(224 - badgeW + 4, textY, badge, 1, selected ? accent : COL_MUTED, fillCol, badgeW);
  }
  String left = (selected ? "> " : "  ") + label;
  drawUtf8Text(16, textY, left, 1, selected ? COL_WHITE : COL_MUTED, fillCol, 202 - badgeW);
}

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
  static uint32_t lastVer = 0;
  static int lastLevel = -1;
  static int lastPeriodicIdx = -1;
  if (viewChanged) {
    lastVer = 0;
    lastLevel = -1;
    lastPeriodicIdx = -1;
  }
  if (!viewChanged && lastVer == formulaStateVersion) return;

  const bool samePeriodicStep =
      (!viewChanged && lastLevel == static_cast<int>(FLEVEL_PERIODIC) &&
       formulaLevel == FLEVEL_PERIODIC && lastPeriodicIdx >= 0);
  const int prevPeriodicIdx = lastPeriodicIdx;
  lastVer = formulaStateVersion;
  lastLevel = static_cast<int>(formulaLevel);
  lastPeriodicIdx = periodicElementIdx;

  // Level 6: Full 118-element Periodic Table (18 columns x 9 rows) + Live Element Inspector
  if (formulaLevel == FLEVEL_PERIODIC) {
    const int curIdx = ((periodicElementIdx % deskflow::chemistry::kElementCount) + deskflow::chemistry::kElementCount) %
                       deskflow::chemistry::kElementCount;
    if (!samePeriodicStep) {
      tft->fillRect(0, 26, 240, 268, COL_BG);
      drawUtf8Text(8, 29, tr("BẢNG TUẦN HOÀN 118", "PERIODIC TABLE 118"), 1, COL_CYAN, COL_BG, 164);

      for (int i = 0; i < deskflow::chemistry::kElementCount; ++i) {
        drawPeriodicTableCell(deskflow::chemistry::kPeriodicElements[i], i == curIdx);
      }
      tft->drawRect(periodicCellX(2) + 1, periodicCellY(5) + 1, 10, 10, deskflow::chemistry::categoryColor565(deskflow::chemistry::CAT_LANTHANIDE));
      tft->drawRect(periodicCellX(2) + 1, periodicCellY(6) + 1, 10, 10, deskflow::chemistry::categoryColor565(deskflow::chemistry::CAT_ACTINIDE));

      printCenteredText(tr("<< / >> Nguyên tố  |  PLAY Quay lại", "<< / >> Element  |  PLAY Back"), 274, 1, COL_MUTED, COL_BG);
    } else {
      const int oldIdx = ((prevPeriodicIdx % deskflow::chemistry::kElementCount) + deskflow::chemistry::kElementCount) %
                         deskflow::chemistry::kElementCount;
      if (oldIdx != curIdx) {
        drawPeriodicTableCell(deskflow::chemistry::kPeriodicElements[oldIdx], false);
        drawPeriodicTableCell(deskflow::chemistry::kPeriodicElements[curIdx], true);
      }
    }
    drawPeriodicDetailCard(deskflow::chemistry::kPeriodicElements[curIdx]);
    return;
  }

  tft->fillRect(0, 26, 240, 268, COL_BG);

  // Level 0: Source Picker (SGK KNTT 2027 vs Custom vs Periodic Table 118)
  if (formulaLevel == FLEVEL_ROOT) {
    printCenteredText(tr("CÔNG THỨC & BTH", "FORMULAS & PERIODIC"), 32, 1, COL_CYAN, COL_BG);
    drawFormulaMenuRow(58, 56, tr("Công thức SGK KNTT (2027)", "KNTT 2027 Textbook"),
                       String(deskflow::kntt::kFormulaCount), formulaCursor == 0, COL_CYAN);
    drawFormulaMenuRow(124, 56, tr("Công thức Custom", "Custom Formulas"),
                       String(customFormulaCount), formulaCursor == 1, COL_AMBER);
    drawFormulaMenuRow(190, 56, tr("Bảng Tuần Hoàn 118", "Periodic Table 118"),
                       "118", formulaCursor == 2, COL_GREEN);
    printCenteredText(tr("<< / >> Chọn  |  PLAY Mở", "<< / >> Select  |  PLAY Open"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  // Level 1: Grade Band Picker (K1-K5, K6-K9, K10-K12)
  if (formulaLevel == FLEVEL_BAND) {
    printCenteredText(tr("SGK KNTT (2027) • CẤP HỌC", "KNTT (2027) • GRADE BAND"), 32, 1, COL_CYAN, COL_BG);
    for (int i = 0; i < deskflow::kntt::kBandCount; ++i) {
      const auto& b = deskflow::kntt::kGradeBands[i];
      const int cnt = deskflow::kntt::countForBand(i);
      String badge = (cnt > 0) ? (String(cnt) + " CT") : tr("Sắp có", "Soon");
      drawFormulaMenuRow(54 + i * 48, 42, String(b.label) + "  " + (stationEnglish ? b.subtitleEn : b.subtitleVi),
                         badge, formulaCursor == i, cnt > 0 ? COL_CYAN : COL_AMBER);
    }
    drawFormulaMenuRow(54 + deskflow::kntt::kBandCount * 48, 36, tr("<- Quay lại", "<- Back"),
                       "", formulaCursor == deskflow::kntt::kBandCount, COL_MUTED);
    printCenteredText(tr("<< / >> Chọn cấp  |  PLAY Mở", "<< / >> Pick band  |  PLAY Open"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  // Level 2: Grade Picker (Khối start..end)
  if (formulaLevel == FLEVEL_GRADE) {
    const auto& b = deskflow::kntt::kGradeBands[formulaSelectedBand];
    const int nGrades = static_cast<int>(b.endGrade - b.startGrade + 1);
    printCenteredText(String("SGK KNTT • ") + b.label, 32, 1, COL_CYAN, COL_BG);
    const int rowStep = (nGrades >= 5) ? 34 : 40;
    const int rowH = (nGrades >= 5) ? 30 : 35;
    for (int i = 0; i < nGrades; ++i) {
      const uint8_t g = static_cast<uint8_t>(b.startGrade + i);
      const int cnt = deskflow::kntt::countForGrade(g);
      String label = String(tr("Khối ", "Grade ")) + String(g);
      String badge = (cnt > 0) ? (String(cnt) + " CT") : tr("Trống", "Empty");
      drawFormulaMenuRow(52 + i * rowStep, rowH, label, badge, formulaCursor == i, cnt > 0 ? COL_CYAN : COL_AMBER);
    }
    drawFormulaMenuRow(52 + nGrades * rowStep, rowH, tr("<- Quay lại", "<- Back"),
                       "", formulaCursor == nGrades, COL_MUTED);
    printCenteredText(tr("<< / >> Chọn khối  |  PLAY Mở", "<< / >> Pick grade  |  PLAY Open"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  // Level 3: Subject Picker for Selected Grade
  if (formulaLevel == FLEVEL_SUBJECT) {
    uint8_t subjIds[deskflow::kntt::kSubjectCount];
    const int nSubj = deskflow::kntt::subjectsForGrade(formulaSelectedGrade, subjIds, deskflow::kntt::kSubjectCount);
    printCenteredText(String(tr("SGK KNTT • KHỐI ", "KNTT • GRADE ")) + String(formulaSelectedGrade), 32, 1, COL_CYAN, COL_BG);
    if (nSubj == 0) {
      tft->fillRoundRect(12, 62, 216, 166, 10, COL_CARD);
      tft->drawRoundRect(12, 62, 216, 166, 10, COL_AMBER);
      printCenteredText(tr("Chưa có dữ liệu SGK", "No textbook data yet"), 102, 1, COL_AMBER, COL_CARD);
      drawWrappedUtf8(24, 132,
                      tr("Hiện đã tích hợp đủ K6 - K9 (435 công thức). Dữ liệu K1 - K5 & K10 - K12 sẽ cập nhật sau.",
                         "K6 - K9 (435 formulas) is ready. K1 - K5 & K10 - K12 data coming soon."),
                      192, 4, 18, COL_MUTED, COL_CARD);
      printCenteredText(tr("PLAY: Quay lại chọn khối", "PLAY: Back to grades"), 272, 1, COL_MUTED, COL_BG);
      return;
    }
    const int rowStep = (nSubj >= 5) ? 34 : 40;
    const int rowH = (nSubj >= 5) ? 30 : 35;
    for (int i = 0; i < nSubj; ++i) {
      const uint8_t sid = subjIds[i];
      const int cnt = deskflow::kntt::countForGradeSubject(formulaSelectedGrade, sid);
      drawFormulaMenuRow(52 + i * rowStep, rowH, String(deskflow::kntt::subjectShortName(sid)),
                         String(cnt) + " CT", formulaCursor == i, COL_GREEN);
    }
    drawFormulaMenuRow(52 + nSubj * rowStep, rowH, tr("<- Quay lại", "<- Back"),
                       "", formulaCursor == nSubj, COL_MUTED);
    printCenteredText(tr("<< / >> Chọn môn  |  PLAY Xem", "<< / >> Pick subject  |  PLAY View"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  // Level 4: KNTT Formula Card Viewer
  if (formulaLevel == FLEVEL_KNTT_VIEW) {
    const int total = deskflow::kntt::countForGradeSubject(formulaSelectedGrade, formulaSelectedSubjectId);
    const int cur = (total > 0) ? (((formulaItemIdx % total) + total) % total) : 0;
    const deskflow::kntt::KnttFormula* item =
        deskflow::kntt::formulaForGradeSubjectAt(formulaSelectedGrade, formulaSelectedSubjectId, cur);

    String hdr = String("K") + String(formulaSelectedGrade) + " • " +
                 String(deskflow::kntt::subjectShortName(formulaSelectedSubjectId));
    drawUtf8Text(10, 30, hdr, 1, COL_CYAN, COL_BG, 155);
    String cntStr = String(cur + 1) + "/" + String(total);
    int cntW = vnTextWidth(vnFont12, cntStr.c_str());
    drawUtf8Text(230 - cntW, 30, cntStr, 1, COL_AMBER, COL_BG, cntW + 4);

    tft->fillRoundRect(8, 48, 224, 214, 10, COL_CARD);
    tft->drawRoundRect(8, 48, 224, 214, 10, COL_CYAN);

    if (item) {
      String chLine = (item->volume > 0 ? (String("T") + String(item->volume) + " • ") : String("")) + String(item->chapter);
      drawUtf8Text(16, 56, chLine, 1, COL_MUTED, COL_CARD, 208);
      int nextY = 74;
      if (vnTextWidth(vnFont17, item->title) <= 208) {
        drawUtf8Text(16, nextY + 2, item->title, 2, COL_AMBER, COL_CARD, 208);
        nextY += 23;
      } else {
        nextY = drawWrappedUtf8(16, nextY, item->title, 208, 2, 16, COL_AMBER, COL_CARD);
      }
      tft->drawFastHLine(16, nextY + 2, 208, COL_BORDER);
      nextY += 12;
      const bool hasNote = (item->note && item->note[0] != '\0');
      const int formulaBudgetH = hasNote ? max(78, 212 - nextY) : max(104, 256 - nextY);
      nextY = drawAutoSizedMathFormula(16, nextY, item->formula, 208, formulaBudgetH, COL_WHITE, COL_CARD);
      if (hasNote && nextY < 246) {
        int remLines = max(1, (256 - nextY) / 16);
        drawMathTextWrapped(16, nextY + 4, item->note, 208, min(3, remLines), 16, COL_GREEN, COL_CARD, false);
      }
    }
    printCenteredText(tr("<< / >> Đổi CT  |  PLAY Quay lại", "<< / >> Next/Prev  |  PLAY Back"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  // Level 5: Custom Formulas Viewer (synced from Web/App via MQTT)
  drawUtf8Text(10, 30, tr("CÔNG THỨC CUSTOM", "CUSTOM FORMULAS"), 1, COL_AMBER, COL_BG, 165);
  if (customFormulaCount == 0) {
    tft->fillRoundRect(12, 54, 216, 184, 10, COL_CARD);
    tft->drawRoundRect(12, 54, 216, 184, 10, COL_BORDER);
    printCenteredText(tr("Chưa có công thức Custom", "No Custom Formulas"), 96, 1, COL_AMBER, COL_CARD);
    drawWrappedUtf8(24, 128,
                    tr("Thêm công thức riêng tại Web/App DeskFlow (mục Công thức Custom). Trạm sẽ tự đồng bộ qua MQTT.",
                       "Add personal formulas in DeskFlow Web/App (Custom tab). Station syncs automatically over MQTT."),
                    192, 4, 18, COL_MUTED, COL_CARD);
    printCenteredText(tr("PLAY: Quay lại", "PLAY: Back"), 272, 1, COL_MUTED, COL_BG);
    return;
  }

  const int cur = ((formulaItemIdx % customFormulaCount) + customFormulaCount) % customFormulaCount;
  const CustomFormulaItem& cf = customFormulas[cur];
  String cntStr = String(cur + 1) + "/" + String(customFormulaCount);
  int cntW = vnTextWidth(vnFont12, cntStr.c_str());
  drawUtf8Text(230 - cntW, 30, cntStr, 1, COL_AMBER, COL_BG, cntW + 4);

  tft->fillRoundRect(8, 48, 224, 214, 10, COL_CARD);
  tft->drawRoundRect(8, 48, 224, 214, 10, COL_AMBER);
  drawUtf8Text(16, 56, String(cf.subject), 1, COL_CYAN, COL_CARD, 208);
  int nextY = 74;
  if (vnTextWidth(vnFont17, cf.title) <= 208) {
    drawUtf8Text(16, nextY + 2, cf.title, 2, COL_AMBER, COL_CARD, 208);
    nextY += 23;
  } else {
    nextY = drawWrappedUtf8(16, nextY, cf.title, 208, 2, 16, COL_AMBER, COL_CARD);
  }
  tft->drawFastHLine(16, nextY + 2, 208, COL_BORDER);
  nextY += 12;
  const bool hasNote = (cf.note[0] != '\0');
  const int formulaBudgetH = hasNote ? max(78, 212 - nextY) : max(104, 256 - nextY);
  nextY = drawAutoSizedMathFormula(16, nextY, cf.formula, 208, formulaBudgetH, COL_WHITE, COL_CARD);
  if (hasNote && nextY < 246) {
    int remLines = max(1, (256 - nextY) / 16);
    drawMathTextWrapped(16, nextY + 4, cf.note, 208, min(3, remLines), 16, COL_GREEN, COL_CARD, false);
  }
  printCenteredText(tr("<< / >> Đổi CT  |  PLAY Quay lại", "<< / >> Next/Prev  |  PLAY Back"), 272, 1, COL_MUTED, COL_BG);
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
