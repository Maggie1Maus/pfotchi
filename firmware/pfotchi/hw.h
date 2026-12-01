// hw.h – Schnittstelle zur echten Hardware (nur auf dem Board kompiliert)
#pragma once
#include <stdint.h>
#include "game.h"
#include "ui.h"

// Display
void displayBegin();
void displayPush(const uint16_t *framebuffer);
void displayBacklight(uint8_t level);

// Uhr (Sekunden seit 2000-01-01, lokale Zeit)
void clockBegin();
uint32_t clockNow();
void clockSet(uint32_t secs);
void clockAddDebugOffset(int32_t secs);
bool clockHasRtc();

// Tasten: liefert neu gedrückte Tasten (pf::Btn-Bits), inkl. Tastenwiederholung
void inputBegin();
uint8_t inputPoll(uint32_t ms);

// Ton (läuft auf dem zweiten Prozessorkern)
void soundPlay(pf::Sfx s);

// Speicher (Flash)
bool storageLoad(pf::PetState &pet, bool &soundOn);
void storageSave(const pf::PetState &pet, bool soundOn);

// Fertig eingetippter serieller Befehl (Text nach '#') oder nullptr
const char *serialTakeLine();
