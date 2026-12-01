// hw_input.cpp – Tasten über PCF8574 (I2C), direkte GPIOs und/oder den seriellen Monitor
#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "hw.h"

using namespace pf;

static uint8_t prevHeld = 0;
static uint32_t repeatAt = 0;
static uint8_t serialPressed = 0;
static char lineBuf[48];
static uint8_t lineLen = 0;
static bool inLine = false;

#if INPUT_GPIO
static const int8_t gpioPins[8] = {PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_LEFT, PIN_BTN_RIGHT,
                                   PIN_BTN_A,  PIN_BTN_B,    PIN_BTN_START, PIN_BTN_SELECT};
#endif

void inputBegin() {
#if INPUT_PCF8574
  Wire1.beginTransmission(PCF8574_ADDR);
  Wire1.write(0xFF);  // alle Pins als Eingang (High mit internem Pull-up)
  if (Wire1.endTransmission() != 0) Serial.println("PCF8574 nicht gefunden – Adresse in config.h prüfen.");
#endif
#if INPUT_GPIO
  for (int8_t p : gpioPins)
    if (p >= 0) pinMode(p, INPUT_PULLUP);
#endif
}

static uint8_t readHeld() {
  uint8_t held = 0;
#if INPUT_PCF8574
  if (Wire1.requestFrom((uint8_t)PCF8574_ADDR, (uint8_t)1) == 1) {
    uint8_t v = ~Wire1.read();  // gedrückt = LOW
    if (v & (1 << PCF_BIT_UP)) held |= BTN_UP;
    if (v & (1 << PCF_BIT_DOWN)) held |= BTN_DOWN;
    if (v & (1 << PCF_BIT_LEFT)) held |= BTN_LEFT;
    if (v & (1 << PCF_BIT_RIGHT)) held |= BTN_RIGHT;
    if (v & (1 << PCF_BIT_A)) held |= BTN_A;
    if (v & (1 << PCF_BIT_B)) held |= BTN_B;
    if (v & (1 << PCF_BIT_START)) held |= BTN_START;
    if (v & (1 << PCF_BIT_SELECT)) held |= BTN_SELECT;
  }
#endif
#if INPUT_GPIO
  for (uint8_t i = 0; i < 8; ++i)
    if (gpioPins[i] >= 0 && digitalRead(gpioPins[i]) == LOW) held |= (uint8_t)(1 << i);
#endif
  return held;
}

// Serieller Monitor: einzelne Tasten oder Befehle mit '#'
static void pollSerial() {
#if INPUT_SERIAL
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (inLine) {
      if (ch == '\n' || ch == '\r') {
        lineBuf[lineLen] = 0;
        inLine = false;  // Befehl wird im Hauptprogramm über serialTakeLine() geholt
        return;
      }
      if (lineLen < sizeof(lineBuf) - 1) lineBuf[lineLen++] = ch;
      continue;
    }
    switch (ch) {
      case '#': inLine = true; lineLen = 0; break;
      case 'w': serialPressed |= BTN_UP; break;
      case 's': serialPressed |= BTN_DOWN; break;
      case 'a': serialPressed |= BTN_LEFT; break;
      case 'd': serialPressed |= BTN_RIGHT; break;
      case 'j': serialPressed |= BTN_A; break;
      case 'k': serialPressed |= BTN_B; break;
      case ' ': serialPressed |= BTN_START; break;
      case 'l': serialPressed |= BTN_SELECT; break;
      default: break;
    }
  }
#endif
}

// Liefert einen fertigen seriellen Befehl (ohne '#') oder nullptr
const char *serialTakeLine() {
  if (!inLine && lineLen) {
    lineLen = 0;
    return lineBuf;
  }
  return nullptr;
}

uint8_t inputPoll(uint32_t ms) {
  uint8_t held = readHeld();
  uint8_t pressed = held & ~prevHeld;
  // Tastenwiederholung fürs Steuerkreuz (z. B. beim Uhr stellen)
  const uint8_t dirs = BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT;
  if (pressed & dirs) repeatAt = ms + 450;
  else if ((held & dirs) && (held & dirs) == (prevHeld & dirs) && ms >= repeatAt) {
    pressed |= held & dirs;
    repeatAt = ms + 120;
  }
  prevHeld = held;
  pollSerial();
  pressed |= serialPressed;
  serialPressed = 0;
  return pressed;
}
#endif
