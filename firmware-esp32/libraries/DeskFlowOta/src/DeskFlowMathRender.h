#pragma once

// Native ST7789 Mathematical & LaTeX Formula Renderer for DeskFlow (ESP32-S3 & ESP32 Classic).
// Renders:
//  - Raised superscripts: ^2, ^(m+n), ^{2n+1}, Unicode superscripts
//  - Lowered subscripts:  _1, _xq, _(a), _{max}, Unicode subscripts
//  - Simultaneous sub+sup: p_1^(a1)
//  - Stacked fractions:   \frac{num}{den}
//  - Radical with overbar: √a, √(a+b), \sqrt{b^2-4ac}, ∛x
//  - Crisp 8x11 math symbol glyphs: ≤ ≥ ≠ ≈ ∼ ± ∓ × · ÷ − → ← ⇒ ⇔ ∈ ∪ ⋮ ∠ ∥ ⟂ ⌀ ⌊ ⌋ π Δ Σ α β ξ µ ∞ ℕ ℤ ℚ ℝ
//  - Automatic LaTeX delimiter stripping ($...$, $$...$$, \(...\), \[...\]) while preserving Excel ($A$1).
//  - Zero dynamic heap churn in hot pixel loops; pure Flash .rodata bitmaps.

#include <cstdint>
#include <cstring>

namespace deskflow::math {

// 3x5 / 4x5 compact uppercase+lowercase+digit+operator bitmap font for superscripts, subscripts, and stacked fractions.
// Each glyph is 5 rows of 4-bit bitmasks (MSB = bit 3, width 3 or 4).
struct MiniGlyph {
  char ch;
  uint8_t w;
  uint8_t rows[5];
};

static constexpr MiniGlyph kMiniFont[] = {
  {'0', 3, {0xE, 0xA, 0xA, 0xA, 0xE}},
  {'1', 3, {0x4, 0xC, 0x4, 0x4, 0xE}},
  {'2', 3, {0xE, 0x2, 0xE, 0x8, 0xE}},
  {'3', 3, {0xE, 0x2, 0x6, 0x2, 0xE}},
  {'4', 3, {0xA, 0xA, 0xE, 0x2, 0x2}},
  {'5', 3, {0xE, 0x8, 0xE, 0x2, 0xE}},
  {'6', 3, {0xE, 0x8, 0xE, 0xA, 0xE}},
  {'7', 3, {0xE, 0x2, 0x4, 0x4, 0x4}},
  {'8', 3, {0xE, 0xA, 0xE, 0xA, 0xE}},
  {'9', 3, {0xE, 0xA, 0xE, 0x2, 0xE}},
  {'+', 3, {0x0, 0x4, 0xE, 0x4, 0x0}},
  {'-', 3, {0x0, 0x0, 0xE, 0x0, 0x0}},
  {'=', 3, {0x0, 0xE, 0x0, 0xE, 0x0}},
  {'*', 3, {0x0, 0xA, 0x4, 0xA, 0x0}},
  {'/', 3, {0x2, 0x2, 0x4, 0x8, 0x8}},
  {'(', 2, {0x4, 0x8, 0x8, 0x8, 0x4}},
  {')', 2, {0x8, 0x4, 0x4, 0x4, 0x8}},
  {'.', 2, {0x0, 0x0, 0x0, 0x0, 0x8}},
  {',', 2, {0x0, 0x0, 0x0, 0x4, 0x8}},
  {':', 2, {0x0, 0x8, 0x0, 0x8, 0x0}},
  {' ', 2, {0x0, 0x0, 0x0, 0x0, 0x0}},
  {'a', 3, {0x0, 0x6, 0xA, 0xA, 0x6}},
  {'b', 3, {0x8, 0xC, 0xA, 0xA, 0xC}},
  {'c', 3, {0x0, 0x6, 0x8, 0x8, 0x6}},
  {'d', 3, {0x2, 0x6, 0xA, 0xA, 0x6}},
  {'e', 3, {0x0, 0x6, 0xE, 0x8, 0x6}},
  {'f', 3, {0x2, 0x4, 0xE, 0x4, 0x4}},
  {'g', 3, {0x6, 0xA, 0x6, 0x2, 0xC}},
  {'h', 3, {0x8, 0xC, 0xA, 0xA, 0xA}},
  {'i', 2, {0x8, 0x0, 0x8, 0x8, 0x8}},
  {'j', 3, {0x2, 0x0, 0x2, 0xA, 0x4}},
  {'k', 3, {0x8, 0xA, 0xC, 0xA, 0xA}},
  {'l', 2, {0x8, 0x8, 0x8, 0x8, 0x4}},
  {'m', 4, {0x0, 0xF, 0xB, 0x9, 0x9}},
  {'n', 3, {0x0, 0xC, 0xA, 0xA, 0xA}},
  {'o', 3, {0x0, 0x6, 0xA, 0xA, 0x6}},
  {'p', 3, {0xC, 0xA, 0xC, 0x8, 0x8}},
  {'q', 3, {0x6, 0xA, 0x6, 0x2, 0x2}},
  {'r', 3, {0x0, 0x6, 0x8, 0x8, 0x8}},
  {'s', 3, {0x0, 0x6, 0xC, 0x2, 0xC}},
  {'t', 3, {0x4, 0xE, 0x4, 0x4, 0x2}},
  {'u', 3, {0x0, 0xA, 0xA, 0xA, 0x6}},
  {'v', 3, {0x0, 0xA, 0xA, 0xA, 0x4}},
  {'w', 4, {0x0, 0x9, 0x9, 0xB, 0xF}},
  {'x', 3, {0x0, 0xA, 0x4, 0xA, 0xA}},
  {'y', 3, {0xA, 0xA, 0x6, 0x2, 0xC}},
  {'z', 3, {0x0, 0xE, 0x2, 0x4, 0xE}},
  {'A', 3, {0x4, 0xA, 0xE, 0xA, 0xA}},
  {'B', 3, {0xC, 0xA, 0xC, 0xA, 0xC}},
  {'C', 3, {0x6, 0x8, 0x8, 0x8, 0x6}},
  {'D', 3, {0xC, 0xA, 0xA, 0xA, 0xC}},
  {'E', 3, {0xE, 0x8, 0xC, 0x8, 0xE}},
  {'F', 3, {0xE, 0x8, 0xC, 0x8, 0x8}},
  {'G', 3, {0x6, 0x8, 0xA, 0xA, 0x6}},
  {'H', 3, {0xA, 0xA, 0xE, 0xA, 0xA}},
  {'I', 3, {0xE, 0x4, 0x4, 0x4, 0xE}},
  {'J', 3, {0x2, 0x2, 0x2, 0xA, 0x4}},
  {'K', 3, {0xA, 0xA, 0xC, 0xA, 0xA}},
  {'L', 3, {0x8, 0x8, 0x8, 0x8, 0xE}},
  {'M', 4, {0x9, 0xF, 0xF, 0x9, 0x9}},
  {'N', 3, {0xC, 0xA, 0xA, 0xA, 0xA}},
  {'O', 3, {0x6, 0xA, 0xA, 0xA, 0x6}},
  {'P', 3, {0xC, 0xA, 0xC, 0x8, 0x8}},
  {'Q', 3, {0x6, 0xA, 0xA, 0xE, 0x2}},
  {'R', 3, {0xC, 0xA, 0xC, 0xA, 0xA}},
  {'S', 3, {0x6, 0x8, 0x4, 0x2, 0xC}},
  {'T', 3, {0xE, 0x4, 0x4, 0x4, 0x4}},
  {'U', 3, {0xA, 0xA, 0xA, 0xA, 0x6}},
  {'V', 3, {0xA, 0xA, 0xA, 0xA, 0x4}},
  {'W', 4, {0x9, 0x9, 0xF, 0xF, 0x9}},
  {'X', 3, {0xA, 0xA, 0x4, 0xA, 0xA}},
  {'Y', 3, {0xA, 0xA, 0x4, 0x4, 0x4}},
  {'Z', 3, {0xE, 0x2, 0x4, 0x8, 0xE}},
  {'\'', 2, {0x8, 0x8, 0x0, 0x0, 0x0}},
  {'!', 2, {0x8, 0x8, 0x8, 0x0, 0x8}},
  {'?', 3, {0xE, 0x2, 0x6, 0x0, 0x4}},
};

// Crisp 8x10 custom 1-bit math symbol glyphs (MSB = bit 7, 10 rows).
struct MathSymGlyph {
  uint16_t cp;
  uint8_t w;
  uint8_t adv;
  uint8_t rows[10];
};

static constexpr MathSymGlyph kMathSymGlyphs[] = {
  // ≤ U+2264
  {0x2264, 7, 8, {0x00, 0x06, 0x18, 0x60, 0x18, 0x06, 0x00, 0x7E, 0x00, 0x00}},
  // ≥ U+2265
  {0x2265, 7, 8, {0x00, 0x60, 0x18, 0x06, 0x18, 0x60, 0x00, 0x7E, 0x00, 0x00}},
  // ≠ U+2260
  {0x2260, 7, 8, {0x00, 0x04, 0x08, 0x7E, 0x10, 0x7E, 0x20, 0x40, 0x00, 0x00}},
  // ≈ U+2248
  {0x2248, 7, 8, {0x00, 0x00, 0x32, 0x4C, 0x00, 0x32, 0x4C, 0x00, 0x00, 0x00}},
  // ∼ U+223C
  {0x223C, 7, 8, {0x00, 0x00, 0x00, 0x32, 0x4C, 0x00, 0x00, 0x00, 0x00, 0x00}},
  // ± U+00B1
  {0x00B1, 7, 8, {0x00, 0x10, 0x10, 0x7C, 0x10, 0x10, 0x00, 0x7C, 0x00, 0x00}},
  // ∓ U+2213
  {0x2213, 7, 8, {0x00, 0x7C, 0x00, 0x10, 0x10, 0x7C, 0x10, 0x10, 0x00, 0x00}},
  // × U+00D7
  {0x00D7, 7, 8, {0x00, 0x00, 0x44, 0x28, 0x10, 0x28, 0x44, 0x00, 0x00, 0x00}},
  // · U+00B7 (centered multiplication dot)
  {0x00B7, 4, 5, {0x00, 0x00, 0x00, 0x60, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00}},
  // ÷ U+00F7
  {0x00F7, 7, 8, {0x00, 0x10, 0x00, 0x00, 0x7C, 0x00, 0x00, 0x10, 0x00, 0x00}},
  // − U+2212
  {0x2212, 6, 7, {0x00, 0x00, 0x00, 0x00, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00}},
  // → U+2192
  {0x2192, 8, 9, {0x00, 0x00, 0x08, 0x04, 0xFE, 0x04, 0x08, 0x00, 0x00, 0x00}},
  // ← U+2190
  {0x2190, 8, 9, {0x00, 0x00, 0x10, 0x20, 0x7F, 0x20, 0x10, 0x00, 0x00, 0x00}},
  // ⇒ U+21D2
  {0x21D2, 8, 9, {0x00, 0x08, 0x04, 0xFA, 0x01, 0xFA, 0x04, 0x08, 0x00, 0x00}},
  // ⇔ U+21D4
  {0x21D4, 8, 9, {0x00, 0x10, 0x24, 0x7E, 0x81, 0x7E, 0x24, 0x10, 0x00, 0x00}},
  // ∈ U+2208
  {0x2208, 7, 8, {0x00, 0x1C, 0x20, 0x40, 0x7C, 0x40, 0x20, 0x1C, 0x00, 0x00}},
  // ∪ U+222A
  {0x222A, 7, 8, {0x00, 0x44, 0x44, 0x44, 0x44, 0x44, 0x28, 0x10, 0x00, 0x00}},
  // ⋮ U+22EE (chia hết)
  {0x22EE, 4, 5, {0x00, 0x60, 0x60, 0x00, 0x60, 0x60, 0x00, 0x60, 0x60, 0x00}},
  // ∠ U+2220
  {0x2220, 7, 8, {0x00, 0x04, 0x08, 0x10, 0x20, 0x40, 0x7E, 0x00, 0x00, 0x00}},
  // ∥ U+2225
  {0x2225, 5, 6, {0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x48, 0x00, 0x00}},
  // ⟂ U+27C2 (and ⊥ U+22A5)
  {0x27C2, 7, 8, {0x00, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x7C, 0x00, 0x00}},
  {0x22A5, 7, 8, {0x00, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x7C, 0x00, 0x00}},
  // ⌀ U+2300
  {0x2300, 7, 8, {0x04, 0x38, 0x4C, 0x54, 0x64, 0x38, 0x40, 0x00, 0x00, 0x00}},
  // ⌊ U+230A / ⌋ U+230B
  {0x230A, 4, 5, {0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x70, 0x00, 0x00}},
  {0x230B, 4, 5, {0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0xE0, 0x00, 0x00}},
  // π U+03C0
  {0x03C0, 7, 8, {0x00, 0x00, 0x7E, 0x24, 0x24, 0x24, 0x24, 0x42, 0x00, 0x00}},
  // Δ U+0394
  {0x0394, 7, 8, {0x00, 0x10, 0x28, 0x28, 0x44, 0x44, 0x82, 0xFE, 0x00, 0x00}},
  // Σ U+03A3
  {0x03A3, 7, 8, {0x7E, 0x40, 0x20, 0x10, 0x10, 0x20, 0x40, 0x7E, 0x00, 0x00}},
  // α U+03B1
  {0x03B1, 7, 8, {0x00, 0x00, 0x32, 0x4A, 0x44, 0x4A, 0x32, 0x00, 0x00, 0x00}},
  // β U+03B2
  {0x03B2, 6, 7, {0x38, 0x44, 0x44, 0x78, 0x44, 0x44, 0x78, 0x40, 0x40, 0x00}},
  // ξ U+03BE
  {0x03BE, 6, 7, {0x3C, 0x40, 0x38, 0x40, 0x40, 0x38, 0x04, 0x38, 0x00, 0x00}},
  // µ U+00B5
  {0x00B5, 6, 7, {0x00, 0x00, 0x44, 0x44, 0x44, 0x78, 0x40, 0x40, 0x00, 0x00}},
  // ∞ U+221E
  {0x221E, 8, 9, {0x00, 0x00, 0x66, 0x99, 0x99, 0x66, 0x00, 0x00, 0x00, 0x00}},
  // ℕ U+2115
  {0x2115, 7, 8, {0xC2, 0xE2, 0xD2, 0xCA, 0xC6, 0xC2, 0xC2, 0x00, 0x00, 0x00}},
  // ℤ U+2124
  {0x2124, 7, 8, {0xFE, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xFE, 0x00, 0x00, 0x00}},
  // ℚ U+211A
  {0x211A, 7, 8, {0x3C, 0x66, 0x66, 0x66, 0x6E, 0x3C, 0x06, 0x00, 0x00, 0x00}},
  // ℝ U+211D
  {0x211D, 7, 8, {0xFC, 0x66, 0x66, 0x7C, 0x6C, 0x66, 0x66, 0x00, 0x00, 0x00}},
  // √ U+221A (standalone fallback)
  {0x221A, 7, 8, {0x06, 0x04, 0x04, 0x08, 0x48, 0x30, 0x10, 0x00, 0x00, 0x00}},
};

inline const MiniGlyph* findMiniGlyph(char c) {
  for (size_t i = 0; i < sizeof(kMiniFont) / sizeof(kMiniFont[0]); ++i) {
    if (kMiniFont[i].ch == c) return &kMiniFont[i];
  }
  return nullptr;
}

inline const MathSymGlyph* findMathSymGlyph(uint16_t cp) {
  for (size_t i = 0; i < sizeof(kMathSymGlyphs) / sizeof(kMathSymGlyphs[0]); ++i) {
    if (kMathSymGlyphs[i].cp == cp) return &kMathSymGlyphs[i];
  }
  return nullptr;
}

inline uint16_t decodeUtf8(const char*& p) {
  const uint8_t c = static_cast<uint8_t>(*p);
  if (!c) return 0;
  if (c < 0x80) { ++p; return c; }
  if ((c & 0xE0) == 0xC0 && p[1]) {
    uint16_t cp = ((c & 0x1F) << 6) | (static_cast<uint8_t>(p[1]) & 0x3F);
    p += 2;
    return cp;
  }
  if ((c & 0xF0) == 0xE0 && p[1] && p[2]) {
    uint16_t cp = ((c & 0x0F) << 12) |
                  ((static_cast<uint8_t>(p[1]) & 0x3F) << 6) |
                  (static_cast<uint8_t>(p[2]) & 0x3F);
    p += 3;
    return cp;
  }
  ++p;
  return '?';
}

inline int measureMiniStr(const char* s, int len) {
  int w = 0;
  for (int i = 0; i < len && s[i]; ++i) {
    const MiniGlyph* g = findMiniGlyph(s[i]);
    w += g ? (g->w + 1) : 4;
  }
  return w;
}

template <typename DrawPixelFn>
inline int drawMiniStr(DrawPixelFn&& drawPx, int x, int y, const char* s, int len, uint16_t fg) {
  int cx = x;
  for (int i = 0; i < len && s[i]; ++i) {
    const MiniGlyph* g = findMiniGlyph(s[i]);
    if (!g) { cx += 4; continue; }
    for (int r = 0; r < 5; ++r) {
      uint8_t row = g->rows[r];
      for (int c = 0; c < g->w; ++c) {
        if (row & (1u << (3 - c))) {
          drawPx(cx + c, y + r, fg);
        }
      }
    }
    cx += g->w + 1;
  }
  return cx - x;
}

template <typename DrawPixelFn>
inline void drawMathSymBitmap(DrawPixelFn&& drawPx, int x, int y, const MathSymGlyph& g, uint16_t fg) {
  for (int r = 0; r < 10; ++r) {
    uint8_t row = g.rows[r];
    for (int c = 0; c < g.w; ++c) {
      if (row & (0x80u >> c)) {
        drawPx(x + c, y + r, fg);
      }
    }
  }
}

inline bool isAsciiWordOrDigit(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

inline bool isExcelExpr(const char* s) {
  if (!s || !s[0]) return false;
  if (s[0] == '=') return true;
  for (const char* p = s; *p; ++p) {
    if (*p == '$' && p[1] >= 'A' && p[1] <= 'Z') {
      const char* q = p + 1;
      while (*q >= 'A' && *q <= 'Z') ++q;
      if (*q == '$') ++q;
      if (*q >= '0' && *q <= '9') return true;
    }
  }
  return false;
}

// Preprocess LaTeX commands (\Delta, \pi, \le, \ge, \neq, \pm, \cdot, \times, \Rightarrow, \in, ...)
// into compact UTF-8 symbols while keeping \frac{...}{...}, \sqrt{...}, ^{...}, _{...} intact for vector rendering.
inline int preprocessLatex(const char* src, char* out, int outCap) {
  if (!src || !out || outCap <= 1) return 0;
  const bool excel = isExcelExpr(src);
  struct CmdMap { const char* cmd; const char* rep; };
  static constexpr CmdMap kCmds[] = {
    {"\\Leftrightarrow", "\xE2\x87\x94"}, // ⇔
    {"\\Rightarrow", "\xE2\x87\x92"},     // ⇒
    {"\\rightarrow", "\xE2\x86\x92"},     // →
    {"\\leftarrow", "\xE2\x86\x90"},      // ←
    {"\\parallel", "\xE2\x88\xA5"},       // ∥
    {"\\approx", "\xE2\x89\x88"},         // ≈
    {"\\Delta", "\xCE\x94"},              // Δ
    {"\\delta", "\xCE\x94"},
    {"\\alpha", "\xCE\xB1"},              // α
    {"\\beta", "\xCE\xB2"},               // β
    {"\\Sigma", "\xCE\xA3"},              // Σ
    {"\\infty", "\xE2\x88\x9E"},          // ∞
    {"\\times", "\xC3\x97"},              // ×
    {"\\cdot", "\xC2\xB7"},               // ·
    {"\\angle", "\xE2\x88\xA0"},          // ∠
    {"\\perp", "\xE2\x9F\x82"},           // ⟂
    {"\\neq", "\xE2\x89\xA0"},            // ≠
    {"\\leq", "\xE2\x89\xA4"},            // ≤
    {"\\geq", "\xE2\x89\xA5"},            // ≥
    {"\\div", "\xC3\xB7"},                // ÷
    {"\\cup", "\xE2\x88\xAA"},            // ∪
    {"\\pi", "\xCF\x80"},                 // π
    {"\\pm", "\xC2\xB1"},                 // ±
    {"\\mp", "\xE2\x88\x93"},             // ∓
    {"\\le", "\xE2\x89\xA4"},             // ≤
    {"\\ge", "\xE2\x89\xA5"},             // ≥
    {"\\to", "\xE2\x86\x92"},             // →
    {"\\in", "\xE2\x88\x88"},             // ∈
    {"\\mu", "\xC2\xB5"},                 // µ
    {"\\circ", "\xC2\xB0"},               // °
    {"\\vdots", "\xE2\x8B\xAE"},          // ⋮
    {"\\mathbb{N}", "\xE2\x84\x95"},      // ℕ
    {"\\mathbb{Z}", "\xE2\x84\xA4"},      // ℤ
    {"\\mathbb{Q}", "\xE2\x84\x9A"},      // ℚ
    {"\\mathbb{R}", "\xE2\x84\x9D"},      // ℝ
    {"\\left", ""},
    {"\\right", ""},
    {"\\,", " "},
    {"\\;", " "},
  };

  int o = 0;
  const char* p = src;
  while (*p && o < outCap - 1) {
    if (!excel && *p == '$') {
      ++p;
      continue;
    }
    if (*p == '\\') {
      if (p[1] == '(' || p[1] == ')' || p[1] == '[' || p[1] == ']') {
        p += 2;
        continue;
      }
      // \text{foo} or \mathrm{foo} -> foo
      if (strncmp(p, "\\text{", 6) == 0 || strncmp(p, "\\mathrm{", 8) == 0) {
        const char* s0 = (p[1] == 't') ? (p + 6) : (p + 8);
        const char* s1 = strchr(s0, '}');
        if (s1) {
          while (s0 < s1 && o < outCap - 1) out[o++] = *s0++;
          p = s1 + 1;
          continue;
        }
      }
      bool matched = false;
      for (size_t i = 0; i < sizeof(kCmds) / sizeof(kCmds[0]); ++i) {
        const size_t clen = strlen(kCmds[i].cmd);
        if (strncmp(p, kCmds[i].cmd, clen) == 0) {
          // Ensure command boundary when command ends in letter
          const char lastC = kCmds[i].cmd[clen - 1];
          const char nextC = p[clen];
          if (((lastC >= 'a' && lastC <= 'z') || (lastC >= 'A' && lastC <= 'Z')) &&
              ((nextC >= 'a' && nextC <= 'z') || (nextC >= 'A' && nextC <= 'Z'))) {
            continue;
          }
          const char* r = kCmds[i].rep;
          while (*r && o < outCap - 1) out[o++] = *r++;
          p += clen;
          if (*p == ' ' && r != kCmds[i].rep) {
            // Keep single space if user wrote "\Delta = b^2"
          }
          matched = true;
          break;
        }
      }
      if (matched) continue;
    }
    // Convert ASCII operators when clearly math: <=, >=, !=, <=>, =>, ->, +-
    if (!excel) {
      if (strncmp(p, "<=>", 3) == 0) {
        const char* r = "\xE2\x87\x94"; while (*r && o < outCap - 1) out[o++] = *r++; p += 3; continue;
      }
      if (strncmp(p, "=>", 2) == 0) {
        const char* r = "\xE2\x87\x92"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
      if (strncmp(p, "->", 2) == 0) {
        const char* r = "\xE2\x86\x92"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
      if (strncmp(p, "<=", 2) == 0) {
        const char* r = "\xE2\x89\xA4"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
      if (strncmp(p, ">=", 2) == 0) {
        const char* r = "\xE2\x89\xA5"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
      if (strncmp(p, "!=", 2) == 0) {
        const char* r = "\xE2\x89\xA0"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
      if (strncmp(p, "+-", 2) == 0) {
        const char* r = "\xC2\xB1"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
      if (strncmp(p, "~=", 2) == 0) {
        const char* r = "\xE2\x89\x88"; while (*r && o < outCap - 1) out[o++] = *r++; p += 2; continue;
      }
    }
    out[o++] = *p++;
  }
  out[o] = '\0';
  return o;
}

// Parse balanced { ... } or ( ... ) starting at p. Returns pointer past closing delimiter, or nullptr.
inline const char* parseGroup(const char* p, char openCh, char closeCh, const char*& innerStart, int& innerLen) {
  if (*p != openCh) return nullptr;
  int depth = 1;
  const char* q = p + 1;
  innerStart = q;
  while (*q && depth > 0) {
    if (*q == openCh) ++depth;
    else if (*q == closeCh) --depth;
    if (depth == 0) {
      innerLen = static_cast<int>(q - innerStart);
      return q + 1;
    }
    ++q;
  }
  return nullptr;
}

// Parse superscript/subscript payload right after '^' or '_'.
// Supports ^{...}, ^(...), or a single ASCII token (1 char for ^, short alphanumeric run for _ like S_xq).
inline const char* parseScriptArg(const char* p, bool isSub, const char*& argStart, int& argLen) {
  if (*p == '{') {
    const char* after = parseGroup(p, '{', '}', argStart, argLen);
    if (after) return after;
  }
  if (*p == '(') {
    const char* after = parseGroup(p, '(', ')', argStart, argLen);
    if (after) return after;
  }
  argStart = p;
  if (!*p) { argLen = 0; return p; }
  if (isSub) {
    // Allow short ASCII/digit subscript run like _1, _xq, _tp, _max (up to 4 chars, ASCII only so Vietnamese _mới uses vnFont!)
    const char* q = p;
    while (*q && isAsciiWordOrDigit(*q) && (q - p) < 4) ++q;
    if (q > p) {
      argLen = static_cast<int>(q - p);
      return q;
    }
  }
  // Single ASCII char
  if (static_cast<uint8_t>(*p) < 0x80) {
    argLen = 1;
    return p + 1;
  }
  argLen = 0;
  return p;
}

inline bool isPureMiniAscii(const char* s, int len) {
  for (int i = 0; i < len; ++i) {
    if (static_cast<uint8_t>(s[i]) >= 0x80) return false;
    if (!findMiniGlyph(s[i])) return false;
  }
  return len > 0;
}

// Mini math span renderer (used inside stacked \frac{num}{den} so ±, Δ, π, √x, ^2 work inside fractions!)
template <typename DrawPxFn, typename DrawHLineFn, typename DrawLineFn>
inline int renderMiniMathSpan(const char* text, int len, int x, int y, bool doDraw, uint16_t fg,
                              DrawPxFn&& drawPx, DrawHLineFn&& drawHLine, DrawLineFn&& drawLine) {
  const char* p = text;
  const char* end = text + len;
  int cx = x;
  while (p < end && *p) {
    // Handle \sqrt{...} or √... inside fraction numerator/denominator
    const char* radInner = nullptr; int radLen = 0; const char* radAfter = nullptr;
    if ((end - p) >= 5 && strncmp(p, "\\sqrt", 5) == 0) {
      const char* q = p + 5;
      if (q < end && *q == '{') radAfter = parseGroup(q, '{', '}', radInner, radLen);
      else if (q < end && *q == '(') radAfter = parseGroup(q, '(', ')', radInner, radLen);
    } else if ((end - p) >= 3 && static_cast<uint8_t>(p[0]) == 0xE2 && static_cast<uint8_t>(p[1]) == 0x88 &&
               static_cast<uint8_t>(p[2]) == 0x9A) {
      const char* q = p + 3;
      if (q < end && *q == '(') radAfter = parseGroup(q, '(', ')', radInner, radLen);
      else if (q < end && *q == '{') radAfter = parseGroup(q, '{', '}', radInner, radLen);
      else if (q < end) {
        radInner = q;
        const char* r = q;
        if (static_cast<uint8_t>(*r) >= 0x80) decodeUtf8(r);
        else { while (r < end && isAsciiWordOrDigit(*r)) ++r; if (r == q && r < end) ++r; }
        radLen = static_cast<int>(r - radInner);
        radAfter = r;
      }
    }
    if (radAfter && radInner && radLen > 0) {
      const int innerW = renderMiniMathSpan(radInner, radLen, cx + 6, y, false, fg, drawPx, drawHLine, drawLine);
      if (doDraw) {
        drawLine(cx, y + 3, cx + 1, y + 5, fg);
        drawLine(cx + 1, y + 5, cx + 4, y - 1, fg);
        drawHLine(cx + 4, y - 1, innerW + 2, fg);
        renderMiniMathSpan(radInner, radLen, cx + 6, y, true, fg, drawPx, drawHLine, drawLine);
      }
      cx += 6 + innerW + 1;
      p = radAfter;
      continue;
    }

    const uint16_t cp = decodeUtf8(p);
    if (p > end) p = end;
    if (cp == 0) break;
    if (cp == '{' || cp == '}') continue;

    if (cp < 0x80) {
      const MiniGlyph* g = findMiniGlyph(static_cast<char>(cp));
      if (g) {
        if (doDraw) {
          for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < g->w; ++c) {
              if (g->rows[r] & (1u << (3 - c))) drawPx(cx + c, y + r, fg);
            }
          }
        }
        cx += g->w + 1;
      } else {
        cx += 3;
      }
    } else if (cp == 0x00B1) { // ± compact 3x5
      if (doDraw) {
        drawHLine(cx, y + 1, 3, fg); drawPx(cx + 1, y, fg); drawPx(cx + 1, y + 2, fg);
        drawHLine(cx, y + 4, 3, fg);
      }
      cx += 4;
    } else if (cp == 0x0394) { // Δ compact 5x5
      if (doDraw) {
        drawPx(cx + 2, y, fg); drawPx(cx + 1, y + 1, fg); drawPx(cx + 3, y + 1, fg);
        drawPx(cx + 1, y + 2, fg); drawPx(cx + 3, y + 2, fg);
        drawPx(cx, y + 3, fg); drawPx(cx + 4, y + 3, fg);
        drawHLine(cx, y + 4, 5, fg);
      }
      cx += 6;
    } else if (cp == 0x03C0) { // π compact 5x5
      if (doDraw) {
        drawHLine(cx, y + 1, 5, fg);
        drawLine(cx + 1, y + 1, cx + 1, y + 4, fg);
        drawLine(cx + 3, y + 1, cx + 3, y + 4, fg);
      }
      cx += 6;
    } else if (cp == 0x00B7) { // ·
      if (doDraw) drawPx(cx + 1, y + 2, fg);
      cx += 3;
    } else if (cp == 0x00D7) { // ×
      if (doDraw) {
        drawPx(cx, y + 1, fg); drawPx(cx + 2, y + 1, fg);
        drawPx(cx + 1, y + 2, fg);
        drawPx(cx, y + 3, fg); drawPx(cx + 2, y + 3, fg);
      }
      cx += 4;
    } else {
      const MathSymGlyph* sym = findMathSymGlyph(cp);
      if (sym) {
        if (doDraw) drawMathSymBitmap(drawPx, cx, y - 2, *sym, fg);
        cx += sym->adv;
      } else {
        cx += 4;
      }
    }
  }
  return cx - x;
}

// Generic TFT Math Line Measurer & Drawer.
// Supports both compact mode (largeMode=false, base vnFont12 + 3x5 scripts)
// and large mode (largeMode=true, base vnFont17 + anti-aliased vnFont12 scripts).
template <typename MeasureBaseFn, typename DrawBaseFn, typename DrawPxFn, typename DrawHLineFn, typename DrawLineFn>
inline int renderMathSpan(const char* text, int len, int x, int y, bool doDraw,
                          uint16_t fg, uint16_t bg,
                          MeasureBaseFn&& measureBase, DrawBaseFn&& drawBase,
                          DrawPxFn&& drawPx, DrawHLineFn&& drawHLine, DrawLineFn&& drawLine,
                          bool largeMode = false,
                          int (*measureScript)(uint16_t) = nullptr,
                          int (*drawScript)(int, int, uint16_t, uint16_t, uint16_t) = nullptr) {
  const char* p = text;
  const char* end = text + len;
  int cx = x;
  const bool useFontScript = (largeMode && measureScript != nullptr && drawScript != nullptr);

  auto measureSubSupStr = [&](const char* s, int slen) -> int {
    if (!useFontScript) return measureMiniStr(s, slen);
    const char* q = s;
    const char* qe = s + slen;
    int w = 0;
    while (q < qe && *q) {
      uint16_t cp = decodeUtf8(q);
      if (q > qe) q = qe;
      if (cp) w += measureScript(cp);
    }
    return w;
  };

  auto drawSubSupStr = [&](int sx, int sy, const char* s, int slen) {
    if (!useFontScript) {
      drawMiniStr(drawPx, sx, sy, s, slen, fg);
      return;
    }
    const char* q = s;
    const char* qe = s + slen;
    int scx = sx;
    while (q < qe && *q) {
      uint16_t cp = decodeUtf8(q);
      if (q > qe) q = qe;
      if (cp) scx += drawScript(scx, sy, cp, fg, bg);
    }
  };

  while (p < end && *p) {
    // 1. Stacked \frac{num}{den}
    if ((end - p) >= 6 && strncmp(p, "\\frac{", 6) == 0) {
      const char* nStart = nullptr; int nLen = 0;
      const char* afterN = parseGroup(p + 5, '{', '}', nStart, nLen);
      if (afterN && afterN < end && *afterN == '{') {
        const char* dStart = nullptr; int dLen = 0;
        const char* afterD = parseGroup(afterN, '{', '}', dStart, dLen);
        if (afterD && afterD <= end) {
          const int nw = renderMiniMathSpan(nStart, nLen, 0, 0, false, fg, drawPx, drawHLine, drawLine);
          const int dw = renderMiniMathSpan(dStart, dLen, 0, 0, false, fg, drawPx, drawHLine, drawLine);
          const int fw = ((nw > dw) ? nw : dw) + 6;
          const int barY = largeMode ? (y + 6) : (y + 4);
          if (doDraw) {
            renderMiniMathSpan(nStart, nLen, cx + (fw - nw) / 2, barY - 7, true, fg, drawPx, drawHLine, drawLine);
            drawHLine(cx + 1, barY, fw - 2, fg);
            if (largeMode) drawHLine(cx + 1, barY + 1, fw - 2, fg);
            renderMiniMathSpan(dStart, dLen, cx + (fw - dw) / 2, barY + (largeMode ? 3 : 2), true, fg, drawPx, drawHLine, drawLine);
          }
          cx += fw + 2;
          p = afterD;
          continue;
        }
      }
    }

    // 2. Radical: √ (0xE2 0x88 0x9A), ∛ (0xE2 0x88 0x9B), or \sqrt{...}
    bool isCubeRoot = false;
    const char* radAfter = nullptr;
    const char* radInner = nullptr;
    int radLen = 0;
    if ((end - p) >= 3 && static_cast<uint8_t>(p[0]) == 0xE2 && static_cast<uint8_t>(p[1]) == 0x88 &&
        (static_cast<uint8_t>(p[2]) == 0x9A || static_cast<uint8_t>(p[2]) == 0x9B)) {
      isCubeRoot = (static_cast<uint8_t>(p[2]) == 0x9B);
      const char* q = p + 3;
      if (q < end && *q == '(') {
        radAfter = parseGroup(q, '(', ')', radInner, radLen);
      } else if (q < end && *q == '{') {
        radAfter = parseGroup(q, '{', '}', radInner, radLen);
      } else if (q < end) {
        radInner = q;
        const char* r = q;
        if (static_cast<uint8_t>(*r) >= 0x80) {
          decodeUtf8(r);
        } else {
          while (r < end && isAsciiWordOrDigit(*r)) ++r;
          if (r == q && r < end) ++r;
        }
        radLen = static_cast<int>(r - radInner);
        radAfter = r;
      }
    } else if ((end - p) >= 5 && strncmp(p, "\\sqrt", 5) == 0) {
      const char* q = p + 5;
      if (q < end && strncmp(q, "[3]", 3) == 0) { isCubeRoot = true; q += 3; }
      if (q < end && *q == '{') {
        radAfter = parseGroup(q, '{', '}', radInner, radLen);
      } else if (q < end && *q == '(') {
        radAfter = parseGroup(q, '(', ')', radInner, radLen);
      }
    }
    if (radAfter && radInner && radLen > 0) {
      const int hookW = largeMode ? (isCubeRoot ? 12 : 9) : (isCubeRoot ? 9 : 7);
      const int innerW = renderMathSpan(radInner, radLen, cx + hookW, y, false,
                                        fg, bg, measureBase, drawBase, drawPx, drawHLine, drawLine,
                                        largeMode, measureScript, drawScript);
      if (doDraw) {
        int hx = cx;
        if (isCubeRoot) {
          drawMiniStr(drawPx, hx, y - 4, "3", 1, fg);
          hx += 3;
        }
        if (largeMode) {
          drawLine(hx, y + 6, hx + 2, y + 12, fg);
          drawLine(hx + 1, y + 6, hx + 3, y + 12, fg);
          drawLine(hx + 2, y + 12, hx + 6, y - 2, fg);
          drawLine(hx + 3, y + 12, hx + 7, y - 2, fg);
          drawHLine(hx + 6, y - 2, innerW + 3, fg);
        } else {
          drawLine(hx, y + 4, hx + 2, y + 8, fg);
          drawLine(hx + 2, y + 8, hx + 5, y - 2, fg);
          drawHLine(hx + 5, y - 2, innerW + 2, fg);
        }
        renderMathSpan(radInner, radLen, cx + hookW, y, true,
                       fg, bg, measureBase, drawBase, drawPx, drawHLine, drawLine,
                       largeMode, measureScript, drawScript);
      }
      cx += hookW + innerW + 2;
      p = radAfter;
      continue;
    }

    // 3. Subscript / Superscript (including combined _sub^sup or ^sup_sub!)
    if (*p == '^' || *p == '_') {
      const char* subS = nullptr; int subL = 0;
      const char* supS = nullptr; int supL = 0;
      const char* q = p;
      for (int pass = 0; pass < 2 && q < end; ++pass) {
        if (*q == '_' && !subS) {
          const char* s0 = nullptr; int sl = 0;
          const char* nextQ = parseScriptArg(q + 1, true, s0, sl);
          if (sl > 0 && (useFontScript || isPureMiniAscii(s0, sl))) {
            subS = s0; subL = sl; q = nextQ;
          } else {
            break;
          }
        } else if (*q == '^' && !supS) {
          const char* s0 = nullptr; int sl = 0;
          const char* nextQ = parseScriptArg(q + 1, false, s0, sl);
          if (sl > 0 && (useFontScript || isPureMiniAscii(s0, sl))) {
            supS = s0; supL = sl; q = nextQ;
          } else {
            break;
          }
        } else {
          break;
        }
      }
      if (subS || supS) {
        const int sw1 = subS ? measureSubSupStr(subS, subL) : 0;
        const int sw2 = supS ? measureSubSupStr(supS, supL) : 0;
        const int maxW = (sw1 > sw2) ? sw1 : sw2;
        if (doDraw) {
          if (supS) drawSubSupStr(cx, y - 3, supS, supL);
          if (subS) drawSubSupStr(cx, useFontScript ? (y + 7) : (largeMode ? (y + 9) : (y + 6)), subS, subL);
        }
        cx += maxW + (useFontScript ? 1 : 0);
        p = q;
        continue;
      }
    }

    // 4. Normal UTF-8 character or custom Math Symbol glyph
    const char* prevP = p;
    const uint16_t cp = decodeUtf8(p);
    if (p > end) p = end;
    if (cp == 0) break;

    const MathSymGlyph* sym = findMathSymGlyph(cp);
    if (sym) {
      if (doDraw) {
        const int sy = largeMode ? (y + 2) : y;
        drawMathSymBitmap(drawPx, cx, sy, *sym, fg);
        if (largeMode) {
          // Subtle bold stroke (+1px horizontal) so 1-bit symbols visually match vnFont17 weight
          drawMathSymBitmap(drawPx, cx + 1, sy, *sym, fg);
        }
      }
      cx += sym->adv + (largeMode ? 2 : 0);
    } else if (cp == ' ') {
      cx += largeMode ? 5 : 4;
    } else {
      (void)prevP;
      if (doDraw) cx += drawBase(cx, y, cp, fg, bg);
      else cx += measureBase(cp);
    }
  }
  return cx - x;
}

// Word-wrapped multi-line math renderer!
// When doDraw=false, only counts lines (returns endY = y + lines * lineH) for auto-sizing.
template <typename MeasureBaseFn, typename DrawBaseFn, typename DrawPxFn, typename DrawHLineFn, typename DrawLineFn>
inline int drawMathWrapped(int x, int y, const char* rawText, int maxW, int maxLines, int lineH,
                           uint16_t fg, uint16_t bg,
                           MeasureBaseFn&& measureBase, DrawBaseFn&& drawBase,
                           DrawPxFn&& drawPx, DrawHLineFn&& drawHLine, DrawLineFn&& drawLine,
                           bool largeMode = false,
                           int (*measureScript)(uint16_t) = nullptr,
                           int (*drawScript)(int, int, uint16_t, uint16_t, uint16_t) = nullptr,
                           bool doDraw = true,
                           int* outTotalLines = nullptr) {
  if (!rawText || !rawText[0] || maxLines <= 0) {
    if (outTotalLines) *outTotalLines = 0;
    return y;
  }
  char clean[320];
  const int totalLen = preprocessLatex(rawText, clean, sizeof(clean));
  if (totalLen <= 0) {
    if (outTotalLines) *outTotalLines = 0;
    return y;
  }

  int pos = 0;
  int linesDrawn = 0;
  int curY = y;

  while (pos < totalLen && linesDrawn < maxLines) {
    while (pos < totalLen && clean[pos] == ' ') ++pos;
    if (pos >= totalLen) break;

    int lineStart = pos;
    int lineEnd = pos;
    int scan = pos;

    while (scan < totalLen) {
      int atomEnd = scan;
      int braceDepth = 0;
      while (atomEnd < totalLen) {
        char c = clean[atomEnd];
        if (c == '{') ++braceDepth;
        else if (c == '}' && braceDepth > 0) --braceDepth;
        if (c == ' ' && braceDepth == 0) break;
        ++atomEnd;
      }
      int candLen = atomEnd - lineStart;
      int w = renderMathSpan(clean + lineStart, candLen, x, curY, false,
                             fg, bg, measureBase, drawBase, drawPx, drawHLine, drawLine,
                             largeMode, measureScript, drawScript);
      if (w <= maxW) {
        lineEnd = atomEnd;
        scan = atomEnd;
        while (scan < totalLen && clean[scan] == ' ') ++scan;
      } else {
        if (lineEnd == lineStart) {
          int best = lineStart;
          int p2 = lineStart;
          while (p2 < atomEnd) {
            int nextP = p2;
            if (clean[p2] == '\\' && strncmp(clean + p2, "\\frac{", 6) == 0) {
              const char* s1 = nullptr; int l1 = 0;
              const char* a1 = parseGroup(clean + p2 + 5, '{', '}', s1, l1);
              if (a1 && *a1 == '{') {
                const char* s2 = nullptr; int l2 = 0;
                const char* a2 = parseGroup(a1, '{', '}', s2, l2);
                if (a2) nextP = static_cast<int>(a2 - clean);
              }
            }
            if (nextP == p2) {
              const char* tp = clean + p2;
              decodeUtf8(tp);
              nextP = static_cast<int>(tp - clean);
              while (nextP < atomEnd && (clean[nextP] == '^' || clean[nextP] == '_')) {
                const char* s0 = nullptr; int sl = 0;
                const char* afterS = parseScriptArg(clean + nextP + 1, clean[nextP] == '_', s0, sl);
                if (sl > 0) nextP = static_cast<int>(afterS - clean);
                else break;
              }
            }
            int cw = renderMathSpan(clean + lineStart, nextP - lineStart, x, curY, false,
                                    fg, bg, measureBase, drawBase, drawPx, drawHLine, drawLine,
                                    largeMode, measureScript, drawScript);
            if (cw > maxW && best > lineStart) break;
            best = nextP;
            p2 = nextP;
            if (cw > maxW) break;
          }
          lineEnd = (best > lineStart) ? best : (lineStart + 1);
        }
        break;
      }
    }

    if (doDraw) {
      renderMathSpan(clean + lineStart, lineEnd - lineStart, x, curY, true,
                     fg, bg, measureBase, drawBase, drawPx, drawHLine, drawLine,
                     largeMode, measureScript, drawScript);
    }
    curY += lineH;
    ++linesDrawn;
    pos = lineEnd;
  }
  if (outTotalLines) {
    // If leftover text remains beyond maxLines, report > maxLines so caller knows it overflowed
    while (pos < totalLen && clean[pos] == ' ') ++pos;
    *outTotalLines = (pos < totalLen) ? (linesDrawn + 1) : linesDrawn;
  }
  return curY;
}

} // namespace deskflow::math
