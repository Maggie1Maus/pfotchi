// game.h – die eigentliche Spiellogik von Pfotchi.
// Komplett hardwareunabhängig: bekommt nur "jetzt" (Sekunden seit 2000) übergeben.
#pragma once
#include <stdint.h>

namespace pf {

enum class Stage : uint8_t { Egg = 0, Baby, Child, Teen, Adult, Dead };

// Bestimmt, welches Sprite-Set gezeichnet wird
enum class Form : uint8_t {
  Egg = 0,
  Baby,         // Welpe
  Child,        // Junghund
  Teen,         // Halbstarker
  AdultSunny,   // Sonnenschein – sehr gut gepflegt
  AdultCozy,    // Gemütlich – okay gepflegt / pummelig
  AdultRascal,  // Strolch – vernachlässigt / unerzogen
  Ghost,        // nach dem Tod
  Count
};

enum class Death : uint8_t { None = 0, OldAge, Hunger, Sickness };

enum class Call : uint8_t { None = 0, Hunger, Happy, Discipline, Lights };

// Ereignisse, die die Oberfläche (Ton, Bildschirm wecken) interessieren
enum Event : uint16_t {
  EV_HATCH  = 1 << 0,
  EV_EVOLVE = 1 << 1,
  EV_CALL   = 1 << 2,
  EV_DIED   = 1 << 3,
  EV_POOP   = 1 << 4,
  EV_SICK   = 1 << 5,
  EV_SLEEP  = 1 << 6,
  EV_WAKE   = 1 << 7,
};

// Ergebnis einer Aktion – die Oberfläche zeigt passend dazu eine Animation
enum class Result : uint8_t {
  Ok = 0,
  Full,        // satt / will nicht
  Asleep,      // schläft gerade
  Sick,        // ist krank und mag nicht
  Nothing,     // nichts zu tun
  Cured,       // wieder gesund
  NotNeeded,   // Medizin unnötig
  Disciplined, // Schimpfen war berechtigt
  Unfair,      // Schimpfen war unberechtigt
  NotPossible, // z. B. als Ei
};

// Alles, was gespeichert werden muss. Nur einfache Typen -> direkt in den Flash schreibbar.
struct PetState {
  uint32_t lastTick;        // bis hierhin ist simuliert (Sekunden seit 2000)
  uint32_t ageMinutes;      // Lebenszeit seit dem Ei
  uint32_t stageMinutes;    // Zeit in der aktuellen Phase
  uint32_t lifespanMinutes; // wird beim Erwachsenwerden festgelegt
  uint32_t rng;             // Zufallszustand
  uint32_t lastDay;         // für "Snacks pro Tag"

  Stage stage;
  Form form;
  Death death;
  Call call;

  uint8_t hunger;       // 0..4 Herzen
  uint8_t happy;        // 0..4 Herzen
  uint8_t discipline;   // 0..100 %
  uint8_t weight;       // Gramm (Fantasiewert)
  uint8_t poop;         // 0..4 Häufchen
  uint8_t medsNeeded;   // >0 wenn krank
  uint8_t careMistakes; // seit Beginn der Junghund-Phase
  uint8_t totalMistakes;
  uint8_t snacksToday;

  bool sick;
  bool asleep;
  bool lightsOn;
  bool paused;
  bool fakeCall;        // Hund ruft "zum Test" -> schimpfen!
  bool callCounted;     // Ruf wurde schon als Fehler gezählt

  uint16_t hungerTimer, happyTimer, poopTimer;
  uint16_t callMinutes;
  uint16_t hungerZeroMinutes;
  uint16_t sickMinutes;
  uint16_t dirtyMinutes;
  uint16_t generation;  // wie viele Hunde schon großgezogen wurden
};

class Game {
 public:
  PetState s{};

  void newEgg(uint32_t now, uint32_t seed);
  // Simuliert alle vollen Minuten bis "now". Gibt gesammelte Events zurück.
  uint16_t update(uint32_t now);

  // ---- Aktionen ----
  Result feedMeal();
  Result feedSnack();
  Result clean();
  Result medicine();
  Result scold();
  Result toggleLights();
  bool canPlay() const;
  void playResult(bool won);
  void setPaused(bool p, uint32_t now);

  // ---- Abfragen für die Anzeige ----
  bool alive() const { return s.stage != Stage::Dead; }
  bool needsAttention() const { return s.call != Call::None; }
  uint32_t ageDays() const { return s.ageMinutes / (24 * 60); }
  uint8_t stageIndex() const { return (uint8_t)s.stage; }

  // Hilfsfunktion (auch für Tests)
  static bool inSleepWindow(Stage st, uint16_t minuteOfDay);

 private:
  uint16_t events_ = 0;
  uint32_t rand32();
  bool chance(uint32_t oneIn) { return oneIn > 0 && (rand32() % oneIn) == 0; }
  void stepMinute(uint32_t t);
  void evolve();
  void die(Death why);
  void updateCall(bool tick);
  void makeSick();
};

const char *stageName(Stage st);
const char *formName(Form f);
const char *deathText(Death d);

}  // namespace pf
