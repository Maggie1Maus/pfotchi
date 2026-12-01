#!/usr/bin/env python3
"""
make_placeholders.py – malt Platzhalter-Grafiken im Pfotchi-Stil (docs/STIL.md),
damit das Spiel sofort läuft, bevor die richtigen Bilder (docs/BILDAUFTRAG.md) fertig sind.

    python3 tools/make_placeholders.py           # überschreibt NUR fehlende Dateien
    python3 tools/make_placeholders.py --force   # überschreibt alles

Stil: 4 Graustufen, geschlossene schwarze Umrisse, großer runder Kopf.
Die Figuren werden aus Formen (Ellipsen, Polygone) zusammengesetzt. Die Umrisse
entstehen automatisch an jeder Kante zwischen Form und Umgebung.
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
#            Größe  Fell    Ohren  Extra
DOGS = {
    "baby":   (0.72, PAPER, LT, None),
    "child":  (0.84, PAPER, LT, "spot"),
    "teen":   (0.94, PAPER, LT, "ear_up"),
    "sunny":  (1.00, PAPER, LT, "bandana"),
    "cozy":   (1.00, PAPER, LT, "sweater"),
    "rascal": (1.00, LT, DK, "patch"),
}


def eye(p, x, y, pose, extra, side):
    """Augen: groß, schwarz, mit Lichtpunkt (2x3 + Glanz)."""
    if pose in ("happy", "eat"):
        p.px([(x - 1, y + 1), (x, y), (x + 1, y), (x + 2, y + 1)])
    elif pose == "sleep":
        p.px([(x - 1, y + 1), (x, y + 2), (x + 1, y + 2), (x + 2, y + 1)])
    elif pose == "sick":
        p.px([(x - 1, y - 1), (x, y - 1), (x + 1, y - 1), (x + 2, y - 1), (x + 2, y), (x + 2, y + 1),
              (x + 1, y + 2), (x, y + 2), (x - 1, y + 2), (x - 1, y + 1), (x, y), (x + 1, y + 1)])
    elif extra == "sweater" and pose in ("idle1", "idle2"):
        # gemütlich: halb geschlossene Augen
        p.px([(x - 1, y), (x, y), (x + 1, y), (x + 2, y), (x, y + 1), (x + 1, y + 1)])
    else:
        p.px([(x, y - 1), (x + 1, y - 1)])
        p.px([(xx, yy) for xx in range(x - 1, x + 3) for yy in range(y, y + 3)])
        p.px([(x, y)], PAPER)  # Lichtpunkt
        if pose == "sad":
            p.px([(x - 1, y - 2), (x, y - 2)] if side < 0 else [(x + 1, y - 2), (x + 2, y - 2)])


def draw_dog(pose, k, fur, ear, extra):
    W = 48
    p = Pix(W, W)
    ground = 46
    cx = 23  # Körpermitte, Gesicht schaut leicht nach rechts (+2)

    def S(v):
        return v * k

    bob = 1 if pose == "idle2" else 0
    head_dy = {"eat": 4, "sad": 1, "sick": 1}.get(pose, 0) + bob
    lanky = extra == "ear_up"

    if pose == "sleep":
        # zusammengerollt: breiter flacher Körper, Kopf vorne rechts darauf
        bw, bh = S(36), S(16)
        p.ellipse((cx + S(11), ground - bh * 0.9, cx + S(19), ground - bh * 0.4), ear)  # Schwanz hinten links? -> rechts eingerollt
        p.ellipse((cx - bw / 2, ground - bh, cx + bw / 2, ground), fur)
        if extra == "sweater":
            p.ellipse((cx - bw / 2, ground - bh, cx + bw / 2, ground), LT, outline=False)
            p.dither((cx - bw / 2, ground - bh, cx + bw / 2, ground), PAPER)
        hw, hh = S(28), S(22)
        hx, hy = cx + S(4), ground - hh / 2 - 1
    else:
        bw = S(24) * (1.2 if extra == "sweater" else 1.0)
        bh = S(17) * (1.15 if lanky else 1.0)
        # Schwanz (hinter dem Körper)
        up = pose in ("happy", "idle2", "eat")
        tx = cx - bw / 2 + S(1)
        ty = ground - bh * (1.0 if up else 0.55)
        p.ellipse((tx - S(6), ty - S(5), tx + S(2), ty + S(2)), ear)
        # Körper
        p.ellipse((cx - bw / 2, ground - bh, cx + bw / 2, ground), fur)
        p.ellipse((cx - bw / 4 + S(2), ground - bh * 0.75, cx + bw / 4 + S(2), ground - 2), PAPER if fur != PAPER else fur,
                  outline=False)
        if extra == "spot":
            p.ellipse((cx - bw / 2, ground - bh, cx - S(2), ground - bh * 0.4), LT, outline=False)
        if extra == "sweater":
            p.rect((cx - bw / 2, ground - bh, cx + bw / 2, ground - S(5)), LT, outline=False)
            for yy in range(round(ground - bh + 2), round(ground - S(5)), 3):
                p.dither((cx - bw / 2, yy, cx + bw / 2, yy), PAPER)
        # Pfoten
        for sx in (-1, 1):
            fx = cx + S(2) + sx * S(6)
            p.ellipse((fx - S(3.5), ground - S(5), fx + S(3.5), ground), fur)
        hw, hh = S(34), S(28)
        hx = cx + S(1)
        hy = ground - bh - hh * 0.32 + head_dy

    # Kopf
    top = hy - hh / 2
    p.ellipse((hx - hw / 2, top, hx + hw / 2, hy + hh / 2), fur)
    if pose == "sick":
        p.dither((hx - hw / 2, top, hx + hw / 2, hy + hh / 2), LT)
    if extra == "patch":
        p.ellipse((hx + S(3), hy - S(6), hx + S(13), hy + S(3)), DK, outline=False)
    # Fell-Büschel
    if extra in ("bandana", "patch"):
        tuft = [(hx - S(4), top + 2), (hx - S(2), top - S(3)), (hx, top + 1), (hx + S(2), top - S(4)), (hx + S(4), top + 2)]
        if extra == "patch":
            tuft = [(hx - S(6), top + 2), (hx - S(5), top - S(4)), (hx - S(2), top), (hx, top - S(5)), (hx + S(2), top),
                    (hx + S(5), top - S(3)), (hx + S(5), top + 2)]
        p.poly(tuft, fur)
    # Ohren (über dem Kopf, hängend)
    droop = 3 if pose in ("sad", "sick", "sleep") else 0
    for sx in (-1, 1):
        if extra == "ear_up" and sx == 1 and pose not in ("sad", "sick", "sleep"):
            ex = hx + S(9)
            p.poly([(ex - S(5), top + S(4)), (ex + S(4), top + S(5)), (ex + S(2), top - S(8))], ear)
            continue
        ex_out = hx + sx * (hw / 2 + S(3))
        ex_in = hx + sx * (hw / 2 - S(7))
        y0 = top + S(2) + droop
        y1 = hy + S(8) + droop
        p.ellipse((min(ex_out, ex_in), y0, max(ex_out, ex_in), y1), ear)
    if extra == "patch":  # zerzaustes Ohr: Kerbe
        p.ellipse((hx + hw / 2 - S(1), hy + S(2) + droop, hx + hw / 2 + S(4), hy + S(5) + droop), ear)
    # Halstuch
    if extra == "bandana" and pose != "sleep":
        by = hy + hh / 2 - S(2)
        p.poly([(hx - S(9), by), (hx + S(9), by), (hx + S(1), by + S(8))], DK)

    p.finish()

    # Gesicht (nach dem Umriss)
    fx = hx + S(2)  # Gesichtsmitte leicht rechts
    ey = round(hy + S(1))
    ex1, ex2 = round(fx - S(7)), round(fx + S(6))
    eye(p, ex1, ey, pose, extra, -1)
    eye(p, ex2, ey, pose, extra, 1)
    # Bäckchen
    for bx in (ex1 - 2, ex2 + 2):
        p.px([(bx, ey + 4), (bx + 1, ey + 5), (bx + 2, ey + 4)], LT)
    # Nase
    nx, ny = round(fx), round(ey + 3)
    p.px([(nx - 1, ny), (nx, ny), (nx + 1, ny), (nx, ny + 1)])
    # Mund
    my = ny + 2
    if pose in ("happy", "eat"):
        p.px([(nx - 2, my), (nx + 2, my), (nx - 1, my + 1), (nx, my + 1), (nx + 1, my + 1), (nx - 1, my + 2), (nx + 1, my + 2), (nx, my + 3)])
        p.px([(nx, my + 2)], LT)  # Zunge
    elif pose in ("sad", "sick"):
        p.px([(nx - 1, my + 1), (nx, my), (nx + 1, my + 1)])
    elif pose != "sleep":
        p.px([(nx - 2, my), (nx - 1, my + 1), (nx, my), (nx + 1, my + 1), (nx + 2, my)])  # ω
    if pose == "sad":  # Träne
        p.px([(ex1, ey + 4), (ex1, ey + 5)], PAPER)
        p.px([(ex1 - 1, ey + 4), (ex1 + 1, ey + 5), (ex1, ey + 6)], INK)
    if pose == "sick":  # Schweißtropfen
        sx, sy = round(hx + hw / 2 - S(2)), round(top + 1)
        p.px([(sx, sy), (sx - 1, sy + 1), (sx + 1, sy + 1), (sx - 1, sy + 2), (sx + 1, sy + 2), (sx, sy + 3)])
        p.px([(sx, sy + 1), (sx, sy + 2)], PAPER)
    if extra == "bandana" and pose in ("idle1", "happy"):  # Glitzer
        p.px([(3, 6), (2, 7), (3, 7), (4, 7), (3, 8)])
    return p.img


def strip(frames, size=48):
    s = Image.new("RGBA", (size * len(frames), size), CLEAR)
    for i, f in enumerate(frames):
        s.paste(f, (size * i, 0))
    return s


def draw_egg(tilt):
    p = Pix(48, 48)
    ox = 2 * tilt
    p.ellipse((10 + ox, 6, 38 + ox, 46), PAPER)
    for (x, y, r) in ((16, 20, 3), (30, 28, 4), (19, 37, 2), (31, 14, 2)):
        p.ellipse((x + ox - r, y - r, x + ox + r, y + r), LT, outline=False)
    p.finish()
    # Pfotenabdruck
    x, y = 23 + ox, 30
    p.px([(x, y), (x + 1, y), (x - 1, y + 1), (x, y + 1), (x + 1, y + 1), (x + 2, y + 1), (x, y + 2), (x + 1, y + 2)], DK)
    p.px([(x - 2, y - 2), (x, y - 3), (x + 1, y - 3), (x + 3, y - 2)], DK)
    p.px([(15 + ox, 11), (14 + ox, 12)], PAPER)
    return p.img


def draw_ghost(up):
    p = Pix(48, 48)
    y = 18 - 2 * up
    for sx in (-1, 1):  # Flügel
        p.ellipse((24 + sx * 16 - 5, y + 2, 24 + sx * 16 + 5, y + 14), LT)
    p.shape(lambda d: (d.ellipse((10, y - 10, 38, y + 16), fill=1), d.rectangle((10, y + 2, 38, y + 22), fill=1),
                       [d.ellipse((10 + i * 7, y + 18, 17 + i * 7, y + 26), fill=1) for i in range(4)]), PAPER)
    for sx in (-1, 1):  # Ohren
        p.ellipse((24 + sx * 14 - 4, y - 6, 24 + sx * 14 + 4, y + 10), PAPER)
    p.finish()
    # Heiligenschein
    p.d.ellipse((15, y - 17, 33, y - 12), outline=INK)
    p.d.ellipse((16, y - 16, 32, y - 13), outline=LT)
    p.px([(19, y + 2), (20, y + 3), (21, y + 3), (22, y + 2)])
    p.px([(27, y + 2), (28, y + 3), (29, y + 3), (30, y + 2)])
    p.px([(17, y + 6), (18, y + 7), (32, y + 6), (31, y + 7)], LT)
    p.px([(23, y + 6), (24, y + 7), (25, y + 6)])
    return p.img


def make_pets():
    poses = ["idle1", "idle2", "happy", "sad", "eat", "sleep", "sick"]
    for name, (k, fur, ear, extra) in DOGS.items():
        save(strip([draw_dog(p, k, fur, ear, extra) for p in poses]), "pet_" + name)
    save(strip([draw_egg(t) for t in (0, 1)]), "pet_egg")
    save(strip([draw_ghost(u) for u in (0, 1)]), "pet_ghost")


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
