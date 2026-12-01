// preview.cpp – rendert Beispiel-Bildschirme als Bilder (PPM), ganz ohne Hardware.
//   cd sim && make preview   -> sim/out/*.ppm und sim/out/vorschau.png
#include <cstdio>
#include <vector>
#include "../firmware/pfotchi/canvas.h"
#include "../firmware/pfotchi/game.h"
#include "../firmware/pfotchi/render.h"
#include "../firmware/pfotchi/timeutil.h"
#include "../firmware/pfotchi/ui.h"

using namespace pf;

static std::vector<uint16_t> fb(Canvas::W * Canvas::H);

static void save(const Canvas &c, const char *name) {
  char path[128];
  snprintf(path, sizeof path, "out/%s.ppm", name);
  FILE *f = fopen(path, "wb");
  if (!f) { perror(path); return; }
  fprintf(f, "P6\n%d %d\n255\n", Canvas::W, Canvas::H);
  for (int i = 0; i < Canvas::W * Canvas::H; ++i) {
    uint16_t v = c.buf[i];
    unsigned char rgb[3] = {(unsigned char)(((v >> 11) & 31) * 255 / 31), (unsigned char)(((v >> 5) & 63) * 255 / 63),
                            (unsigned char)((v & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  printf("  out/%s.ppm\n", name);
}

int main() {
  Canvas c;
  c.buf = fb.data();
  uint32_t t0 = toSeconds({2026, 12, 1, 9, 0, 0});

  Game g;
  g.newEgg(t0, 99);
  Ui ui(g);

  // 1) Ei
  ui.tick(1000);
  render(c, g, ui, 1000, t0 + 120);
  save(c, "01_ei");

  // 2) Erwachsener Hund, Hunger-Ruf, 2 Häufchen, Menü "Füttern" ausgewählt
  g.s.stage = Stage::Adult; g.s.form = Form::AdultSunny; g.s.hunger = 0; g.s.happy = 3; g.s.poop = 2;
  g.s.call = Call::Hunger; g.s.weight = 34; g.s.discipline = 75; g.s.ageMinutes = 6 * 1440;
  uint32_t now = toSeconds({2026, 12, 7, 14, 37, 0});
  ui.dogX = 30; ui.cursor = M_FOOD;
  render(c, g, ui, 1600, now);
  save(c, "02_hauptbildschirm");

  // 3) Futterauswahl
  ui.screen = Screen::FoodMenu; ui.foodSel = 1;
  render(c, g, ui, 1600, now);
  save(c, "03_futter");

  // 4) Fressen-Animation
  g.s.call = Call::None; g.s.hunger = 2;
  ui.screen = Screen::Anim; ui.anim = Anim::Meal; ui.animText = "Mampf mampf!"; ui.animStart = 1000; ui.animDur = 2000;
  ui.heartUntil = 5000;
  render(c, g, ui, 1300, now);
  save(c, "04_fressen");

  // 5) Status
  ui.screen = Screen::Status;
  render(c, g, ui, 2000, now);
  save(c, "05_status");

  // 6) Minispiel
  ui.screen = Screen::MiniGame; ui.mgRound = 2; ui.mgWins = 1; ui.mgRevealUntil = 0;
  render(c, g, ui, 2000, now);
  save(c, "06_minispiel");

  // 7) Nacht: schläft, Licht aus
  ui.screen = Screen::Main; ui.cursor = -1; ui.heartUntil = 0; g.s.poop = 0;
  g.s.asleep = true; g.s.lightsOn = false;
  render(c, g, ui, 2000, toSeconds({2026, 12, 7, 23, 12, 0}));
  save(c, "07_nacht");

  // 8) Krank
  g.s.asleep = false; g.s.lightsOn = true; g.s.sick = true; g.s.form = Form::AdultRascal;
  render(c, g, ui, 1000, now);
  save(c, "08_krank");

  // 9) Menü
  ui.screen = Screen::Menu; ui.menuSel = 1; g.s.sick = false;
  render(c, g, ui, 1000, now);
  save(c, "09_menue");

  // 10) Uhr stellen
  ui.screen = Screen::ClockSet; ui.clk = fromSeconds(now); ui.clkField = 1;
  render(c, g, ui, 1000, now);
  save(c, "10_uhr");

  // 11) Gestorben
  g.s.stage = Stage::Dead; g.s.form = Form::Ghost; g.s.death = Death::OldAge; g.s.ageMinutes = 15 * 1440;
  ui.screen = Screen::Dead;
  ui.tick(3000);
  render(c, g, ui, 3000, now);
  save(c, "11_gestorben");
  return 0;
}
