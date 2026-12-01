#!/usr/bin/env python3
"""
make_placeholders.py – malt Platzhalter-Grafiken im Pfotchi-Stil (docs/STIL.md),
damit das Spiel sofort läuft, bevor die richtigen Bilder (docs/BILDAUFTRAG.md) fertig sind.

    python3 tools/make_placeholders.py           # überschreibt NUR fehlende Dateien
    python3 tools/make_placeholders.py --force   # überschreibt alles

Stil: 4 Graustufen, geschlossene schwarze Umrisse.
Der Hund ist von Hand als Pixel-Raster gezeichnet (tools/dog_pixels.py).
Symbole werden aus Formen zusammengesetzt, die Umrisse entstehen dabei automatisch.
"""
import os
import sys
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "sprites")
FORCE = "--force" in sys.argv

# Palette laut docs/STIL.md
INK = (26, 26, 26, 255)
DK = (90, 90, 90, 255)
LT = (180, 180, 180, 255)
PAPER = (244, 244, 238, 255)
CLEAR = (0, 0, 0, 0)


def save(img, name):
    path = os.path.join(OUT, name + ".png")
    if os.path.exists(path) and not FORCE:
        return
    img.save(path)
    print("  ", name)


# ------------------------------------------------------------ Zeichen-Helfer --
class Pix:
    """Kleine Leinwand: Formen mit eigener Nummer, Umriss wird am Ende berechnet."""

    def __init__(self, w, h):
        self.w, self.h = w, h
        self.label = [[0] * w for _ in range(h)]
        self.color = [[CLEAR] * w for _ in range(h)]
        self.n = 0
        self.ink = set()

    def _mask(self, draw_fn):
        m = Image.new("1", (self.w, self.h), 0)
        draw_fn(ImageDraw.Draw(m))
        return m

    def shape(self, draw_fn, fill, outline=True):
        """Neue Form oben drauf. outline=False: nur Farbe, keine eigene Kante (z. B. Bauchfleck)."""
        m = self._mask(draw_fn)
        if outline:
            self.n += 1
        for y in range(self.h):
            for x in range(self.w):
                if m.getpixel((x, y)):
                    if outline:
                        self.label[y][x] = self.n
                    elif self.label[y][x] == 0:
                        continue  # Farbe nur auf vorhandenen Formen
                    self.color[y][x] = fill

    def ellipse(self, box, fill, outline=True):
        x0, y0, x1, y1 = [round(v) for v in box]
        self.shape(lambda d: d.ellipse((x0, y0, x1, y1), fill=1), fill, outline)

    def poly(self, pts, fill, outline=True):
        pts = [(round(x), round(y)) for x, y in pts]
        self.shape(lambda d: d.polygon(pts, fill=1), fill, outline)

    def rect(self, box, fill, outline=True):
        x0, y0, x1, y1 = [round(v) for v in box]
        self.shape(lambda d: d.rectangle((x0, y0, x1, y1), fill=1), fill, outline)

    def dither(self, box, fill, odd=0):
        """Schachbrett-Raster in einem Bereich (nur auf vorhandenen Formen)."""
        x0, y0, x1, y1 = [round(v) for v in box]
        for y in range(max(0, y0), min(self.h, y1 + 1)):
            for x in range(max(0, x0), min(self.w, x1 + 1)):
                if (x + y + odd) % 2 == 0 and self.label[y][x]:
                    self.color[y][x] = fill

    def finish(self):
        """Umriss: jeder Pixel einer Form, dessen Nachbar leer ist oder zu einer
        TIEFER liegenden Form gehört, wird Tinte."""
        img = Image.new("RGBA", (self.w, self.h), CLEAR)
        for y in range(self.h):
            for x in range(self.w):
                lab = self.label[y][x]
                if not lab:
                    continue
                c = self.color[y][x]
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    nl = self.label[ny][nx] if 0 <= nx < self.w and 0 <= ny < self.h else 0
                    if nl == 0 or nl < lab:
                        c = INK
                        break
                img.putpixel((x, y), c)
        self.img = img
        self.d = ImageDraw.Draw(img)
        return self

    # Details nach dem Umriss
    def px(self, pts, c=INK):
        for x, y in pts:
            if 0 <= x < self.w and 0 <= y < self.h:
                self.img.putpixel((round(x), round(y)), c)

    def line(self, pts, c=INK):
        self.d.line([(round(x), round(y)) for x, y in pts], fill=c)


# ------------------------------------------------------------------ Hunde ---
# Die Hunde sind von Hand als 24x24-Raster gezeichnet (tools/dog_pixels.py)
# und werden 2-fach vergrößert -> grobe Pixel wie auf einem LCD-Taschenhaustier.
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dog_pixels  # noqa: E402

GRID_COLORS = {".": CLEAR, "#": INK, "o": PAPER, "-": LT, "=": DK}


def grid_image(rows):
    img = Image.new("RGBA", (48, 48), CLEAR)
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            c = GRID_COLORS[ch]
            if c != CLEAR:
                for dy in (0, 1):
                    for dx in (0, 1):
                        img.putpixel((2 * x + dx, 2 * y + dy), c)
    return img


def strip(frames, size=48):
    s = Image.new("RGBA", (size * len(frames), size), CLEAR)
    for i, f in enumerate(frames):
        s.paste(f, (size * i, 0))
    return s


def make_pets():
    for form in ("baby", "child", "teen", "sunny", "cozy", "rascal"):
        save(strip([grid_image(dog_pixels.dog(form, p)) for p in dog_pixels.POSES]), "pet_" + form)
    save(strip([grid_image(dog_pixels.egg(t)) for t in (0, 1)]), "pet_egg")
    save(strip([grid_image(dog_pixels.ghost(u)) for u in (0, 1)]), "pet_ghost")


# ---------------------------------------------------------- Symbole 16x16 ---
def icon(build):
    p = Pix(16, 16)
    build(p)
    p.finish()
    return p


def heart(p, fill):
    p.poly([(1, 4), (4, 1), (7, 3), (8, 3), (11, 1), (14, 4), (14, 7), (8, 14), (7, 14), (1, 7)], fill)


def make_icons():
    def food(p):
        p.ellipse((3, 3, 12, 9), DK)
        p.shape(lambda d: d.pieslice((0, 0, 15, 15), 0, 180, fill=1), LT)
    ic = icon(food); ic.px([(5, 4), (8, 4), (10, 5), (6, 6)], LT); save(ic.img, "icon_food")

    ic = icon(lambda p: p.ellipse((1, 1, 14, 14), LT))
    ic.line([(3, 4), (5, 6), (5, 9), (3, 11)], PAPER); ic.line([(12, 4), (10, 6), (10, 9), (12, 11)], PAPER)
    save(ic.img, "icon_play")

    def broom(p):
        p.poly([(11, 0), (14, 2), (8, 9), (6, 7)], DK)
        p.poly([(1, 9), (7, 7), (9, 9), (6, 15), (0, 15)], PAPER)
    ic = icon(broom); ic.line([(2, 14), (5, 10)], LT); ic.line([(4, 14), (7, 10)], LT); save(ic.img, "icon_clean")

    def bulb(p):
        p.rect((5, 10, 10, 15), DK)
        p.ellipse((2, 0, 13, 11), PAPER)
    ic = icon(bulb); ic.px([(5, 3), (5, 4), (6, 2)], LT); ic.line([(5, 12), (10, 12)], LT); save(ic.img, "icon_light")

    def pill(p):
        p.shape(lambda d: d.rounded_rectangle((0, 4, 15, 11), 3, fill=1), PAPER)
        p.rect((0, 4, 7, 11), DK, outline=False)
    ic = icon(pill); ic.line([(8, 5), (8, 10)]); ic.px([(10, 6), (11, 6)], LT); save(ic.img, "icon_medicine")

    def speech(p):
        p.poly([(3, 10), (8, 10), (2, 15)], PAPER)
        p.shape(lambda d: d.rounded_rectangle((0, 0, 15, 12), 3, fill=1), PAPER)
    ic = icon(speech); ic.d.rectangle((7, 2, 8, 7), fill=INK); ic.d.rectangle((7, 9, 8, 10), fill=INK); save(ic.img, "icon_discipline")

    def bars(p):
        p.rect((0, 9, 4, 15), LT); p.rect((5, 5, 10, 15), DK); p.rect((11, 1, 15, 15), INK)
    save(icon(bars).img, "icon_status")

    def gear(p):
        p.shape(lambda d: [d.rectangle(b, fill=1) for b in ((6, 0, 9, 15), (0, 6, 15, 9))] +
                [d.polygon(q, fill=1) for q in (((2, 3), (3, 2), (13, 12), (12, 13)), ((12, 2), (13, 3), (3, 13), (2, 12)))], DK)
        p.ellipse((2, 2, 13, 13), DK)
    ic = icon(gear); ic.d.ellipse((5, 5, 10, 10), fill=PAPER, outline=INK); save(ic.img, "icon_menu")


def make_emotes():
    ic = icon(lambda p: heart(p, INK)); ic.px([(4, 3), (3, 4), (4, 4)], PAPER); save(ic.img, "emo_heart")
    save(icon(lambda p: heart(p, PAPER)).img, "emo_heart_empty")

    def sick(p):
        p.ellipse((0, 1, 15, 15), LT)
        p.dither((0, 1, 15, 15), PAPER)
    ic = icon(sick)
    for x in (4, 10):
        ic.px([(x - 1, 5), (x + 1, 5), (x, 6), (x - 1, 7), (x + 1, 7)])
    ic.line([(5, 11), (6, 10), (7, 11), (8, 10), (9, 11), (10, 10)]); save(ic.img, "emo_sick")

    img = Image.new("RGBA", (16, 16), CLEAR)
    d = ImageDraw.Draw(img)
    for (x, y, s) in ((0, 9, 6), (8, 4, 4), (12, 0, 3)):
        d.line((x, y, x + s, y), fill=INK); d.line((x + s, y, x, y + s), fill=INK); d.line((x, y + s, x + s, y + s), fill=INK)
    save(img, "emo_zzz")

    img = Image.new("RGBA", (16, 16), CLEAR)
    d = ImageDraw.Draw(img)
    for a, b in (((6, 1), (6, 5)), ((1, 6), (5, 6)), ((9, 1), (9, 5)), ((10, 6), (14, 6)),
                 ((1, 9), (5, 9)), ((6, 10), (6, 14)), ((10, 9), (14, 9)), ((9, 10), (9, 14))):
        d.line((a, b), fill=INK, width=2)
    save(img, "emo_angry")

    ic = icon(lambda p: (p.ellipse((1, 10, 7, 15), INK), p.rect((6, 1, 7, 12), INK), p.poly([(6, 1), (13, 3), (13, 6), (7, 4)], INK)))
    save(ic.img, "emo_note")

    ic = icon(lambda p: p.ellipse((0, 0, 15, 15), PAPER))
    ic.d.ellipse((1, 1, 14, 14), outline=INK)
    ic.d.rectangle((7, 3, 8, 9), fill=INK); ic.d.rectangle((7, 11, 8, 12), fill=INK); save(ic.img, "emo_attention")

    ic = icon(lambda p: p.poly([(8, 0), (10, 6), (16, 8), (10, 10), (8, 16), (6, 10), (0, 8), (6, 6)], PAPER))
    ic.px([(8, 7), (7, 8), (8, 8), (9, 8), (8, 9)], LT); save(ic.img, "emo_sparkle")


def make_items():
    def meal(p):
        p.ellipse((2, 3, 13, 10), LT)
        p.shape(lambda d: d.pieslice((0, 1, 15, 15), 0, 180, fill=1), DK)
    ic = icon(meal); ic.px([(4, 5), (7, 4), (10, 5), (6, 6)], DK); ic.line([(3, 11), (12, 11)], LT); save(ic.img, "item_meal")

    def bone(p):
        p.shape(lambda d: (d.rectangle((4, 6, 11, 9), fill=1), [d.ellipse(b, fill=1) for b in
                           ((0, 2, 5, 7), (0, 8, 5, 13), (10, 2, 15, 7), (10, 8, 15, 13))]), PAPER)
    ic = icon(bone); ic.line([(5, 8), (10, 8)], LT); save(ic.img, "item_snack")

    def poop(p):
        p.ellipse((1, 10, 14, 15), DK); p.ellipse((3, 6, 12, 11), DK); p.ellipse((5, 2, 10, 7), DK)
    ic = icon(poop); ic.px([(6, 4), (5, 8), (3, 12)], LT); ic.px([(6, 12), (9, 12)], INK); save(ic.img, "item_poop")

    def bottle(p):
        p.rect((5, 0, 10, 4), PAPER)
        p.shape(lambda d: d.rounded_rectangle((3, 4, 12, 15), 2, fill=1), DK)
        p.rect((4, 8, 11, 12), PAPER, outline=False)
    ic = icon(bottle); ic.line([(7, 9), (7, 11)]); ic.line([(6, 10), (8, 10)]); save(ic.img, "item_medicine")


# ------------------------------------------------------- Hintergrund 120x120 -
def make_bg(night):
    img = Image.new("RGBA", (120, 120))
    d = ImageDraw.Draw(img)
    wall, dots = (DK, INK) if night else (PAPER, LT)
    wain = INK if night else LT
    floor, plank = (INK, DK) if night else (PAPER, LT)
    d.rectangle((0, 0, 119, 119), fill=wall)
    for y in range(4, 70, 8):  # dezente Tapete
        for x in range((y // 8) % 2 * 4, 120, 8):
            d.point((x, y), fill=dots)
    d.rectangle((0, 70, 119, 99), fill=wain)
    if not night:  # Holzvertäfelung: Rasterstreifen
        for x in range(6, 120, 12):
            d.line((x, 73, x, 97), fill=PAPER)
    d.line((0, 70, 119, 70), fill=INK)
    d.line((0, 72, 119, 72), fill=wall if not night else DK)
    d.rectangle((0, 100, 119, 119), fill=floor)
    d.line((0, 100, 119, 100), fill=INK)
    for i, y in enumerate((106, 113)):
        d.line((0, y, 119, y), fill=plank)
        for x in range(10 + i * 14, 120, 28):
            d.line((x, y - 5 if i == 0 else y - 6, x, y), fill=plank)
    # Fenster (oben links, aber unterhalb der Uhrzeit)
    sky = INK if night else PAPER
    d.rectangle((12, 18, 44, 54), fill=sky, outline=INK)
    d.rectangle((13, 19, 43, 53), outline=LT if not night else DK)
    d.line((28, 18, 28, 54), fill=INK); d.line((12, 36, 44, 36), fill=INK)
    d.rectangle((10, 54, 46, 56), fill=LT if not night else DK, outline=INK)
    if night:
        d.ellipse((33, 21, 41, 29), fill=PAPER); d.ellipse((31, 20, 38, 27), fill=INK)  # Mondsichel
        for (x, y) in ((17, 23), (22, 42), (39, 46), (16, 49), (36, 40)):
            d.point((x, y), fill=PAPER)
    else:
        d.ellipse((15, 40, 25, 47), fill=PAPER, outline=LT); d.ellipse((20, 38, 27, 45), fill=PAPER, outline=LT)
        d.line((16, 46, 26, 46), fill=PAPER)
    # Bild an der Wand (rechts, unterhalb des Ruf-Symbols)
    d.rectangle((80, 26, 102, 44), fill=PAPER if not night else DK, outline=INK)
    d.polygon([(83, 41), (89, 32), (95, 41)], fill=LT if not night else INK)
    d.polygon([(90, 41), (95, 35), (100, 41)], fill=DK if not night else INK)
    # Pflanze (unten rechts)
    pot, leaf = (LT, PAPER) if not night else (INK, DK)
    for (x0, y0, x1, y1) in ((101, 74, 108, 89), (107, 68, 113, 87), (110, 77, 118, 90)):
        d.ellipse((x0, y0, x1, y1), fill=leaf, outline=INK)
    d.line((107, 72, 109, 86), fill=INK)
    d.rectangle((103, 86, 115, 99), fill=pot, outline=INK)
    d.line((103, 89, 115, 89), fill=INK)
    return img


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    print("Platzhalter:")
    make_pets(); make_icons(); make_emotes(); make_items()
    save(make_bg(False), "bg_room_day")
    save(make_bg(True), "bg_room_night")
    print("fertig.")
