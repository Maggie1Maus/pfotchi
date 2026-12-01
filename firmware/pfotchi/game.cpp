// game.cpp – Spielregeln von Pfotchi. Siehe docs/DESIGN.md für die Idee dahinter.
#include "game.h"
#include "balance.h"
#include "timeutil.h"

namespace pf {

static inline uint8_t si(Stage st) { return (uint8_t)st < 5 ? (uint8_t)st : 4; }

uint32_t Game::rand32() {
  // xorshift32 – klein, schnell, reproduzierbar
  uint32_t x = s.rng ? s.rng : 0x9E3779B9u;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  s.rng = x;
  return x;
}

void Game::newEgg(uint32_t now, uint32_t seed) {
  uint16_t gen = s.generation;
  s = PetState{};
  s.generation = gen + 1;
  s.rng = seed ? seed : 0xC0FFEEu;
  s.lastTick = now;
  s.lastDay = dayIndex(now);
  s.stage = Stage::Egg;
  s.form = Form::Egg;
  s.hunger = 2;
  s.happy = 2;
  s.weight = 5;
  s.lightsOn = true;
}

bool Game::inSleepWindow(Stage st, uint16_t mod) {
  uint8_t i = si(st);
  if (st == Stage::Egg || st == Stage::Baby || st == Stage::Dead) return false;
  uint16_t a = bal::SLEEP_START[i], b = bal::SLEEP_END[i];
  if (a == b) return false;
  return a > b ? (mod >= a || mod < b) : (mod >= a && mod < b);
}

uint16_t Game::update(uint32_t now) {
  events_ = 0;
  if (now < s.lastTick) { s.lastTick = now; return 0; }  // Uhr wurde zurückgestellt
  if (s.paused || s.stage == Stage::Dead) {
    s.lastTick = now;  // Zeit läuft am Hund vorbei
    return 0;
  }
  uint32_t minutes = (now - s.lastTick) / 60;
  if (minutes > bal::MAX_CATCHUP_MINUTES) {
    s.lastTick = now - bal::MAX_CATCHUP_MINUTES * 60;
    minutes = bal::MAX_CATCHUP_MINUTES;
  }
  for (uint32_t i = 0; i < minutes && s.stage != Stage::Dead; ++i) {
    s.lastTick += 60;
    stepMinute(s.lastTick);
  }
  if (s.stage == Stage::Dead) s.lastTick = now;
  return events_;
}

void Game::stepMinute(uint32_t t) {
  s.ageMinutes++;
  s.stageMinutes++;
  const uint8_t i = si(s.stage);

  // Neuer Tag -> Snack-Zähler zurücksetzen
  uint32_t day = dayIndex(t);
  if (day != s.lastDay) { s.lastDay = day; s.snacksToday = 0; }

  // ---- Schlafen & Aufwachen ----
  bool shouldSleep = inSleepWindow(s.stage, minuteOfDay(t));
  if (shouldSleep && !s.asleep) { s.asleep = true; events_ |= EV_SLEEP; }
  if (!shouldSleep && s.asleep) { s.asleep = false; s.lightsOn = true; events_ |= EV_WAKE; }

  if (s.stage != Stage::Egg && !s.asleep) {
    // ---- Bedürfnisse sinken ----
    if (++s.hungerTimer >= bal::HUNGER_EVERY[i]) { s.hungerTimer = 0; if (s.hunger) s.hunger--; }
    if (++s.happyTimer >= bal::HAPPY_EVERY[i] / (s.sick ? 2 : 1)) { s.happyTimer = 0; if (s.happy) s.happy--; }
    if (++s.poopTimer >= bal::POOP_EVERY[i]) {
      s.poopTimer = 0;
      if (s.poop < 4) { s.poop++; events_ |= EV_POOP; }
    }

    // ---- Testruf (Erziehung) ----
    if (!s.fakeCall && s.call == Call::None && (s.stage == Stage::Child || s.stage == Stage::Teen) &&
        chance(bal::FAKE_CALL_CHANCE)) {
      s.fakeCall = true;
    }

    // ---- Krankheit ----
    if (!s.sick && s.stage != Stage::Baby && chance(bal::RANDOM_SICK_CHANCE)) makeSick();
    s.hungerZeroMinutes = s.hunger == 0 ? s.hungerZeroMinutes + 1 : 0;
  }

  // Häufchen machen krank, wenn sie liegen bleiben (auch nachts)
  if (s.poop > 0 && s.stage != Stage::Egg) {
    if (++s.dirtyMinutes >= bal::DIRTY_SICK_MINUTES && !s.sick) makeSick();
  } else {
    s.dirtyMinutes = 0;
  }
  s.sickMinutes = s.sick ? s.sickMinutes + 1 : 0;

  updateCall(true);

  // ---- Tod ----
  if (s.stage != Stage::Egg && s.stage != Stage::Baby) {
    if (s.hungerZeroMinutes >= bal::STARVE_DEATH_MINUTES) { die(Death::Hunger); return; }
    if (s.sickMinutes >= bal::SICK_DEATH_MINUTES) { die(Death::Sickness); return; }
  }
  if (s.stage == Stage::Adult && s.ageMinutes >= s.lifespanMinutes) { die(Death::OldAge); return; }

  // ---- Wachsen ----
  uint32_t need = 0;
  switch (s.stage) {
    case Stage::Egg:   need = bal::EGG_MINUTES; break;
    case Stage::Baby:  need = bal::BABY_MINUTES; break;
    case Stage::Child: need = bal::CHILD_MINUTES; break;
    case Stage::Teen:  need = bal::TEEN_MINUTES; break;
    default: break;
  }
  if (need && s.stageMinutes >= need) evolve();
}

void Game::updateCall(bool tick) {
  Call want = Call::None;
  if (s.stage == Stage::Egg) {
    want = Call::None;
  } else if (s.asleep) {
    if (s.lightsOn) want = Call::Lights;
  } else if (s.hunger == 0) {
    want = Call::Hunger;
  } else if (s.happy == 0) {
    want = Call::Happy;
  } else if (s.fakeCall) {
    want = Call::Discipline;
  }

  if (want == Call::None) { s.call = Call::None; s.callMinutes = 0; s.callCounted = false; return; }
  if (want != s.call) {
    s.call = want; s.callMinutes = 0; s.callCounted = false;
    events_ |= EV_CALL;
    return;
  }
  if (!tick) return;
  s.callMinutes++;
  if (want == Call::Discipline) {
    // Testruf verpasst: kein Pflegefehler, aber auch keine Erziehung
    if (s.callMinutes >= bal::DISCIPLINE_CALL_MINUTES) { s.fakeCall = false; s.call = Call::None; s.callMinutes = 0; }
    return;
  }
  uint16_t grace = want == Call::Lights ? bal::LIGHTS_GRACE_MINUTES : bal::CALL_GRACE_MINUTES;
  if (s.callMinutes >= grace && !s.callCounted) {
    s.callCounted = true;
    if (s.careMistakes < 255) s.careMistakes++;
    if (s.totalMistakes < 255) s.totalMistakes++;
  }
}

void Game::makeSick() {
  s.sick = true;
  s.medsNeeded = bal::MEDS_PER_SICKNESS;
  events_ |= EV_SICK;
}

void Game::evolve() {
  s.stageMinutes = 0;
  switch (s.stage) {
    case Stage::Egg:
      s.stage = Stage::Baby; s.form = Form::Baby;
      events_ |= EV_HATCH;
      return;
    case Stage::Baby:
      s.stage = Stage::Child; s.form = Form::Child;
      s.careMistakes = 0;  // ab jetzt zählt es für die Endform
      break;
    case Stage::Child:
      s.stage = Stage::Teen; s.form = Form::Teen;
      break;
    case Stage::Teen: {
      s.stage = Stage::Adult;
      uint32_t life;
      if (s.careMistakes >= bal::RASCAL_MIN_MISTAKES || s.discipline <= bal::RASCAL_MAX_DISCIPLINE) {
        s.form = Form::AdultRascal; life = bal::LIFE_RASCAL_MINUTES;
      } else if (s.careMistakes <= bal::SUNNY_MAX_MISTAKES && s.discipline >= bal::SUNNY_MIN_DISCIPLINE &&
                 s.weight <= bal::HEAVY_WEIGHT) {
        s.form = Form::AdultSunny; life = bal::LIFE_SUNNY_MINUTES;
      } else {
        s.form = Form::AdultCozy; life = bal::LIFE_COZY_MINUTES;
      }
      int32_t jitter = (int32_t)(rand32() % (2 * bal::LIFE_RANDOM_MINUTES + 1)) - (int32_t)bal::LIFE_RANDOM_MINUTES;
      s.lifespanMinutes = (uint32_t)((int32_t)life + jitter);
      break;
    }
    default: return;
  }
  uint16_t w = s.weight + bal::WEIGHT_GAIN_ON_EVOLVE[si(s.stage)];
  s.weight = w > 99 ? 99 : (uint8_t)w;
  events_ |= EV_EVOLVE;
}

void Game::die(Death why) {
  s.stage = Stage::Dead;
  s.form = Form::Ghost;
  s.death = why;
  s.call = Call::None;
  s.sick = false;
  s.asleep = false;
  s.lightsOn = true;
  events_ |= EV_DIED;
}

// ---------------------------------------------------------------- Aktionen --

Result Game::feedMeal() {
  if (s.stage == Stage::Egg || s.stage == Stage::Dead) return Result::NotPossible;
  if (s.asleep) return Result::Asleep;
  if (s.hunger >= 4) return Result::Full;
  s.hunger++;
  if (s.weight < 99) s.weight++;
  s.hungerZeroMinutes = 0;
  updateCall(false);
  return Result::Ok;
}

Result Game::feedSnack() {
  if (s.stage == Stage::Egg || s.stage == Stage::Dead) return Result::NotPossible;
  if (s.asleep) return Result::Asleep;
  if (s.happy < 4) s.happy++;
  s.weight = s.weight > 97 ? 99 : s.weight + 2;
  s.snacksToday++;
  if (s.snacksToday > bal::SNACKS_PER_DAY_OK && !s.sick && (rand32() & 1)) makeSick();
  updateCall(false);
  return Result::Ok;
}

Result Game::clean() {
  if (s.stage == Stage::Egg || s.stage == Stage::Dead) return Result::NotPossible;
  if (s.poop == 0) return Result::Nothing;
  s.poop = 0;
  s.dirtyMinutes = 0;
  return Result::Ok;
}

Result Game::medicine() {
  if (s.stage == Stage::Egg || s.stage == Stage::Dead) return Result::NotPossible;
  if (!s.sick) return Result::NotNeeded;
  if (s.medsNeeded) s.medsNeeded--;
  if (s.medsNeeded == 0) { s.sick = false; s.sickMinutes = 0; return Result::Cured; }
  return Result::Ok;
}

Result Game::scold() {
  if (s.stage == Stage::Egg || s.stage == Stage::Dead) return Result::NotPossible;
  if (s.asleep) return Result::Asleep;
  if (s.fakeCall) {
    s.fakeCall = false;
    uint16_t d = s.discipline + bal::DISCIPLINE_STEP;
    s.discipline = d > 100 ? 100 : (uint8_t)d;
    updateCall(false);
    return Result::Disciplined;
  }
  if (s.happy) s.happy--;
  updateCall(false);
  return Result::Unfair;
}

Result Game::toggleLights() {
  if (s.stage == Stage::Dead) return Result::NotPossible;
  s.lightsOn = !s.lightsOn;
  updateCall(false);
  return Result::Ok;
}

bool Game::canPlay() const {
  return s.stage != Stage::Egg && s.stage != Stage::Dead && !s.asleep && !s.sick;
}

void Game::playResult(bool won) {
  if (won) {
    if (s.happy < 4) s.happy++;
    if (s.weight > 1) s.weight--;
  }
  updateCall(false);
}

void Game::setPaused(bool p, uint32_t now) {
  if (p == s.paused) return;
  if (!p) s.lastTick = now;  // angehaltene Zeit wird übersprungen
  else update(now);          // vorher noch alles nachholen
  s.paused = p;
}

// --------------------------------------------------------------- Texte -----

const char *stageName(Stage st) {
  switch (st) {
    case Stage::Egg:   return "Ei";
    case Stage::Baby:  return "Welpe";
    case Stage::Child: return "Junghund";
    case Stage::Teen:  return "Halbstarker";
    case Stage::Adult: return "Erwachsen";
    case Stage::Dead:  return "Hundehimmel";
  }
  return "?";
}

const char *formName(Form f) {
  switch (f) {
    case Form::AdultSunny:  return "Sonnenschein";
    case Form::AdultCozy:   return "Gemütlich";
    case Form::AdultRascal: return "Strolch";
    default: return "";
  }
}

const char *deathText(Death d) {
  switch (d) {
    case Death::OldAge:   return "Alt und glücklich";
    case Death::Hunger:   return "Verhungert";
    case Death::Sickness: return "An Krankheit";
    default: return "";
  }
}

}  // namespace pf
