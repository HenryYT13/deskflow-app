#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "DeskFlowKnttFormulas.h"
#include "DeskFlowMathRender.h"

// Minimal host stub to verify math layout, line counts, zero crashes across all 435 formulas,
// and render a visual 240x320 RGB preview image to /tmp/df_math_preview.ppm if requested.
static constexpr int W = 240;
static constexpr int H = 320;
static uint16_t fb[W * H];

static void putPx(int x, int y, uint16_t c) {
  if (x >= 0 && x < W && y >= 0 && y < H) fb[y * W + x] = c;
}
static void drawHLine(int x, int y, int w, uint16_t c) {
  for (int i = 0; i < w; ++i) putPx(x + i, y, c);
}
static void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (true) {
    putPx(x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

// Simple 5x7 ASCII fallback renderer for host preview verification
static int measureBase(uint16_t cp) {
  if (cp == ' ') return 4;
  return (cp < 0x80) ? 7 : 8;
}
static int drawBase(int x, int y, uint16_t cp, uint16_t fg, uint16_t /*bg*/) {
  if (cp < 0x80) {
    const auto* mg = deskflow::math::findMiniGlyph(static_cast<char>(cp));
    if (mg) {
      // Scale mini glyph 2x-ish (compact 6x8 box) for clear host preview
      for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < mg->w; ++c) {
          if (mg->rows[r] & (1u << (3 - c))) {
            putPx(x + c * 2, y + 1 + r, fg);
            putPx(x + c * 2 + 1, y + 1 + r, fg);
          }
        }
      }
      return mg->w * 2 + 1;
    }
  }
  // Draw small box for non-ASCII Vietnamese letters in host stub
  for (int dy = 1; dy <= 7; ++dy) {
    putPx(x + 1, y + dy, fg);
    putPx(x + 5, y + dy, fg);
  }
  drawHLine(x + 1, y + 1, 5, fg);
  drawHLine(x + 1, y + 7, 5, fg);
  return 7;
}

int main() {
  // 1. Preprocess LaTeX tests
  char buf[256];
  deskflow::math::preprocessLatex("$E = mc^2$", buf, sizeof(buf));
  assert(strcmp(buf, "E = mc^2") == 0);

  deskflow::math::preprocessLatex("$\\Delta = b^2 - 4ac$", buf, sizeof(buf));
  assert(strstr(buf, "\xCE\x94") != nullptr); // Δ
  assert(strchr(buf, '$') == nullptr);

  // Excel cell ref must preserve $
  deskflow::math::preprocessLatex("=B2/SUM($B$2:$B$10)", buf, sizeof(buf));
  assert(strcmp(buf, "=B2/SUM($B$2:$B$10)") == 0);

  // 2. Render EVERY ONE of the 435 KNTT formulas with zero crashes or infinite loops
  for (int i = 0; i < deskflow::kntt::kFormulaCount; ++i) {
    const auto& f = deskflow::kntt::kFormulas[i];
    int endY = deskflow::math::drawMathWrapped(
        16, 100, f.formula, 208, 6, 18, 0xFFFF, 0x10A2,
        measureBase, drawBase, putPx, drawHLine, drawLine);
    assert(endY > 100 && endY <= 100 + 6 * 18);
  }

  // 3. Render sample visual preview card to /tmp/df_math_preview.ppm
  std::memset(fb, 0, sizeof(fb));
  const char* samples[] = {
    "a^m\xC2\xB7""a^n = a^(m+n)",
    "n = p_1^(a1)\xC2\xB7p_2^(a2)\xC2\xB7...\xC2\xB7p_k^(ak)",
    "\xE2\x88\x9A""a \xE2\x89\xA5 0; (\xE2\x88\x9A""a)^2 = a",
    "$\\Delta = b^2 - 4ac; x = \\frac{-b \\pm \\sqrt{\\Delta}}{2a}$",
    "S_xq = 2(a+b)h; S = \xCF\x80\xC2\xB7r^2",
    "a \xE2\x8B\xAE b \xE2\x87\x94 a = bk; x \xE2\x88\x88 \xE2\x84\x95",
    "\xE2\x88\xA0""A + \xE2\x88\xA0""B = 180\xC2\xB0; a \xE2\x9F\x82 b; c \xE2\x88\xA5 d",
    "=B2/SUM($B$2:$B$10)",
  };
  int y = 16;
  for (const char* s : samples) {
    y = deskflow::math::drawMathWrapped(
        10, y, s, 220, 2, 24, 0xFFFF, 0x0000,
        measureBase, drawBase, putPx, drawHLine, drawLine);
    y += 10;
  }

  if (FILE* fp = std::fopen("/tmp/df_math_preview.ppm", "wb")) {
    std::fprintf(fp, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; ++i) {
      uint16_t c = fb[i];
      uint8_t r = ((c >> 11) & 0x1F) * 255 / 31;
      uint8_t g = ((c >> 5) & 0x3F) * 255 / 63;
      uint8_t b = (c & 0x1F) * 255 / 31;
      uint8_t rgb[3] = {r, g, b};
      std::fwrite(rgb, 1, 3, fp);
    }
    std::fclose(fp);
  }

  std::printf("PASS test_math_render (all %d KNTT formulas + LaTeX + Excel verified)\n",
              deskflow::kntt::kFormulaCount);
  return 0;
}
