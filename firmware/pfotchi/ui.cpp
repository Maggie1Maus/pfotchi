// ui.cpp – Bedienung: Menü, Füttern, Minispiel, Einstellungen
#include "ui.h"
#include "balance.h"

namespace pf {

static constexpr int DOG_W = 96;  // 48 px Sprite * 2

const char *Ui::menuLabel(uint8_t item) {
  static const char *L[M_COUNT] = {"Füttern", "Spielen", "Putzen", "Licht", "Medizin", "Erziehen", "Status", "Menü"};
  return item < M_COUNT ? L[item] : "";
}

void Ui::startAnim(Anim a, const char *text, uint32_t ms, uint32_t dur) {
  anim = a;
  animText = text;
  animStart = ms;
  animDur = dur;
  screen = Screen::Anim;
}

void Ui::handleInput(uint8_t p, uint32_t ms, uint32_t now) {
  if (!p) return;
  switch (screen) {
    case Screen::Main: {
      if (p & BTN_START) {
        g_.setPaused(!g_.s.paused, now);
        sound(Sfx::Click); save_ = true;
        return;
      }
      if (p & BTN_SELECT) { screen = Screen::Status; sound(Sfx::Click); return; }
      if (p & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN)) {
        // Querformat: hoch/runter blättert in der Spalte, links/rechts wechselt die Spalte
        if (cursor < 0) cursor = (p & BTN_RIGHT) ? 4 : 0;
        else {
          int column = cursor / 4, row = cursor % 4;
          if (p & BTN_UP) row = (row + 3) % 4;
          else if (p & BTN_DOWN) row = (row + 1) % 4;
          else if (p & BTN_LEFT) column = 0;
          else if (p & BTN_RIGHT) column = 1;
          cursor = (int8_t)(column * 4 + row);
        }
        sound(Sfx::Click);
      }
      if ((p & BTN_A) && cursor >= 0) activate((uint8_t)cursor, ms, now);
      if (p & BTN_B) { cursor = -1; sound(Sfx::Back); }
      return;
    }

    case Screen::FoodMenu: {
      if (p & (BTN_UP | BTN_DOWN)) { foodSel ^= 1; sound(Sfx::Click); }
      if (p & BTN_B) { screen = Screen::Main; sound(Sfx::Back); }
      if (p & BTN_A) {
        Result r = foodSel ? g_.feedSnack() : g_.feedMeal();
        save_ = true;
        if (r == Result::Ok) {
          startAnim(foodSel ? Anim::Snack : Anim::Meal, foodSel ? "Lecker!" : "Mampf mampf!", ms, 2200);
          heartUntil = ms + 3500;
          sound(Sfx::Eat);
        } else {
          startAnim(Anim::Refuse, r == Result::Full ? "Ist schon satt!" : r == Result::Asleep ? "Psst, schläft!" : "Geht gerade nicht", ms);
          sound(Sfx::Error);
        }
      }
      return;
    }

    case Screen::Anim:
      if ((p & (BTN_A | BTN_B)) && ms - animStart > 400) screen = g_.alive() ? Screen::Main : Screen::Dead;
      return;

    case Screen::MiniGame: {
      if (p & BTN_B) { screen = Screen::Main; sound(Sfx::Back); return; }
      if (mgRevealUntil == 0 && (p & (BTN_LEFT | BTN_RIGHT))) {
        mgGuess = (p & BTN_LEFT) ? -1 : 1;
        mgDir = (rnd() & 1) ? 1 : -1;
        bool hit = mgGuess == mgDir;
        if (hit) mgWins++;
        sound(hit ? Sfx::Win : Sfx::Lose);
        mgRevealUntil = ms + 1000;
      }
      return;
    }

    case Screen::Status:
      if (p & (BTN_A | BTN_B | BTN_SELECT | BTN_START)) { screen = Screen::Main; sound(Sfx::Back); }
      return;

    case Screen::Menu: {
      constexpr uint8_t ITEMS = 5;
      if (p & BTN_UP) { menuSel = (uint8_t)((menuSel + ITEMS - 1) % ITEMS); sound(Sfx::Click); }
      if (p & BTN_DOWN) { menuSel = (uint8_t)((menuSel + 1) % ITEMS); sound(Sfx::Click); }
      if (p & (BTN_B | BTN_START)) { screen = Screen::Main; sound(Sfx::Back); return; }
      if (p & BTN_A) {
        sound(Sfx::Click);
        switch (menuSel) {
          case 0: g_.setPaused(!g_.s.paused, now); save_ = true; screen = Screen::Main; break;
          case 1: clk = fromSeconds(now); clk.second = 0; clkField = 0; screen = Screen::ClockSet; break;
          case 2: soundOn = !soundOn; save_ = true; if (soundOn) sound(Sfx::Happy); break;
          case 3: screen = Screen::ConfirmNew; break;
          default: screen = Screen::Main; break;
        }
      }
      return;
    }

    case Screen::ClockSet: {
      if (p & BTN_LEFT) clkField = (uint8_t)((clkField + 4) % 5);
      if (p & BTN_RIGHT) clkField = (uint8_t)((clkField + 1) % 5);
      int d = (p & BTN_UP) ? 1 : (p & BTN_DOWN) ? -1 : 0;
      if (d) {
        auto wrap = [](int v, int lo, int hi) { return v < lo ? hi : v > hi ? lo : v; };
        switch (clkField) {
          case 0: clk.hour = (uint8_t)wrap(clk.hour + d, 0, 23); break;
          case 1: clk.minute = (uint8_t)wrap(clk.minute + d, 0, 59); break;
          case 2: clk.day = (uint8_t)wrap(clk.day + d, 1, 31); break;
          case 3: clk.month = (uint8_t)wrap(clk.month + d, 1, 12); break;
          case 4: clk.year = (uint16_t)wrap(clk.year + d, 2024, 2099); break;
        }
        sound(Sfx::Click);
      }
      if (p & BTN_A) {
        // ungültige Tage (z. B. 31.2.) korrigiert die Umrechnung automatisch in den Folgemonat
        clockValue_ = toSeconds(clk);
        clockPending_ = true;
        screen = Screen::Main;
        sound(Sfx::Happy);
      }
      if (p & BTN_B) { screen = Screen::Menu; sound(Sfx::Back); }
      return;
    }

    case Screen::ConfirmNew:
      if (p & BTN_A) { newEgg_ = true; screen = Screen::Main; cursor = -1; sound(Sfx::Hatch); }
      if (p & BTN_B) { screen = g_.alive() ? Screen::Main : Screen::Dead; sound(Sfx::Back); }
      return;

    case Screen::Dead:
      if (p & (BTN_A | BTN_START)) { screen = Screen::ConfirmNew; sound(Sfx::Click); }
      if (p & BTN_SELECT) { screen = Screen::Status; }
      return;
  }
}

void Ui::activate(uint8_t item, uint32_t ms, uint32_t now) {
  (void)now;
  const bool egg = g_.s.stage == Stage::Egg;
  switch (item) {
    case M_FOOD:
      if (egg) { startAnim(Anim::Refuse, "Noch ein Ei!", ms); sound(Sfx::Error); return; }
      foodSel = 0; screen = Screen::FoodMenu; sound(Sfx::Click);
      return;

    case M_PLAY:
      if (!g_.canPlay()) {
        startAnim(Anim::Refuse, egg ? "Noch ein Ei!" : g_.s.asleep ? "Psst, schläft!" : "Ist zu krank...", ms);
        sound(Sfx::Error);
        return;
      }
      mgRound = 0; mgWins = 0; mgGuess = 0; mgDir = 0; mgRevealUntil = 0;
      screen = Screen::MiniGame; sound(Sfx::Click);
      return;

    case M_CLEAN: {
      Result r = g_.clean();
      save_ = true;
      if (r == Result::Ok) { startAnim(Anim::Clean, "Blitzblank!", ms); sound(Sfx::Happy); }
      else { startAnim(Anim::Refuse, egg ? "Noch ein Ei!" : "Schon sauber!", ms); sound(Sfx::Error); }
      return;
    }

    case M_LIGHT:
      g_.toggleLights(); save_ = true; sound(Sfx::Click);
      return;

    case M_MEDICINE: {
      Result r = g_.medicine();
      save_ = true;
      if (r == Result::Ok) { startAnim(Anim::Medicine, "Noch eine Dosis!", ms); sound(Sfx::Eat); }
      else if (r == Result::Cured) { startAnim(Anim::Cured, "Wieder gesund!", ms, 2200); heartUntil = ms + 3500; sound(Sfx::Happy); }
      else { startAnim(Anim::Refuse, egg ? "Noch ein Ei!" : "Ist gar nicht krank", ms); sound(Sfx::Error); }
      return;
    }

    case M_DISCIPLINE: {
      Result r = g_.scold();
      save_ = true;
      if (r == Result::Disciplined) { startAnim(Anim::Scold, "Hat's verstanden!", ms); sound(Sfx::Click); }
      else if (r == Result::Unfair) { startAnim(Anim::Unfair, "Das war unfair...", ms); sound(Sfx::Sad); }
      else { startAnim(Anim::Refuse, egg ? "Noch ein Ei!" : "Psst, schläft!", ms); sound(Sfx::Error); }
      return;
    }

    case M_STATUS: screen = Screen::Status; sound(Sfx::Click); return;
    case M_MENU: menuSel = 0; screen = Screen::Menu; sound(Sfx::Click); return;
  }
}

void Ui::onGameEvents(uint16_t ev, uint32_t ms) {
  if (!ev) return;
  if (ev & EV_DIED) { screen = Screen::Dead; sound(Sfx::Died); return; }
  if (ev & EV_HATCH) {
    if (screen == Screen::Main || screen == Screen::Anim) startAnim(Anim::Hatch, "Geschlüpft!", ms, 2500);
    sound(Sfx::Hatch); return;
  }
  if (ev & EV_EVOLVE) {
    if (screen == Screen::Main || screen == Screen::Anim) startAnim(Anim::Evolve, "Gewachsen!", ms, 2800);
    sound(Sfx::Evolve); return;
  }
  if (ev & (EV_CALL | EV_SICK)) sound(Sfx::Call);
}

void Ui::tick(uint32_t ms) {
  uint32_t dt = lastTickMs ? ms - lastTickMs : 0;
  if (dt > 200) dt = 200;
  lastTickMs = ms;

  if (!g_.alive() && screen != Screen::Dead && screen != Screen::ConfirmNew && screen != Screen::Status &&
      screen != Screen::Anim)
    screen = Screen::Dead;

  if (screen == Screen::Anim && ms - animStart >= animDur) screen = g_.alive() ? Screen::Main : Screen::Dead;

  if (screen == Screen::MiniGame && mgRevealUntil && ms >= mgRevealUntil) {
    mgRevealUntil = 0; mgGuess = 0; mgDir = 0;
    if (++mgRound >= bal::MINIGAME_ROUNDS) {
      bool won = mgWins >= bal::MINIGAME_WIN_AT;
      g_.playResult(won);
      save_ = true;
      if (won) heartUntil = ms + 3500;
      startAnim(Anim::PlayEnd, won ? "Gewonnen! Juhu!" : "Knapp daneben!", ms, 2200);
      sound(won ? Sfx::Happy : Sfx::Sad);
    }
  }

  // Hund läuft im Zimmer herum
  const bool still = g_.s.stage == Stage::Egg || !g_.alive() || g_.s.asleep || g_.s.paused ||
                     screen == Screen::MiniGame || !g_.s.lightsOn;
  int maxX = 240 - DOG_W - 4 - g_.s.poop * 34;
  if (maxX < 4) maxX = 4;
  if (still) {
    if (g_.s.stage == Stage::Egg || !g_.alive() || screen == Screen::MiniGame) dogX = dogTarget = (240 - DOG_W) / 2;
    return;
  }
  if (dogTarget > maxX) dogTarget = (float)maxX;
  if (ms >= nextWanderMs) {
    dogTarget = (float)(4 + rnd() % (uint32_t)(maxX - 3));
    nextWanderMs = ms + 1500 + rnd() % 3500;
  }
  float speed = (g_.s.sick ? 12.f : 32.f) * dt / 1000.f;
  if (dogX < dogTarget - 0.5f) { dogX += speed; if (dogX > dogTarget) dogX = dogTarget; dogFlip = false; }
  else if (dogX > dogTarget + 0.5f) { dogX -= speed; if (dogX < dogTarget) dogX = dogTarget; dogFlip = true; }
}

}  // namespace pf
