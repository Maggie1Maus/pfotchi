// render.h – malt den kompletten Bildschirm in den Canvas
#pragma once
#include "canvas.h"
#include "game.h"
#include "ui.h"

namespace pf {

// ms = Millisekunden seit Start (für Animationen), now = Uhrzeit (Sekunden seit 2000)
void render(Canvas &c, const Game &g, const Ui &ui, uint32_t ms, uint32_t now);

}  // namespace pf
