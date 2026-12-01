// test_game.cpp – testet die Spiellogik am PC (ohne Hardware).
//   cd sim && make test
// Simuliert verschiedene "Pflege-Typen" über zwei Wochen und prüft das Ergebnis.
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../firmware/pfotchi/game.h"
#include "../firmware/pfotchi/timeutil.h"

using namespace pf;

static int failures = 0;
#define CHECK(cond, ...)                                   \
  do {                                                     \
    if (!(cond)) { printf("  FEHLER: "); printf(__VA_ARGS__); printf("\n"); failures++; } \
  } while (0)

struct Outcome { Form form; Death death; double days; uint8_t mistakes; uint8_t disc; uint8_t weight; };

// Ein Spieler, der zwischen 'wakeH' und 'bedH' alle 'every' Minuten nachschaut.
static Outcome runCaretaker(uint32_t every, int wakeH, int bedH, uint32_t seed, bool verbose = false) {
  Game g;
  uint32_t t = toSeconds({2026, 12, 1, 9, 0, 0});
  g.newEgg(t, seed);
  Form lastForm = g.s.form;
  for (uint32_t m = 0; m < 20 * 24 * 60 && g.alive(); ++m) {
    t += 60;
    g.update(t);
    if (verbose && g.s.form != lastForm) {
      printf("    Tag %.2f: %s  (Fehler %u, Erziehung %u%%, Gewicht %u)\n", g.s.ageMinutes / 1440.0,
             stageName(g.s.stage), g.s.careMistakes, g.s.discipline, g.s.weight);
      lastForm = g.s.form;
    }
    DateTime dt = fromSeconds(t);
    bool awakePlayer = dt.hour >= wakeH && dt.hour < bedH;
    if (!awakePlayer || (m % every) != 0) continue;
    // Spieler schaut drauf und kümmert sich um alles
    if (g.s.asleep && g.s.lightsOn) g.toggleLights();
    if (!g.s.asleep && !g.s.lightsOn) g.toggleLights();
    if (g.s.call == Call::Discipline) g.scold();
    while (g.s.hunger < 4 && g.feedMeal() == pf::Result::Ok) {}
    if (g.s.poop) g.clean();
    while (g.s.sick) g.medicine();
    while (g.canPlay() && g.s.happy < 4) g.playResult(true);
  }
  return {g.s.form == Form::Ghost ? Form::Ghost : g.s.form, g.s.death, g.s.ageMinutes / 1440.0, g.s.careMistakes,
          g.s.discipline, g.s.weight};
}

// Merkt sich die erwachsene Form, bevor der Hund stirbt
static Form adultFormOf(uint32_t every, int wakeH, int bedH, uint32_t seed) {
  Game g;
  uint32_t t = toSeconds({2026, 12, 1, 9, 0, 0});
  g.newEgg(t, seed);
  for (uint32_t m = 0; m < 20 * 24 * 60 && g.alive(); ++m) {
    t += 60;
    g.update(t);
    if (g.s.stage == Stage::Adult) return g.s.form;
    DateTime dt = fromSeconds(t);
    if (!(dt.hour >= wakeH && dt.hour < bedH) || (m % every) != 0) continue;
    if (g.s.asleep && g.s.lightsOn) g.toggleLights();
    if (!g.s.asleep && !g.s.lightsOn) g.toggleLights();
    if (g.s.call == Call::Discipline) g.scold();
    while (g.s.hunger < 4 && g.feedMeal() == pf::Result::Ok) {}
    if (g.s.poop) g.clean();
    while (g.s.sick) g.medicine();
    while (g.canPlay() && g.s.happy < 4) g.playResult(true);
  }
  return Form::Ghost;
}

int main() {
  printf("== Zeitrechnung\n");
  for (uint32_t s : {0u, 86399u, 86400u, 820000000u, 912345678u}) {
    DateTime d = fromSeconds(s);
    CHECK(toSeconds(d) == s, "Roundtrip %u", s);
  }
  DateTime d = fromSeconds(toSeconds({2028, 2, 29, 23, 59, 30}));
  CHECK(d.year == 2028 && d.month == 2 && d.day == 29 && d.hour == 23 && d.minute == 59, "Schalttag");

  printf("== Schlafenszeiten\n");
  CHECK(Game::inSleepWindow(Stage::Adult, 23 * 60), "Erwachsen schläft um 23 Uhr");
  CHECK(Game::inSleepWindow(Stage::Adult, 7 * 60), "Erwachsen schläft um 7 Uhr");
  CHECK(!Game::inSleepWindow(Stage::Adult, 12 * 60), "Erwachsen wach um 12 Uhr");
  CHECK(!Game::inSleepWindow(Stage::Baby, 23 * 60), "Welpe schläft nicht nach Plan");

  printf("== Ei schlüpft nach 5 Minuten\n");
  {
    Game g; uint32_t t = toSeconds({2026, 12, 1, 12, 0, 0});
    g.newEgg(t, 1);
    uint16_t ev = g.update(t + 4 * 60);
    CHECK(g.s.stage == Stage::Egg && !(ev & EV_HATCH), "nach 4 min noch Ei");
    ev = g.update(t + 5 * 60);
    CHECK(g.s.stage == Stage::Baby && (ev & EV_HATCH), "nach 5 min Welpe");
  }

  printf("== Pause hält die Zeit an\n");
  {
    Game g; uint32_t t = toSeconds({2026, 12, 1, 12, 0, 0});
    g.newEgg(t, 1);
    g.update(t + 10 * 60);
    uint8_t h = g.s.hunger;
    g.setPaused(true, t + 10 * 60);
    g.update(t + 10 * 3600);
    g.setPaused(false, t + 10 * 3600);
    g.update(t + 10 * 3600 + 60);
    CHECK(g.s.hunger == h && g.alive(), "Hunger unverändert nach 10 h Pause (%u -> %u)", h, g.s.hunger);
  }

  printf("== Schimpfen\n");
  {
    Game g; uint32_t t = toSeconds({2026, 12, 1, 12, 0, 0});
    g.newEgg(t, 1); g.update(t + 6 * 60);
    g.s.happy = 3; g.s.fakeCall = false;
    CHECK(g.scold() == pf::Result::Unfair && g.s.happy == 2, "unfaires Schimpfen kostet Laune");
    g.s.fakeCall = true;
    CHECK(g.scold() == pf::Result::Disciplined && g.s.discipline == 25, "berechtigtes Schimpfen erzieht");
  }

  printf("== Vernachlässigung: niemand kümmert sich\n");
  {
    Outcome r = runCaretaker(1u << 30, 0, 0, 7);
    printf("   -> gestorben nach %.2f Tagen: %s\n", r.days, deathText(r.death));
    CHECK(r.death == Death::Hunger || r.death == Death::Sickness, "stirbt an Vernachlässigung");
    CHECK(r.days < 2.0, "stirbt innerhalb von 2 Tagen");
  }

  printf("== Vorbildlich: schaut alle 10 min (8-22 Uhr)\n");
  {
    Outcome r = runCaretaker(10, 8, 22, 42, true);
    printf("   -> %s nach %.2f Tagen\n", deathText(r.death), r.days);
    CHECK(r.death == Death::OldAge, "stirbt an Altersschwäche");
    CHECK(r.days > 13.0 && r.days < 16.5, "lebt ca. 2 Wochen");
  }

  printf("== Verteilung der Endformen (je 20 Hunde)\n");
  struct P { const char *name; uint32_t every; int w, b; } players[] = {
      {"alle 10 min, 8-22 Uhr", 10, 8, 22},
      {"stündlich, 8-22 Uhr", 60, 8, 22},
      {"alle 3 h, 8-22 Uhr", 180, 8, 22},
      {"nur abends 17-22 Uhr, alle 20 min", 20, 17, 22},
  };
  for (auto &p : players) {
    int cnt[(int)Form::Count] = {0};
    for (uint32_t seed = 1; seed <= 20; ++seed) cnt[(int)adultFormOf(p.every, p.w, p.b, seed * 7919)]++;
    printf("   %-42s Sonnenschein %2d | Gemütlich %2d | Strolch %2d | vorher gestorben %2d\n", p.name,
           cnt[(int)Form::AdultSunny], cnt[(int)Form::AdultCozy], cnt[(int)Form::AdultRascal], cnt[(int)Form::Ghost]);
  }

  printf("\n%s (%d Fehler)\n", failures ? "TESTS FEHLGESCHLAGEN" : "Alle Tests bestanden", failures);
  return failures ? 1 : 0;
}
