// canvas.cpp – Zeichenfunktionen für den Bildspeicher
#include "canvas.h"
#include "font.h"

namespace pf {

void Canvas::fill(uint16_t c) {
  for (int i = 0; i < W * H; ++i) buf[i] = c;
}

void Canvas::rect(int x, int y, int w, int h, uint16_t c) {
  int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
  int x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h;
  for (int yy = y0; yy < y1; ++yy) {
    uint16_t *row = buf + yy * W;
    for (int xx = x0; xx < x1; ++xx) row[xx] = c;
  }
}

void Canvas::frame(int x, int y, int w, int h, uint16_t c, int t) {
  rect(x, y, w, t, c);
  rect(x, y + h - t, w, t, c);
  rect(x, y, t, h, c);
  rect(x + w - t, y, t, h, c);
}

void Canvas::roundRect(int x, int y, int w, int h, int r, uint16_t c) {
  // "Pixel-rund": Ecken treppenförmig abgeschnitten
  for (int i = 0; i < h; ++i) {
    int inset = 0;
    if (i < r) inset = r - i;
    else if (i >= h - r) inset = i - (h - r - 1);
    rect(x + inset, y + i, w - 2 * inset, 1, c);
  }
}

uint16_t shadeColor(uint16_t c, Shade s) {
  if (s == Shade::Normal) return c;
  // Helligkeit 0..255 grob bestimmen und eine Stufe der 4er-Palette tiefer gehen
  int r = ((c >> 11) & 0x1F) * 255 / 31, g = ((c >> 5) & 0x3F) * 255 / 63, b = (c & 0x1F) * 255 / 31;
  int l = (r * 3 + g * 6 + b) / 10;
  if (s == Shade::Invert) {
    if (l > 212) return col::INK;
    if (l > 135) return col::GREY_DK;
    if (l > 58) return col::GREY_LT;
    return col::PAPER;
  }
  if (l > 212) return col::GREY_LT;
  if (l > 135) return col::GREY_DK;
  return col::INK;
}

void Canvas::blit(const Sprite *s, int x, int y, int scale, bool flip, Shade shade) {
  if (!s || !s->px) return;
  for (int sy = 0; sy < s->h; ++sy) {
    for (int sx = 0; sx < s->w; ++sx) {
      uint16_t c = s->px[sy * s->w + (flip ? s->w - 1 - sx : sx)];
      if (c == TRANSPARENT) continue;
      c = shadeColor(c, shade);
      int dx = x + sx * scale, dy = y + sy * scale;
      for (int j = 0; j < scale; ++j)
        for (int i = 0; i < scale; ++i) px(dx + i, dy + j, c);
    }
  }
}

void Canvas::darken(int x, int y, int w, int h) {
  for (int yy = y; yy < y + h; ++yy)
    for (int xx = x; xx < x + w; ++xx)
      if ((unsigned)xx < (unsigned)W && (unsigned)yy < (unsigned)H)
        buf[yy * W + xx] = shadeColor(buf[yy * W + xx], Shade::Dim);
}

// --- Text -------------------------------------------------------------------

// Liefert den Glyph-Index und rückt den Zeiger weiter (UTF-8 für Ä Ö Ü ä ö ü ß)
static int nextGlyph(const char *&p) {
  uint8_t c = (uint8_t)*p++;
  if (c < 0x80) return (c >= 32 && c < 127) ? c - 32 : -1;
  if (c == 0xC3 && *p) {
    uint8_t d = (uint8_t)*p++;
    switch (d) {
      case 0x84: return 95;   // Ä
      case 0x96: return 96;   // Ö
      case 0x9C: return 97;   // Ü
      case 0xA4: return 98;   // ä
      case 0xB6: return 99;   // ö
      case 0xBC: return 100;  // ü
      case 0x9F: return 101;  // ß
    }
    return -1;
  }
  while ((*p & 0xC0) == 0x80) ++p;  // unbekanntes Zeichen überspringen
  return -1;
}

int Canvas::text(int x, int y, const char *s, uint16_t c, int scale) {
  int startX = x;
  const char *p = s;
  while (*p) {
    int g = nextGlyph(p);
    if (g < 0 || g >= FONT_GLYPHS) continue;
    const uint8_t *gl = FONT_DATA[g];
    for (int row = 0; row < FONT_HEIGHT; ++row) {
      uint8_t bits = gl[1 + row];
      for (int col = 0; col < 8; ++col)
        if (bits & (0x80 >> col)) rect(x + col * scale, y + row * scale, scale, scale, c);
    }
    x += gl[0] * scale;
  }
  return x - startX;
}

int Canvas::textWidth(const char *s, int scale) const {
  int w = 0;
  const char *p = s;
  while (*p) {
    int g = nextGlyph(p);
    if (g >= 0 && g < FONT_GLYPHS) w += FONT_DATA[g][0] * scale;
  }
  return w;
}

void Canvas::textCentered(int cx, int y, const char *s, uint16_t c, int scale) {
  text(cx - textWidth(s, scale) / 2, y, s, c, scale);
}

int Canvas::textWrapped(int cx, int y, int maxW, const char *s, uint16_t c, int scale) {
  char line[64];
  int lineH = (FONT_HEIGHT + 2) * scale;
  int ly = y;
  const char *p = s;
  while (*p) {
    // so viele Wörter wie passen
    int len = 0, lastSpace = -1;
    const char *q = p;
    while (*q && *q != '\n' && len < 63) {
      line[len] = *q;
      line[len + 1] = 0;
      if (textWidth(line, scale) > maxW) break;
      if (*q == ' ') lastSpace = len;
      ++len; ++q;
    }
    if (*q && *q != '\n' && lastSpace > 0) { len = lastSpace; q = p + len + 1; }
    else if (*q == '\n') { ++q; }
    line[len] = 0;
    textCentered(cx, ly, line, c, scale);
    ly += lineH;
    p = q;
  }
  return ly - y;
}

}  // namespace pf
