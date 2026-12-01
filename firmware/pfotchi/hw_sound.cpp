// hw_sound.cpp – kleine Piep-Melodien über den PCM5101 (I2S) und den Lautsprecher.
// Läuft komplett auf dem zweiten Prozessorkern (setup1/loop1), damit das Spiel nie hängt.
#ifdef ARDUINO
#include <Arduino.h>
#include "config.h"
#include "hw.h"

#if SOUND_ENABLED
#include <I2S.h>

using namespace pf;

namespace {
constexpr uint32_t RATE = 22050;
struct Note { uint16_t hz; uint16_t ms; };  // hz = 0 -> Pause

// Noten (gerundet)
enum : uint16_t { C5 = 523, D5 = 587, E5 = 659, F5 = 698, G5 = 784, A5 = 880, B5 = 988, C6 = 1047, E6 = 1319, G6 = 1568,
                  G4 = 392, E4 = 330, C4 = 262 };

const Note S_CLICK[]  = {{C6, 25}, {0, 0}};
const Note S_BACK[]   = {{G5, 25}, {0, 0}};
const Note S_ERROR[]  = {{E4, 70}, {0, 30}, {E4, 90}, {0, 0}};
const Note S_CALL[]   = {{A5, 90}, {0, 60}, {A5, 90}, {0, 60}, {A5, 90}, {0, 0}};
const Note S_HAPPY[]  = {{C5, 70}, {E5, 70}, {G5, 70}, {C6, 140}, {0, 0}};
const Note S_SAD[]    = {{G5, 120}, {E5, 120}, {C5, 220}, {0, 0}};
const Note S_EAT[]    = {{E5, 40}, {0, 50}, {E5, 40}, {0, 50}, {G5, 60}, {0, 0}};
const Note S_WIN[]    = {{G5, 60}, {C6, 120}, {0, 0}};
const Note S_LOSE[]   = {{E5, 80}, {C5, 140}, {0, 0}};
const Note S_HATCH[]  = {{C5, 80}, {E5, 80}, {G5, 80}, {C6, 80}, {E6, 80}, {G6, 200}, {0, 0}};
const Note S_EVOLVE[] = {{G4, 90}, {C5, 90}, {E5, 90}, {G5, 90}, {0, 40}, {E5, 90}, {G5, 260}, {0, 0}};
const Note S_DIED[]   = {{G5, 250}, {F5, 250}, {E5, 250}, {D5, 250}, {C5, 600}, {0, 0}};

const Note *melodyFor(Sfx s) {
  switch (s) {
    case Sfx::Click: return S_CLICK;
    case Sfx::Back: return S_BACK;
    case Sfx::Error: return S_ERROR;
    case Sfx::Call: return S_CALL;
    case Sfx::Happy: return S_HAPPY;
    case Sfx::Sad: return S_SAD;
    case Sfx::Eat: return S_EAT;
    case Sfx::Win: return S_WIN;
    case Sfx::Lose: return S_LOSE;
    case Sfx::Hatch: return S_HATCH;
    case Sfx::Evolve: return S_EVOLVE;
    case Sfx::Died: return S_DIED;
    default: return nullptr;
  }
}

I2S i2s(OUTPUT);
volatile uint8_t request = 0;
bool started = false;
}  // namespace

void soundPlay(Sfx s) { request = (uint8_t)s; }

// ---- zweiter Kern ----
void setup1() {
  i2s.setBCLK(PIN_I2S_BCK);  // LRCK = BCK + 1
  i2s.setDATA(PIN_I2S_DIN);
  i2s.setBitsPerSample(16);
  started = i2s.begin(RATE);
}

void loop1() {
  if (!started) { delay(100); return; }
  uint8_t req = request;
  if (req) {
    request = 0;
    const Note *n = melodyFor((Sfx)req);
    for (; n && n->ms; ++n) {
      uint32_t samples = RATE * n->ms / 1000;
      uint32_t half = n->hz ? RATE / (2 * n->hz) : 0;
      for (uint32_t i = 0; i < samples; ++i) {
        int16_t v = 0;
        if (half) {
          // Rechteck mit kurzem Ausklingen -> klingt nach Retro-Piepser, aber nicht zu hart
          int32_t env = SOUND_VOLUME - (int32_t)(SOUND_VOLUME * i / (samples * 2));
          v = ((i / half) & 1) ? (int16_t)env : (int16_t)-env;
        }
        i2s.write16(v, v);
      }
      if (request) break;  // neuer Ton unterbricht den alten
    }
  } else {
    for (int i = 0; i < 64; ++i) i2s.write16(0, 0);  // Stille, hält den DAC ruhig
  }
}

#else
void soundPlay(pf::Sfx) {}
#endif
#endif
