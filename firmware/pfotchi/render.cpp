// render.cpp – Aussehen aller Bildschirme.
// Aufteilung (Hochformat 240x320):
//   y   0..39   obere Menüleiste  (Füttern, Spielen, Putzen, Licht)
//   y  40..279  Zimmer mit Hund
//   y 280..319  untere Menüleiste (Medizin, Erziehen, Status, Menü)
// Alle Grafiken werden 2-fach vergrößert -> einheitlicher Pixel-Look.
#include "render.h"
#include <stdio.h>
#include "balance.h"
#include "sprites.h"

namespace pf {

namespace {

constexpr int ROOM_Y = 40;
constexpr int ROOM_H = 240;
constexpr int FEET_Y = 266;   // hier stehen die Pfoten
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

void bubble(Canvas &c, const char *text, int y = 50) {
  int w = c.textWidth(text, 2) + 20;
  if (w > 232) w = 232;
  int x = (240 - w) / 2;
  c.roundRect(x, y, w, 26, 4, col::INK);
  c.roundRect(x + 2, y + 2, w - 4, 22, 3, col::CREAM);
  c.textCentered(120, y + 6, text, col::INK, 2);
}

void panel(Canvas &c, int x, int y, int w, int h) {
  c.roundRect(x, y, w, h, 6, col::INK);
  c.roundRect(x + 3, y + 3, w - 6, h - 6, 5, col::CREAM);
}

void bars(Canvas &c, const Ui &ui, uint32_t ms) {
  c.rect(0, 0, 240, ROOM_Y, col::CREAM);
  c.rect(0, 280, 240, 40, col::CREAM);
  c.hline(0, ROOM_Y - 2, 240, col::INK);
  c.hline(0, 280, 240, col::INK);
  c.hline(0, 281, 240, col::INK);
  c.hline(0, ROOM_Y - 1, 240, col::INK);
  for (int i = 0; i < M_COUNT; ++i) {
    int cx = 30 + 60 * (i % 4);
    int y = i < 4 ? 2 : 284;
    if (ui.cursor == i) c.roundRect(cx - 22, y, 44, 35, 5, blink(ms, 400) ? col::ROSE : col::ROSE_DK);
    c.blit(menuIcon(i), cx - 16, y + 2, 2);
  }
}

void clockText(Canvas &c, uint32_t now, uint16_t color) {
  DateTime t = fromSeconds(now);
  char buf[8];
  snprintf(buf, sizeof buf, "%02u:%02u", t.hour, t.minute);
  c.text(8, ROOM_Y + 8, buf, color, 2);
}

// Das Zimmer mit Hund, Häufchen und Gefühls-Symbolen
void room(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now, int pose, bool showEmotes = true,
          bool overlay = false) {
  const PetState &s = g.s;
  const bool dark = !s.lightsOn && g.alive();
  c.rect(0, ROOM_Y, 240, ROOM_H, dark ? col::NIGHT : col::CREAM_DK);  // falls kein Hintergrundbild da ist
  c.blit(dark ? SPR_BG_ROOM_NIGHT : SPR_BG_ROOM_DAY, 0, ROOM_Y, 2);

  for (int i = 0; i < s.poop; ++i)
    c.blit(SPR_ITEM_POOP, 240 - 36 - 34 * i, FEET_Y - 30, 2, false, dark ? Shade::Dim : Shade::Normal);

  int dx = (int)ui.dogX;
  int dy = FEET_Y - DOG_PX;
  if (!g.alive()) dy -= 30 + (blink(ms, 700) ? 4 : 0);
  c.blit(petSprite(s.form, pose), dx, dy, 2, ui.dogFlip, dark ? Shade::Dim : Shade::Normal);

  if (showEmotes && g.alive() && s.stage != Stage::Egg) {
    int ex = dx + (ui.dogFlip ? -8 : 72), ey = dy - 8;
    if (s.asleep) c.blit(SPR_EMO_ZZZ, ex, ey - (blink(ms, 800) ? 4 : 0), 2);
    else if (s.sick) c.blit(SPR_EMO_SICK, ex, ey, 2);
    else if (ms < ui.heartUntil) c.blit(SPR_EMO_HEART, ex, ey - (blink(ms, 300) ? 3 : 0), 2);
    else if (s.call == Call::Discipline) c.blit(SPR_EMO_NOTE, ex, ey - (blink(ms, 300) ? 3 : 0), 2);
  }

  if (overlay) return;  // ein Fenster liegt darüber -> Uhr & Hinweise weglassen
  clockText(c, now, dark ? col::CREAM : col::INK);
  if (g.needsAttention() && blink(ms)) c.blit(SPR_EMO_ATTENTION, 240 - 40, ROOM_Y + 6, 2);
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
  int dx = (int)ui.dogX;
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
  panel(c, 30, 80, 180, 130);
  const char *names[2] = {"Mahlzeit", "Snack"};
  const Sprite *items[2] = {SPR_ITEM_MEAL, SPR_ITEM_SNACK};
  for (int i = 0; i < 2; ++i) {
    int y = 94 + i * 44;
    if (ui.foodSel == i) c.roundRect(40, y - 4, 160, 40, 4, col::ROSE);
    c.blit(items[i], 50, y, 2);
    c.text(92, y + 9, names[i], col::INK, 2);
  }
  c.textCentered(120, 186, "A wählen  B zurück", col::INK_SOFT, 1);
}

void drawMiniGame(Canvas &c, const Game &g, const Ui &ui, uint32_t ms) {
  c.rect(0, ROOM_Y, 240, ROOM_H, col::CREAM_DK);
  c.blit(SPR_BG_ROOM_DAY, 0, ROOM_Y, 2);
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
      c.text(14, 170, "<", col::ROSE_DK, 5);
      c.text(240 - 40, 170, ">", col::ROSE_DK, 5);
    }
  }
  c.blit(petSprite(g.s.form, pose), (240 - DOG_PX) / 2, FEET_Y - DOG_PX, 2, flip);
  bubble(c, msg, ROOM_Y + 10);
  char buf[32];
  snprintf(buf, sizeof buf, "Runde %u/%u   Punkte %u", (unsigned)(ui.mgRound + 1 > bal::MINIGAME_ROUNDS ? bal::MINIGAME_ROUNDS : ui.mgRound + 1),
           (unsigned)bal::MINIGAME_ROUNDS, (unsigned)ui.mgWins);
  c.textCentered(120, ROOM_Y + 46, buf, col::INK, 2);
}

void hearts(Canvas &c, int x, int y, uint8_t n) {
  for (int i = 0; i < 4; ++i) c.blit(i < n ? SPR_EMO_HEART : SPR_EMO_HEART_EMPTY, x + i * 30, y, 2);
}

void drawStatus(Canvas &c, const Game &g) {
  const PetState &s = g.s;
  panel(c, 4, ROOM_Y + 4, 232, ROOM_H - 8);
  c.textCentered(120, ROOM_Y + 14, "STATUS", col::INK, 3);
  char buf[40];
  int y = ROOM_Y + 46;
  auto row = [&](const char *label, const char *value) {
    c.text(16, y, label, col::INK_SOFT, 2);
    c.text(110, y, value, col::INK, 2);
    y += 26;
  };
  c.textCentered(120, y - 4, s.stage == Stage::Adult ? formName(s.form) : stageName(s.stage), col::ROSE_DK, 2);
  y += 24;
  uint32_t days = g.ageDays();
  snprintf(buf, sizeof buf, "%lu %s", (unsigned long)days, days == 1 ? "Tag" : "Tage");
  row("Alter", buf);
  snprintf(buf, sizeof buf, "%u g", s.weight);
  row("Gewicht", buf);
  c.text(16, y + 8, "Hunger", col::INK_SOFT, 2); hearts(c, 110, y, s.hunger); y += 34;
  c.text(16, y + 8, "Laune", col::INK_SOFT, 2);  hearts(c, 110, y, s.happy);  y += 38;
  c.text(16, y, "Erziehung", col::INK_SOFT, 2);
  c.rect(130, y, 96, 16, col::INK);
  c.rect(132, y + 2, 92, 12, col::CREAM_DK);
  c.rect(132, y + 2, 92 * s.discipline / 100, 12, col::SAGE);
  y += 26;
  snprintf(buf, sizeof buf, "Hund Nr. %u", s.generation);
  c.textCentered(120, y + 2, buf, col::INK_SOFT, 1);
}

void drawMenu(Canvas &c, const Game &g, const Ui &ui) {
  panel(c, 14, ROOM_Y + 14, 212, ROOM_H - 28);
  c.textCentered(120, ROOM_Y + 26, "MENÜ", col::INK, 3);
  const char *items[5] = {
      g.s.paused ? "Zeit weiterlaufen" : "Zeit anhalten",
      "Uhr stellen",
      ui.soundOn ? "Ton: an" : "Ton: aus",
      "Neues Ei",
      "Zurück",
  };
  for (int i = 0; i < 5; ++i) {
    int y = ROOM_Y + 62 + i * 32;
    if (ui.menuSel == i) c.roundRect(24, y - 6, 192, 28, 4, col::ROSE);
    c.textCentered(120, y, items[i], col::INK, 2);
  }
}

void drawClockSet(Canvas &c, const Ui &ui, uint32_t ms) {
  panel(c, 10, ROOM_Y + 20, 220, 190);
  c.textCentered(120, ROOM_Y + 32, "UHR STELLEN", col::INK, 2);
  char f[5][6];
  snprintf(f[0], 6, "%02u", ui.clk.hour);
  snprintf(f[1], 6, "%02u", ui.clk.minute);
  snprintf(f[2], 6, "%02u", ui.clk.day);
  snprintf(f[3], 6, "%02u", ui.clk.month);
  snprintf(f[4], 6, "%04u", ui.clk.year);
  // Zeile 1: HH:MM (groß), Zeile 2: TT.MM.JJJJ
  struct Pos { int x, y, scale; } pos[5] = {{50, 100, 4}, {130, 100, 4}, {38, 160, 3}, {86, 160, 3}, {134, 160, 3}};
  c.text(108, 100, ":", col::INK, 4);
  c.text(74, 160, ".", col::INK, 3);
  c.text(122, 160, ".", col::INK, 3);
  for (int i = 0; i < 5; ++i) {
    int w = c.textWidth(f[i], pos[i].scale);
    if (ui.clkField == i) c.rect(pos[i].x - 2, pos[i].y + 8 * pos[i].scale + 2, w + 2, 3, blink(ms, 300) ? col::ROSE_DK : col::ROSE);
    c.text(pos[i].x, pos[i].y, f[i], col::INK, pos[i].scale);
  }
  c.textCentered(120, ROOM_Y + 170, "Steuerkreuz: ändern", col::INK_SOFT, 1);
  c.textCentered(120, ROOM_Y + 182, "A speichern  B zurück", col::INK_SOFT, 1);
}

void drawConfirm(Canvas &c, const Game &g) {
  panel(c, 14, ROOM_Y + 50, 212, 130);
  c.textCentered(120, ROOM_Y + 66, "Neues Ei legen?", col::INK, 2);
  if (g.alive()) c.textWrapped(120, ROOM_Y + 94, 190, "Dein jetziger Hund zieht dann aus!", col::ROSE_DK, 1);
  c.textCentered(120, ROOM_Y + 140, "A = Ja   B = Nein", col::INK, 2);
}

void drawDead(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now) {
  room(c, g, ui, ms, now, idlePose(ms * 2 / 3), false, true);
  c.darken(0, ROOM_Y, 240, ROOM_H);
  // Geist noch einmal hell darüber
  int dy = FEET_Y - DOG_PX - 30 - (blink(ms, 700) ? 4 : 0);
  c.blit(petSprite(Form::Ghost, idlePose(ms * 2 / 3)), (240 - DOG_PX) / 2, dy, 2);
  panel(c, 14, ROOM_Y + 8, 212, 92);
  c.textCentered(120, ROOM_Y + 20, deathText(g.s.death), col::INK, 2);
  char buf[40];
  snprintf(buf, sizeof buf, "Wurde %lu Tage alt", (unsigned long)g.ageDays());
  c.textCentered(120, ROOM_Y + 46, buf, col::INK_SOFT, 2);
  c.textCentered(120, ROOM_Y + 74, "A: neues Ei", col::ROSE_DK, 2);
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
