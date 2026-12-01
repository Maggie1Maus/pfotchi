// balance.h – alle Spielwerte an einem Ort.
// Hier darfst du nach Herzenslust drehen: Zeiten sind in MINUTEN angegeben.
#pragma once
#include <stdint.h>

namespace pf {
namespace bal {

// ---- Dauer der Lebensphasen ------------------------------------------------
constexpr uint32_t EGG_MINUTES   = 5;            // Ei -> Welpe
constexpr uint32_t BABY_MINUTES  = 60;           // Welpe -> Junghund
constexpr uint32_t CHILD_MINUTES = 24 * 60;      // Junghund -> Halbstarker
constexpr uint32_t TEEN_MINUTES  = 3 * 24 * 60;  // Halbstarker -> Erwachsen

// Gesamte Lebensdauer (ab Ei) je nach erwachsener Form, +/- Zufall
constexpr uint32_t LIFE_SUNNY_MINUTES  = 15 * 24 * 60;
constexpr uint32_t LIFE_COZY_MINUTES   = 14 * 24 * 60;
constexpr uint32_t LIFE_RASCAL_MINUTES = 12 * 24 * 60;
constexpr uint32_t LIFE_RANDOM_MINUTES = 12 * 60;  // bis zu +/- 12 h

// ---- Wie schnell sinken die Werte? (nur im Wachzustand) --------------------
//                                   Ei   Welpe  Jung  Halbst. Erw.
constexpr uint16_t HUNGER_EVERY[5] = {0,  10,    40,   55,     70};
constexpr uint16_t HAPPY_EVERY[5]  = {0,  12,    50,   65,     80};
constexpr uint16_t POOP_EVERY[5]   = {0,  30,    120,  150,    180};

// ---- Schlafenszeiten (Minuten seit Mitternacht) ----------------------------
// Ei und Welpe schlafen nicht nach Plan.
constexpr uint16_t SLEEP_START[5] = {0, 0, 20 * 60, 21 * 60, 22 * 60};
constexpr uint16_t SLEEP_END[5]   = {0, 0, 8 * 60,  8 * 60,  8 * 60};

// ---- Pflegefehler & Konsequenzen -------------------------------------------
constexpr uint16_t CALL_GRACE_MINUTES   = 30;       // Hunger/Laune-Ruf: so lange bis es als Pflegefehler zählt
constexpr uint16_t LIGHTS_GRACE_MINUTES = 60;       // Licht aus nach dem Einschlafen
constexpr uint16_t DISCIPLINE_CALL_MINUTES = 60;    // so lange "testet" der Hund dich (kein Pflegefehler)
constexpr uint16_t STARVE_DEATH_MINUTES = 12 * 60;  // wach & Hunger 0 so lange -> Tod
constexpr uint16_t SICK_DEATH_MINUTES   = 8 * 60;   // krank & unbehandelt so lange -> Tod
constexpr uint16_t DIRTY_SICK_MINUTES   = 90;       // Häufchen liegen so lange -> krank
constexpr uint8_t  MEDS_PER_SICKNESS    = 2;        // so viele Dosen Medizin braucht es
constexpr uint8_t  SNACKS_PER_DAY_OK    = 4;        // mehr Snacks -> Krankheitsrisiko
constexpr uint32_t RANDOM_SICK_CHANCE   = 5000;     // 1 : X pro wacher Minute
constexpr uint32_t FAKE_CALL_CHANCE     = 240;      // 1 : X pro wacher Minute (Junghund/Halbstarker)

// ---- Erziehung & Gewicht ---------------------------------------------------
constexpr uint8_t DISCIPLINE_STEP = 25;
constexpr uint8_t WEIGHT_GAIN_ON_EVOLVE[5] = {0, 5, 5, 10, 10};
constexpr uint8_t HEAVY_WEIGHT = 45;  // ab hier gilt der Hund als pummelig

// ---- Welche erwachsene Form? (gezählt ab Junghund) -------------------------
constexpr uint8_t SUNNY_MAX_MISTAKES    = 2;
constexpr uint8_t SUNNY_MIN_DISCIPLINE  = 75;
constexpr uint8_t RASCAL_MIN_MISTAKES   = 8;
constexpr uint8_t RASCAL_MAX_DISCIPLINE = 24;

// ---- Sonstiges -------------------------------------------------------------
constexpr uint32_t MAX_CATCHUP_MINUTES = 16 * 24 * 60;  // max. nachgeholte Zeit nach dem Einschalten
constexpr uint8_t  MINIGAME_ROUNDS     = 5;
constexpr uint8_t  MINIGAME_WIN_AT     = 3;

}  // namespace bal
}  // namespace pf
