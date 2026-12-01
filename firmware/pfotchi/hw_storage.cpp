// hw_storage.cpp – Spielstand im Flash speichern (EEPROM-Emulation von arduino-pico)
#ifdef ARDUINO
#include <Arduino.h>
#include <EEPROM.h>
#include "hw.h"

using namespace pf;

namespace {
constexpr uint32_t MAGIC = 0x50465431;  // "PFT1"
constexpr uint16_t VERSION = 1;         // erhöhen, wenn sich PetState ändert -> alter Stand wird verworfen

struct Blob {
  uint32_t magic;
  uint16_t version;
  uint16_t size;
  PetState pet;
  uint8_t soundOn;
  uint32_t crc;
};

uint32_t crc32(const uint8_t *d, size_t n) {
  uint32_t c = 0xFFFFFFFF;
  while (n--) {
    c ^= *d++;
    for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320 & (0 - (c & 1)));
  }
  return ~c;
}

bool begun = false;
void ensureBegun() {
  if (!begun) { EEPROM.begin(1024); begun = true; }
}
}  // namespace

bool storageLoad(PetState &pet, bool &soundOn) {
  static_assert(sizeof(Blob) <= 1024, "Spielstand zu groß");
  ensureBegun();
  Blob b;
  EEPROM.get(0, b);
  if (b.magic != MAGIC || b.version != VERSION || b.size != sizeof(PetState)) return false;
  if (crc32((const uint8_t *)&b, offsetof(Blob, crc)) != b.crc) return false;
  pet = b.pet;
  soundOn = b.soundOn != 0;
  return true;
}

void storageSave(const PetState &pet, bool soundOn) {
  ensureBegun();
  Blob b;
  memset(&b, 0, sizeof b);
  b.magic = MAGIC;
  b.version = VERSION;
  b.size = sizeof(PetState);
  b.pet = pet;
  b.soundOn = soundOn;
  b.crc = crc32((const uint8_t *)&b, offsetof(Blob, crc));
  EEPROM.put(0, b);
  EEPROM.commit();
}
#endif
