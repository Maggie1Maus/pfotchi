// hw_clock.cpp – Echtzeituhr PCF85063 auf dem Board (I2C-Adresse 0x51)
// Fällt auf eine Software-Uhr zurück, falls kein RTC antwortet.
#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "hw.h"
#include "timeutil.h"

using namespace pf;

static bool hasRtc = false;
static uint32_t softBase = 0, softBaseMs = 0;
static int32_t debugOffset = 0;
static uint32_t cached = 0, cachedMs = 0;

static uint8_t bcd2bin(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t bin2bcd(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

static uint8_t monthFromStr(const char *m) {
  static const char *names = "JanFebMarAprMayJunJulAugSepOctNovDec";
  for (uint8_t i = 0; i < 12; ++i)
    if (strncmp(m, names + i * 3, 3) == 0) return i + 1;
  return 1;
}

// Zeitpunkt des Kompilierens als Startwert, falls die Uhr noch nie gestellt wurde
static uint32_t compileTime() {
  const char *d = __DATE__;  // "Dec  1 2026"
  const char *t = __TIME__;  // "20:30:00"
  DateTime dt;
  dt.month = monthFromStr(d);
  dt.day = (uint8_t)atoi(d + 4);
  dt.year = (uint16_t)atoi(d + 7);
  dt.hour = (uint8_t)atoi(t);
  dt.minute = (uint8_t)atoi(t + 3);
  dt.second = (uint8_t)atoi(t + 6);
  return toSeconds(dt);
}

static bool rtcRead(uint32_t &out) {
  Wire1.beginTransmission(RTC_I2C_ADDR);
  Wire1.write(0x04);  // ab Register "Seconds"
  if (Wire1.endTransmission(false) != 0) return false;
  if (Wire1.requestFrom((uint8_t)RTC_I2C_ADDR, (uint8_t)7) != 7) return false;
  uint8_t r[7];
  for (int i = 0; i < 7; ++i) r[i] = Wire1.read();
  if (r[0] & 0x80) return false;  // OS-Flag: Uhr war ohne Strom -> Zeit ungültig
  DateTime t;
  t.second = bcd2bin(r[0] & 0x7F);
  t.minute = bcd2bin(r[1] & 0x7F);
  t.hour = bcd2bin(r[2] & 0x3F);
  t.day = bcd2bin(r[3] & 0x3F);
  t.month = bcd2bin(r[5] & 0x1F);
  t.year = 2000 + bcd2bin(r[6]);
  if (t.month < 1 || t.month > 12 || t.day < 1) return false;
  out = toSeconds(t);
  return true;
}

static void rtcWrite(uint32_t secs) {
  DateTime t = fromSeconds(secs);
  uint8_t weekday = (uint8_t)((secs / 86400UL + 6) % 7);  // 1.1.2000 war ein Samstag
  Wire1.beginTransmission(RTC_I2C_ADDR);
  Wire1.write(0x04);
  Wire1.write(bin2bcd(t.second));  // löscht auch das OS-Flag
  Wire1.write(bin2bcd(t.minute));
  Wire1.write(bin2bcd(t.hour));
  Wire1.write(bin2bcd(t.day));
  Wire1.write(weekday);
  Wire1.write(bin2bcd(t.month));
  Wire1.write(bin2bcd((uint8_t)(t.year - 2000)));
  Wire1.endTransmission();
}

void clockBegin() {
  // Control_1 lesen: STOP-Bit und 12h-Modus ausschalten
  Wire1.beginTransmission(RTC_I2C_ADDR);
  Wire1.write(0x00);
  hasRtc = Wire1.endTransmission(false) == 0 && Wire1.requestFrom((uint8_t)RTC_I2C_ADDR, (uint8_t)1) == 1;
  if (hasRtc) {
    uint8_t c1 = Wire1.read() & ~((1 << 5) | (1 << 1));
    Wire1.beginTransmission(RTC_I2C_ADDR);
    Wire1.write(0x00);
    Wire1.write(c1);
    Wire1.endTransmission();
    uint32_t t;
    if (!rtcRead(t)) {
      Serial.println("RTC hatte keine gültige Zeit -> setze Kompilierzeit. Bitte im Menü 'Uhr stellen'.");
      rtcWrite(compileTime());
    }
  } else {
    Serial.println("Kein RTC gefunden -> Software-Uhr (läuft nur, solange das Gerät an ist).");
    softBase = compileTime();
    softBaseMs = millis();
  }
  cachedMs = 0;
}

bool clockHasRtc() { return hasRtc; }

uint32_t clockNow() {
  uint32_t ms = millis();
  if (cachedMs && ms - cachedMs < 500) return cached + debugOffset;
  uint32_t t = 0;
  if (hasRtc) {
    // Lesefehler auf dem I2C-Bus: lieber den letzten Wert behalten als springen
    if (!rtcRead(t)) t = cached ? cached : softBase + (ms - softBaseMs) / 1000;
  } else {
    t = softBase + (ms - softBaseMs) / 1000;
  }
  cached = t;
  cachedMs = ms ? ms : 1;
  return cached + debugOffset;
}

void clockSet(uint32_t secs) {
  debugOffset = 0;
  if (hasRtc) rtcWrite(secs);
  softBase = secs;
  softBaseMs = millis();
  cachedMs = 0;
}

void clockAddDebugOffset(int32_t secs) {
  debugOffset += secs;
  cachedMs = 0;
}
#endif
