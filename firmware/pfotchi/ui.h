// ui.h – Menüs, Bildschirme und Animationen. Übersetzt Tastendrücke in Spielaktionen.
// Hardwareunabhängig: bekommt Tasten + Uhrzeit, liefert Sound-/Speicher-Wünsche zurück.
#pragma once
#include <stdint.h>
#include "game.h"
#include "timeutil.h"

namespace pf {

enum Btn : uint8_t {
  BTN_UP = 1, BTN_DOWN = 2, BTN_LEFT = 4, BTN_RIGHT = 8,
  BTN_A = 16, BTN_B = 32, BTN_START = 64, BTN_SELECT = 128,
};

enum class Screen : uint8_t { Main, FoodMenu, Anim, MiniGame, Status, Menu, ClockSet, ConfirmNew, Dead };

enum class Sfx : uint8_t { None = 0, Click, Back, Call, Happy, Sad, Eat, Evolve, Hatch, Died, Win, Lose, Error };

enum class Anim : uint8_t { None, Meal, Snack, Clean, Medicine, Cured, Scold, Unfair, Refuse, Hatch, Evolve, PlayEnd };

// Menüsymbole: linke Spalte 0..3, rechte Spalte 4..7 (von oben nach unten)
enum MenuItem : uint8_t { M_FOOD = 0, M_PLAY, M_CLEAN, M_LIGHT, M_MEDICINE, M_DISCIPLINE, M_STATUS, M_MENU, M_COUNT };

class Ui {
 public:
  explicit Ui(Game &g) : g_(g) {}

  // pro Frame aufrufen
  void handleInput(uint8_t pressed, uint32_t ms, uint32_t now);
  void onGameEvents(uint16_t ev, uint32_t ms);
  void tick(uint32_t ms);  // Animationen / Hund herumlaufen lassen

  // ---- Wünsche an die Hardware (werden vom Hauptprogramm abgeholt) ----
  Sfx takeSfx() { Sfx s = sfx_; sfx_ = Sfx::None; return s; }
  bool takeSaveRequest() { bool r = save_; save_ = false; return r; }
  bool takeClockSet(uint32_t &t) { if (!clockPending_) return false; clockPending_ = false; t = clockValue_; return true; }
  bool takeNewEgg() { bool r = newEgg_; newEgg_ = false; return r; }

  bool soundOn = true;

  // ---- Zustand für die Anzeige (wird von render.cpp gelesen) ----
  Screen screen = Screen::Main;
  int8_t cursor = -1;        // ausgewähltes Menüsymbol, -1 = keins
  uint8_t foodSel = 0;       // 0 Mahlzeit, 1 Snack
  uint8_t menuSel = 0;
  Anim anim = Anim::None;
  uint32_t animStart = 0, animDur = 0;
  const char *animText = "";
  uint32_t heartUntil = 0;   // Herz über dem Kopf zeigen bis ...

  float dogX = 72;           // linke Kante des Hundes (Pixel, gemessen ab linkem Zimmerrand)
  bool dogFlip = false;      // true = schaut nach links
  float dogTarget = 72;
  uint32_t nextWanderMs = 0, lastTickMs = 0;

  // Minispiel "Links oder rechts?"
  uint8_t mgRound = 0, mgWins = 0;
  int8_t mgGuess = 0, mgDir = 0;  // -1 links, +1 rechts, 0 = noch offen
  uint32_t mgRevealUntil = 0;

  DateTime clk{};            // beim Uhr stellen
  uint8_t clkField = 0;      // 0 Std, 1 Min, 2 Tag, 3 Monat, 4 Jahr

  static const char *menuLabel(uint8_t item);

 private:
  Game &g_;
  Sfx sfx_ = Sfx::None;
  bool save_ = false, clockPending_ = false, newEgg_ = false;
  uint32_t clockValue_ = 0;
  uint32_t rng_ = 12345;

  uint32_t rnd() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return rng_; }
  void startAnim(Anim a, const char *text, uint32_t ms, uint32_t dur = 1800);
  void activate(uint8_t item, uint32_t ms, uint32_t now);
  void sound(Sfx s) { sfx_ = s; }
};

}  // namespace pf
