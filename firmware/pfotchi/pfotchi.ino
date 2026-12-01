// =============================================================================
//  Pfotchi – ein selbstgebautes Tamagotchi mit Hund
//  Board: Waveshare RP2350-Touch-LCD-2.8   |   Arduino-Core: arduino-pico (Earle Philhower)
//
//  Aufbau des Codes:
//    game.*     Spielregeln (Hunger, Laune, Wachsen, Tod) – hardwareunabhängig
//    ui.*       Menüs & Bedienung                         – hardwareunabhängig
//    render.*   Aussehen aller Bildschirme                – hardwareunabhängig
//    canvas.*   Zeichenfunktionen & Schrift               – hardwareunabhängig
//    hw_*.cpp   Display, Uhr, Tasten, Ton, Speicher        – nur auf dem Board
//    balance.h  alle Spielwerte zum Drehen
//    config.h   Pins & Hardware-Optionen
// =============================================================================
#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "canvas.h"
#include "game.h"
#include "hw.h"
#include "render.h"
#include "timeutil.h"
#include "ui.h"

using namespace pf;

static uint16_t framebuffer[Canvas::W * Canvas::H];  // 150 KB – passt locker in 520 KB RAM
static Canvas canvas;
static Game game;
static Ui ui(game);

static uint32_t lastFrameMs = 0, lastGameMs = 0, lastSaveMs = 0, lastActivityMs = 0;
static bool screenOn = true;
static bool dirty = false;  // Spielstand hat sich geändert

static void wakeScreen(uint32_t ms) {
  lastActivityMs = ms;
  if (!screenOn) {
    screenOn = true;
    displayBacklight(BACKLIGHT_LEVEL);
  }
}

static void saveNow(uint32_t ms) {
  storageSave(game.s, ui.soundOn);
  lastSaveMs = ms;
  dirty = false;
}

static uint32_t randomSeed32() { return rp2040.hwrand32() ^ micros(); }

static void printStatus() {
  DateTime t = fromSeconds(clockNow());
  Serial.printf("Uhr %02u.%02u.%04u %02u:%02u | %s | Alter %lu min | Hunger %u Laune %u | Erziehung %u | Gewicht %u | "
                "Häufchen %u | krank %d | schläft %d | Licht %d | Pause %d | Fehler %u\n",
                t.day, t.month, t.year, t.hour, t.minute, stageName(game.s.stage), (unsigned long)game.s.ageMinutes,
                game.s.hunger, game.s.happy, game.s.discipline, game.s.weight, game.s.poop, game.s.sick, game.s.asleep,
                game.s.lightsOn, game.s.paused, game.s.careMistakes);
}

// Serielle Befehle: "#zeit 2026-12-01 20:30", "#vor 60", "#status"
static void handleSerialCommand(const char *line) {
  unsigned y, mo, d, h, mi;
  long minutes;
  if (sscanf(line, "zeit %u-%u-%u %u:%u", &y, &mo, &d, &h, &mi) == 5) {
    DateTime t{(uint16_t)y, (uint8_t)mo, (uint8_t)d, (uint8_t)h, (uint8_t)mi, 0};
    uint32_t s = toSeconds(t);
    clockSet(s);
    game.s.lastTick = s;  // Uhr stellen zählt nicht als vergangene Zeit
    dirty = true;
    Serial.println("Uhr gestellt.");
  } else if (sscanf(line, "vor %ld", &minutes) == 1) {
    clockAddDebugOffset((int32_t)minutes * 60);
    Serial.printf("%ld Minuten vorgespult.\n", minutes);
  } else if (strncmp(line, "status", 6) == 0) {
    printStatus();
  } else {
    Serial.println("Befehle: #zeit JJJJ-MM-TT HH:MM | #vor MINUTEN | #status");
  }
}

void setup() {
  pinMode(PIN_BAT_EN, OUTPUT);
  digitalWrite(PIN_BAT_EN, HIGH);  // Strom halten (Akkubetrieb)

  Serial.begin(115200);
  Wire1.setSDA(PIN_I2C_SDA);
  Wire1.setSCL(PIN_I2C_SCL);
  Wire1.begin();
  Wire1.setClock(400000);

  canvas.buf = framebuffer;
  displayBegin();
  clockBegin();
  inputBegin();

  uint32_t ms = millis();
  uint32_t now = clockNow();
  if (!storageLoad(game.s, ui.soundOn)) {
    Serial.println("Kein Spielstand gefunden -> neues Ei.");
    game.newEgg(now, randomSeed32());
    saveNow(ms);
  }
  // Zeit nachholen, die vergangen ist, während das Gerät aus war
  uint16_t ev = game.update(now);
  ui.onGameEvents(ev, ms);
  lastActivityMs = lastGameMs = lastSaveMs = ms;
}

void loop() {
  const uint32_t ms = millis();
  const uint32_t now = clockNow();

  // ---- Eingabe ----
  uint8_t pressed = inputPoll(ms);
  if (pressed) {
    bool wasOff = !screenOn;
    wakeScreen(ms);
    if (!wasOff) ui.handleInput(pressed, ms, now);  // erster Druck weckt nur das Display
  }
  if (const char *line = serialTakeLine()) handleSerialCommand(line);

  // ---- Spiel (einmal pro Sekunde reicht) ----
  if (ms - lastGameMs >= 1000) {
    lastGameMs = ms;
    uint16_t ev = game.update(now);
    if (ev) {
      ui.onGameEvents(ev, ms);
      // Kein Speichern nötig: Nach einem Neustart wird die Zeit ab dem letzten Stand exakt
      // gleich nachgerechnet (gleicher Zufallszustand). Nur Spieleraktionen müssen gesichert werden.
      if (ev & (EV_CALL | EV_SICK | EV_HATCH | EV_EVOLVE | EV_DIED)) wakeScreen(ms);
      if (ev & (EV_EVOLVE | EV_DIED | EV_HATCH)) saveNow(ms);
    }
  }
  ui.tick(ms);

  // ---- Wünsche der Oberfläche ----
  Sfx sfx = ui.takeSfx();
  if (sfx != Sfx::None && ui.soundOn) soundPlay(sfx);
  uint32_t newTime;
  if (ui.takeClockSet(newTime)) {
    clockSet(newTime);
    game.s.lastTick = newTime;  // Uhr stellen zählt nicht als vergangene Zeit
    dirty = true;
  }
  if (ui.takeNewEgg()) {
    game.newEgg(clockNow(), randomSeed32());
    saveNow(ms);
  }
  if (ui.takeSaveRequest()) dirty = true;
  // Flash schonen: Aktionen höchstens alle 20 s sichern, sonst nur selten
  if (dirty && ms - lastSaveMs >= 20000) saveNow(ms);
  if (ms - lastSaveMs >= SAVE_EVERY_MS) saveNow(ms);

  // ---- Anzeige ----
  if (screenOn && ms - lastActivityMs > SCREEN_TIMEOUT_MS && ui.screen == Screen::Main) {
    screenOn = false;
    displayBacklight(0);
    ui.cursor = -1;
  }
  if (screenOn && ms - lastFrameMs >= FRAME_MS) {
    lastFrameMs = ms;
    render(canvas, game, ui, ms, now);
    displayPush(framebuffer);
  }
}
