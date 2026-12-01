// canvas.h – einfacher Bildspeicher (320x240 quer, RGB565) mit Zeichenfunktionen.
// Alles wird erst hier gemalt und dann in einem Rutsch ans Display geschickt (kein Flackern).
// Hardwareunabhängig -> läuft auch am PC für die Vorschau-Bilder.
#pragma once
#include <stdint.h>

#ifndef PF_PROGMEM
#define PF_PROGMEM  // RP2350: const-Daten liegen automatisch im Flash
#endif

namespace pf {

struct Sprite {
  uint16_t w, h;
  const uint16_t *px;  // RGB565, 0xF81F = durchsichtig
};

constexpr uint16_t TRANSPARENT = 0xF81F;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// Palette laut docs/STIL.md: 4 Töne wie ein LCD-Taschenhaustier.
// "Schwarz zeichnet, Weiß füllt, Grau verziert."
namespace col {
constexpr uint16_t INK     = rgb(26, 26, 26);     // Tinte: Umrisse, Schrift
constexpr uint16_t GREY_DK = rgb(90, 90, 90);     // Dunkelgrau: Schatten, Nacht, Hinweise
constexpr uint16_t GREY_LT = rgb(180, 180, 180);  // Hellgrau: Auswahl, Muster
constexpr uint16_t PAPER   = rgb(244, 244, 238);  // Papier: Flächen
}  // namespace col

// Dim = eine Graustufe dunkler (Licht aus), Invert = hell/dunkel vertauscht (Symbole auf dunklem Grund)
enum class Shade : uint8_t { Normal, Dim, Invert };

class Canvas {
 public:
  static constexpr int W = 320;
  static constexpr int H = 240;
  uint16_t *buf = nullptr;  // W*H Pixel

  void fill(uint16_t c);
  void rect(int x, int y, int w, int h, uint16_t c);
  void frame(int x, int y, int w, int h, uint16_t c, int t = 2);
  void roundRect(int x, int y, int w, int h, int r, uint16_t c);
  void hline(int x, int y, int w, uint16_t c) { rect(x, y, w, 1, c); }
  // Sprite zeichnen; scale = Pixelgröße (2 = jedes Pixel wird 2x2)
  void blit(const Sprite *s, int x, int y, int scale = 2, bool flip = false, Shade shade = Shade::Normal);
  // Text (UTF-8, Umlaute erlaubt). Gibt die Breite in Pixeln zurück.
  int text(int x, int y, const char *s, uint16_t c, int scale = 2);
  int textWidth(const char *s, int scale = 2) const;
  void textCentered(int cx, int y, const char *s, uint16_t c, int scale = 2);
  // Text mit Umbruch innerhalb einer Breite, zentriert. Gibt die Höhe zurück.
  int textWrapped(int cx, int y, int maxW, const char *s, uint16_t c, int scale = 2);
  // Abdunkeln eines Bereichs (z. B. Licht aus)
  void darken(int x, int y, int w, int h);

 private:
  inline void px(int x, int y, uint16_t c) {
    if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) buf[y * W + x] = c;
  }
};

uint16_t shadeColor(uint16_t c, Shade s);

}  // namespace pf
