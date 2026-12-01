// timeutil.h – Datum/Uhrzeit <-> Sekunden seit 2000-01-01 00:00 (lokale Zeit)
// Reiner C++-Code ohne Arduino-Abhängigkeit, damit er auch am PC getestet werden kann.
#pragma once
#include <stdint.h>

namespace pf {

struct DateTime {
  uint16_t year;   // z. B. 2026
  uint8_t month;   // 1..12
  uint8_t day;     // 1..31
  uint8_t hour;    // 0..23
  uint8_t minute;  // 0..59
  uint8_t second;  // 0..59
};

// Tage seit 2000-01-01 (Algorithmus nach Howard Hinnant, "days_from_civil")
inline int32_t daysFromCivil(int32_t y, uint32_t m, uint32_t d) {
  y -= m <= 2;
  const int32_t era = (y >= 0 ? y : y - 399) / 400;
  const uint32_t yoe = (uint32_t)(y - era * 400);
  const uint32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468 - 10957;  // 10957 = Tage 1970 -> 2000
}

inline void civilFromDays(int32_t z, int32_t &y, uint32_t &m, uint32_t &d) {
  z += 719468 + 10957;
  const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
  const uint32_t doe = (uint32_t)(z - era * 146097);
  const uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = (int32_t)yoe + era * 400;
  const uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const uint32_t mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp + (mp < 10 ? 3 : -9);
  y += (m <= 2);
}

inline uint32_t toSeconds(const DateTime &t) {
  int32_t days = daysFromCivil(t.year, t.month, t.day);
  if (days < 0) days = 0;
  return (uint32_t)days * 86400UL + t.hour * 3600UL + t.minute * 60UL + t.second;
}

inline DateTime fromSeconds(uint32_t s) {
  DateTime t;
  int32_t y; uint32_t m, d;
  civilFromDays((int32_t)(s / 86400UL), y, m, d);
  t.year = (uint16_t)y; t.month = (uint8_t)m; t.day = (uint8_t)d;
  uint32_t r = s % 86400UL;
  t.hour = r / 3600; t.minute = (r / 60) % 60; t.second = r % 60;
  return t;
}

inline uint16_t minuteOfDay(uint32_t s) { return (uint16_t)((s / 60UL) % 1440UL); }
inline uint32_t dayIndex(uint32_t s) { return s / 86400UL; }

}  // namespace pf
