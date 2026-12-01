// render.cpp – Aussehen aller Bildschirme.
// Aufteilung (Querformat 320x240, siehe docs/STIL.md):
//   x   0..39   linke Spalte  (Füttern, Spielen, Putzen, Licht)
//   x  40..279  Zimmer mit Hund (240x240)
//   x 280..319  rechte Spalte (Medizin, Erziehen, Status, Menü)
// Alle Grafiken werden 2-fach vergrößert -> einheitlicher Pixel-Look.
// Farben: nur die 4 Töne aus canvas.h (Tinte, Dunkelgrau, Hellgrau, Papier).
#include "render.h"
#include <stdio.h>
#include "balance.h"
#include "sprites.h"

namespace pf {

namespace {

constexpr int ROOM_X = 40;    // linke Kante des Zimmers
constexpr int ROOM_Y = 0;
constexpr int ROOM_W = 240;
constexpr int ROOM_H = 240;
constexpr int RCX = ROOM_X + ROOM_W / 2;  // Mitte des Zimmers
constexpr int FEET_Y = 226;   // hier stehen die Pfoten
constexpr int SIDE_W = 40;    // Breite einer Symbol-Spalte
constexpr int FIELD_H = 60;   // Höhe eines Symbol-Felds
constexpr int DOG_PX = 96;    // 48 * 2

enum Pose { P_IDLE1 = 0, P_IDLE2, P_HAPPY, P_SAD, P_EAT, P_SLEEP, P_SICK };

const Sprite *petSprite(Form f, int pose) {
  int fi = (int)f;
  if (fi < 0 || fi >= 8) fi = 0;
  const Sprite *s = PET_SPRITES[fi][pose];
  if (!s) s = PET_SPRITES[fi][pose == P_IDLE2 ? P_IDLE2 : P_IDLE1];
  if (!s) s = PET_SPRITES[fi][P_IDLE1];
  return s;
}

const Sprite *menuIcon(int i) {
  switch (i) {
    case M_FOOD: return SPR_ICON_FOOD;
    case M_PLAY: return SPR_ICON_PLAY;
    case M_CLEAN: return SPR_ICON_CLEAN;
    case M_LIGHT: return SPR_ICON_LIGHT;
    case M_MEDICINE: return SPR_ICON_MEDICINE;
    case M_DISCIPLINE: return SPR_ICON_DISCIPLINE;
    case M_STATUS: return SPR_ICON_STATUS;
    default: return SPR_ICON_MENU;
  }
}

bool blink(uint32_t ms, uint32_t period = 500) { return (ms / period) & 1; }

void bubble(Canvas &c, const char *text, int y = 10) {
  int w = c.textWidth(text, 2) + 20;
  if (w > ROOM_W - 8) w = ROOM_W - 8;
  int x = RCX - w / 2;
  c.roundRect(x, y, w, 26, 4, col::INK);
  c.roundRect(x + 2, y + 2, w - 4, 22, 3, col::PAPER);
  c.textCentered(RCX, y + 6, text, col::INK, 2);
}

void panel(Canvas &c, int x, int y, int w, int h) {
  c.roundRect(x, y, w, h, 6, col::INK);
  c.roundRect(x + 3, y + 3, w - 6, h - 6, 5, col::PAPER);
}

// Auswahl-Balken: umgekehrt dargestellt (Tinte-Fläche)
void selBar(Canvas &c, int x, int y, int w, int h) { c.roundRect(x, y, w, h, 4, col::INK); }

void bars(Canvas &c, const Ui &ui, uint32_t ms) {
  // links Füttern..Licht (0..3), rechts Medizin..Menü (4..7)
  c.rect(0, 0, SIDE_W, Canvas::H, col::PAPER);
  c.rect(Canvas::W - SIDE_W, 0, SIDE_W, Canvas::H, col::PAPER);
  c.rect(SIDE_W - 2, 0, 2, Canvas::H, col::INK);
  c.rect(Canvas::W - SIDE_W, 0, 2, Canvas::H, col::INK);
  for (int i = 0; i < M_COUNT; ++i) {
    int x = i < 4 ? 0 : Canvas::W - SIDE_W + 2;  // Innenbereich 38 px breit
    int y = (i % 4) * FIELD_H;
    if (i % 4) c.hline(x + 4, y, SIDE_W - 10, col::GREY_LT);
    if (ui.cursor == i) {
      c.roundRect(x + 2, y + 6, SIDE_W - 6, FIELD_H - 12, 4, col::GREY_LT);
      if (blink(ms, 400)) {
        c.frame(x + 2, y + 6, SIDE_W - 6, FIELD_H - 12, col::INK, 2);
      }
    }
    c.blit(menuIcon(i), x + 3, y + (FIELD_H - 32) / 2, 2);
  }
}

void clockText(Canvas &c, uint32_t now, uint16_t color) {
  DateTime t = fromSeconds(now);
  char buf[8];
  snprintf(buf, sizeof buf, "%02u:%02u", t.hour, t.minute);
  c.text(ROOM_X + 8, ROOM_Y + 8, buf, color, 2);
}

// Das Zimmer mit Hund, Häufchen und Gefühls-Symbolen
void room(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now, int pose, bool showEmotes = true,
          bool overlay = false) {
  const PetState &s = g.s;
  const bool dark = !s.lightsOn && g.alive();
  c.rect(ROOM_X, ROOM_Y, ROOM_W, ROOM_H, dark ? col::GREY_DK : col::PAPER);  // falls kein Hintergrundbild da ist
  c.blit(dark ? SPR_BG_ROOM_NIGHT : SPR_BG_ROOM_DAY, ROOM_X, ROOM_Y, 2);

  for (int i = 0; i < s.poop; ++i)
    c.blit(SPR_ITEM_POOP, ROOM_X + ROOM_W - 36 - 34 * i, FEET_Y - 30, 2, false, dark ? Shade::Dim : Shade::Normal);

  int dx = ROOM_X + (int)ui.dogX;
  int dy = FEET_Y - DOG_PX;
  if (!g.alive()) dy -= 30 + (blink(ms, 700) ? 4 : 0);
  c.blit(petSprite(s.form, pose), dx, dy, 2, ui.dogFlip, dark ? Shade::Dim : Shade::Normal);

  if (showEmotes && g.alive() && s.stage != Stage::Egg) {
    int ex = dx + (ui.dogFlip ? -8 : 72), ey = dy - 8;
    if (s.asleep) c.blit(SPR_EMO_ZZZ, ex, ey - (blink(ms, 800) ? 4 : 0), 2, false, dark ? Shade::Invert : Shade::Normal);
    else if (s.sick) c.blit(SPR_EMO_SICK, ex, ey, 2);
    else if (ms < ui.heartUntil) c.blit(SPR_EMO_HEART, ex, ey - (blink(ms, 300) ? 3 : 0), 2);
    else if (s.call == Call::Discipline) c.blit(SPR_EMO_NOTE, ex, ey - (blink(ms, 300) ? 3 : 0), 2);
  }

  if (overlay) return;  // ein Fenster liegt darüber -> Uhr & Hinweise weglassen
  clockText(c, now, dark ? col::PAPER : col::INK);
  if (g.needsAttention() && blink(ms)) c.blit(SPR_EMO_ATTENTION, ROOM_X + ROOM_W - 40, ROOM_Y + 6, 2);
  if (s.paused) bubble(c, "PAUSE", ROOM_Y + 40);
}

int idlePose(uint32_t ms) { return blink(ms, 500) ? P_IDLE2 : P_IDLE1; }

int mainPose(const Game &g, const Ui &ui, uint32_t ms) {
  const PetState &s = g.s;
  if (!g.alive() || s.stage == Stage::Egg) return idlePose(ms);
  if (s.asleep) return P_SLEEP;
  if (s.sick) return blink(ms, 900) ? P_SICK : P_IDLE1;
  if (ms < ui.heartUntil) return P_HAPPY;
  if (s.call == Call::Hunger || s.call == Call::Happy) return P_SAD;
  return idlePose(ms);
}

void drawMain(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now) {
  room(c, g, ui, ms, now, mainPose(g, ui, ms));
  if (ui.cursor >= 0 && !g.s.paused) bubble(c, Ui::menuLabel((uint8_t)ui.cursor), ROOM_Y + 40);
}

void drawAnim(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now) {
  uint32_t t = ms - ui.animStart;
  int pose = idlePose(ms);
  int dx = ROOM_X + (int)ui.dogX;
  int itemX = dx + (ui.dogFlip ? -20 : DOG_PX - 12), itemY = FEET_Y - 32;
  const Sprite *item = nullptr;
  bool sparkle = false;
  switch (ui.anim) {
    case Anim::Meal:  pose = blink(t, 250) ? P_EAT : P_HAPPY; item = SPR_ITEM_MEAL; break;
    case Anim::Snack: pose = blink(t, 250) ? P_EAT : P_HAPPY; item = SPR_ITEM_SNACK; break;
    case Anim::Clean: pose = P_HAPPY; sparkle = true; break;
    case Anim::Medicine: pose = blink(t, 300) ? P_SICK : P_SAD; item = SPR_ITEM_MEDICINE; break;
    case Anim::Cured: pose = P_HAPPY; sparkle = true; break;
    case Anim::Scold: pose = P_SAD; break;
    case Anim::Unfair: pose = P_SAD; break;
    case Anim::Refuse: pose = g.s.asleep ? P_SLEEP : P_SAD; break;
    case Anim::Hatch: pose = t < ui.animDur / 2 ? idlePose(t * 3) : P_HAPPY; sparkle = t >= ui.animDur / 2; break;
    case Anim::Evolve: pose = blink(t, 200) ? P_HAPPY : P_IDLE1; sparkle = true; break;
    case Anim::PlayEnd: pose = ms < ui.heartUntil ? P_HAPPY : P_SAD; break;
    default: break;
  }
  room(c, g, ui, ms, now, pose, ui.anim != Anim::Scold && ui.anim != Anim::Unfair, true);
  if (item && blink(t, 500)) c.blit(item, itemX, itemY, 2);
  if (ui.anim == Anim::Scold || ui.anim == Anim::Unfair)
    c.blit(SPR_EMO_ANGRY, dx + (ui.dogFlip ? -8 : 72), FEET_Y - DOG_PX - 8, 2);
  if (sparkle) {
    for (int i = 0; i < 4; ++i) {
      if (((t / 150) + i) % 3 == 0) continue;
      int sx = dx - 10 + (i * 37 + (t / 7)) % (DOG_PX + 20);
      int sy = FEET_Y - DOG_PX + (i * 29) % 70;
      c.blit(SPR_EMO_SPARKLE, sx, sy, 2);
    }
  }
  if (ui.anim == Anim::Evolve && g.alive()) {
    char buf[40];
    snprintf(buf, sizeof buf, "Jetzt: %s", g.s.stage == Stage::Adult ? formName(g.s.form) : stageName(g.s.stage));
    bubble(c, buf, ROOM_Y + 10);
  } else {
    bubble(c, ui.animText, ROOM_Y + 10);
  }
}

void drawFoodMenu(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now) {
  room(c, g, ui, ms, now, mainPose(g, ui, ms), true, true);
  const int px = RCX - 90;
  panel(c, px, 40, 180, 130);
  const char *names[2] = {"Mahlzeit", "Snack"};
  const Sprite *items[2] = {SPR_ITEM_MEAL, SPR_ITEM_SNACK};
  for (int i = 0; i < 2; ++i) {
    int y = 54 + i * 44;
    bool sel = ui.foodSel == i;
    if (sel) selBar(c, px + 10, y - 4, 160, 40);
    if (sel) c.roundRect(px + 16, y - 2, 36, 36, 3, col::PAPER);  // Symbol bleibt auf hellem Grund
    c.blit(items[i], px + 18, y, 2);
    c.text(px + 62, y + 9, names[i], sel ? col::PAPER : col::INK, 2);
  }
  c.textCentered(RCX, 146, "A wählen  B zurück", col::GREY_DK, 1);
}

void drawMiniGame(Canvas &c, const Game &g, const Ui &ui, uint32_t ms) {
  c.rect(ROOM_X, ROOM_Y, ROOM_W, ROOM_H, col::PAPER);
  c.blit(SPR_BG_ROOM_DAY, ROOM_X, ROOM_Y, 2);
  int pose = P_IDLE1;
  bool flip = false;
  const char *msg = "Links oder rechts?";
  if (ui.mgRevealUntil) {
    bool hit = ui.mgGuess == ui.mgDir;
    pose = hit ? P_HAPPY : P_SAD;
    flip = ui.mgDir < 0;
    msg = hit ? "Richtig!" : "Daneben!";
  } else {
    pose = idlePose(ms);
    // Pfeile
    if (blink(ms, 450)) {
      c.text(ROOM_X + 14, 130, "<", col::INK, 5);
      c.text(ROOM_X + ROOM_W - 40, 130, ">", col::INK, 5);
    }
  }
  c.blit(petSprite(g.s.form, pose), RCX - DOG_PX / 2, FEET_Y - DOG_PX, 2, flip);
  bubble(c, msg, ROOM_Y + 10);
  char buf[32];
  snprintf(buf, sizeof buf, "Runde %u/%u   Punkte %u", (unsigned)(ui.mgRound + 1 > bal::MINIGAME_ROUNDS ? bal::MINIGAME_ROUNDS : ui.mgRound + 1),
           (unsigned)bal::MINIGAME_ROUNDS, (unsigned)ui.mgWins);
  bubble(c, buf, ROOM_Y + 42);
}

void hearts(Canvas &c, int x, int y, uint8_t n) {
  for (int i = 0; i < 4; ++i) c.blit(i < n ? SPR_EMO_HEART : SPR_EMO_HEART_EMPTY, x + i * 30, y, 2);
}

void drawStatus(Canvas &c, const Game &g) {
  const PetState &s = g.s;
  panel(c, ROOM_X + 4, ROOM_Y + 4, ROOM_W - 8, ROOM_H - 8);
  c.textCentered(RCX, ROOM_Y + 14, "STATUS", col::INK, 3);
  char buf[40];
  int y = ROOM_Y + 46;
  auto row = [&](const char *label, const char *value) {
    c.text(ROOM_X + 16, y, label, col::GREY_DK, 2);
    c.text(ROOM_X + 110, y, value, col::INK, 2);
    y += 26;
  };
  c.textCentered(RCX, y - 4, s.stage == Stage::Adult ? formName(s.form) : stageName(s.stage), col::GREY_DK, 2);
  y += 24;
  uint32_t days = g.ageDays();
  snprintf(buf, sizeof buf, "%lu %s", (unsigned long)days, days == 1 ? "Tag" : "Tage");
  row("Alter", buf);
  snprintf(buf, sizeof buf, "%u g", s.weight);
  row("Gewicht", buf);
  c.text(ROOM_X + 16, y + 8, "Hunger", col::GREY_DK, 2); hearts(c, ROOM_X + 110, y, s.hunger); y += 34;
  c.text(ROOM_X + 16, y + 8, "Laune", col::GREY_DK, 2);  hearts(c, ROOM_X + 110, y, s.happy);  y += 38;
  c.text(ROOM_X + 16, y, "Erziehung", col::GREY_DK, 2);
  c.rect(ROOM_X + 130, y, 96, 16, col::INK);
  c.rect(ROOM_X + 132, y + 2, 92, 12, col::PAPER);
  c.rect(ROOM_X + 132, y + 2, 92 * s.discipline / 100, 12, col::GREY_DK);
  y += 26;
  snprintf(buf, sizeof buf, "Hund Nr. %u", s.generation);
  c.textCentered(RCX, y + 2, buf, col::GREY_DK, 1);
}

void drawMenu(Canvas &c, const Game &g, const Ui &ui) {
  panel(c, ROOM_X + 14, ROOM_Y + 14, ROOM_W - 28, ROOM_H - 28);
  c.textCentered(RCX, ROOM_Y + 26, "MENÜ", col::INK, 3);
  const char *items[5] = {
      g.s.paused ? "Zeit weiterlaufen" : "Zeit anhalten",
      "Uhr stellen",
      ui.soundOn ? "Ton: an" : "Ton: aus",
      "Neues Ei",
      "Zurück",
  };
  for (int i = 0; i < 5; ++i) {
    int y = ROOM_Y + 62 + i * 32;
    bool sel = ui.menuSel == i;
    if (sel) selBar(c, ROOM_X + 24, y - 6, ROOM_W - 48, 28);
    c.textCentered(RCX, y, items[i], sel ? col::PAPER : col::INK, 2);
  }
}

void drawClockSet(Canvas &c, const Ui &ui, uint32_t ms) {
  panel(c, ROOM_X + 10, ROOM_Y + 20, ROOM_W - 20, 190);
  c.textCentered(RCX, ROOM_Y + 32, "UHR STELLEN", col::INK, 2);
  char f[5][6];
  snprintf(f[0], 6, "%02u", ui.clk.hour);
  snprintf(f[1], 6, "%02u", ui.clk.minute);
  snprintf(f[2], 6, "%02u", ui.clk.day);
  snprintf(f[3], 6, "%02u", ui.clk.month);
  snprintf(f[4], 6, "%04u", ui.clk.year);
  // Zeile 1: HH:MM (groß), Zeile 2: TT.MM.JJJJ
  const int X = ROOM_X, Y = ROOM_Y + 60;
  struct Pos { int x, y, scale; } pos[5] = {{X + 50, Y, 4}, {X + 130, Y, 4}, {X + 38, Y + 60, 3}, {X + 86, Y + 60, 3}, {X + 134, Y + 60, 3}};
  c.text(X + 108, Y, ":", col::INK, 4);
  c.text(X + 74, Y + 60, ".", col::INK, 3);
  c.text(X + 122, Y + 60, ".", col::INK, 3);
  for (int i = 0; i < 5; ++i) {
    int w = c.textWidth(f[i], pos[i].scale);
    if (ui.clkField == i) c.rect(pos[i].x - 2, pos[i].y + 8 * pos[i].scale + 2, w + 2, 3, blink(ms, 300) ? col::INK : col::GREY_LT);
    c.text(pos[i].x, pos[i].y, f[i], col::INK, pos[i].scale);
  }
  c.textCentered(RCX, ROOM_Y + 170, "Steuerkreuz: ändern", col::GREY_DK, 1);
  c.textCentered(RCX, ROOM_Y + 182, "A speichern  B zurück", col::GREY_DK, 1);
}

void drawConfirm(Canvas &c, const Game &g) {
  panel(c, ROOM_X + 14, ROOM_Y + 50, ROOM_W - 28, 130);
  c.textCentered(RCX, ROOM_Y + 66, "Neues Ei legen?", col::INK, 2);
  if (g.alive()) c.textWrapped(RCX, ROOM_Y + 94, 190, "Dein jetziger Hund zieht dann aus!", col::GREY_DK, 1);
  c.textCentered(RCX, ROOM_Y + 140, "A = Ja   B = Nein", col::INK, 2);
}

void drawDead(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now) {
  room(c, g, ui, ms, now, idlePose(ms * 2 / 3), false, true);
  c.darken(ROOM_X, ROOM_Y, ROOM_W, ROOM_H);
  // Geist noch einmal hell darüber
  int dy = FEET_Y - DOG_PX - 30 - (blink(ms, 700) ? 4 : 0);
  c.blit(petSprite(Form::Ghost, idlePose(ms * 2 / 3)), RCX - DOG_PX / 2, dy, 2);
  panel(c, ROOM_X + 14, ROOM_Y + 8, ROOM_W - 28, 92);
  c.textCentered(RCX, ROOM_Y + 20, deathText(g.s.death), col::INK, 2);
  char buf[40];
  snprintf(buf, sizeof buf, "Wurde %lu Tage alt", (unsigned long)g.ageDays());
  c.textCentered(RCX, ROOM_Y + 46, buf, col::GREY_DK, 2);
  c.textCentered(RCX, ROOM_Y + 74, "A: neues Ei", col::INK, 2);
}

}  // namespace

void render(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now) {
  bars(c, ui, ms);
  switch (ui.screen) {
    case Screen::Main:       drawMain(c, g, ui, ms, now); break;
    case Screen::Anim:       drawAnim(c, g, ui, ms, now); break;
    case Screen::FoodMenu:   drawFoodMenu(c, g, ui, ms, now); break;
    case Screen::MiniGame:   drawMiniGame(c, g, ui, ms); break;
    case Screen::Status:     room(c, g, ui, ms, now, mainPose(g, ui, ms), false, true); drawStatus(c, g); break;
    case Screen::Menu:       room(c, g, ui, ms, now, mainPose(g, ui, ms), false, true); drawMenu(c, g, ui); break;
    case Screen::ClockSet:   room(c, g, ui, ms, now, mainPose(g, ui, ms), false, true); drawClockSet(c, ui, ms); break;
    case Screen::ConfirmNew: room(c, g, ui, ms, now, mainPose(g, ui, ms), false, true); drawConfirm(c, g); break;
    case Screen::Dead:       drawDead(c, g, ui, ms, now); break;
  }
}

}  // namespace pf
