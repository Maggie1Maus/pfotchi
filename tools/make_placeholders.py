#!/usr/bin/env python3
"""
make_placeholders.py – malt einfache Platzhalter-Grafiken, damit das Spiel sofort läuft,
bevor die richtigen Bilder (siehe docs/BILDAUFTRAG.md) fertig sind.

    python3 tools/make_placeholders.py   # überschreibt NUR fehlende Dateien
    python3 tools/make_placeholders.py --force   # überschreibt alles
"""
import os
import sys
import math
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "sprites")
FORCE = "--force" in sys.argv

INK = (59, 48, 69, 255)
WHITE = (255, 255, 255, 255)
ROSE = (233, 150, 160, 255)
BLUSH = (240, 170, 175, 255)
PINK = (225, 110, 130, 255)
TEAR = (120, 180, 230, 255)
CLEAR = (0, 0, 0, 0)


def save(img, name):
    path = os.path.join(OUT, name + ".png")
    if os.path.exists(path) and not FORCE:
        return
    img.save(path)
    print("  ", name)


def mix(a, b, t):
    return tuple(int(a[i] * (1 - t) + b[i] * t) for i in range(3)) + (255,)


# ------------------------------------------------------------------ Hunde ---
DOGS = {
    #            Größe  Fell             Ohren            Bauch            Extra
    "baby":   (0.62, (236, 200, 150), (190, 140, 95),  (250, 235, 210), None),
    "child":  (0.76, (232, 190, 135), (180, 125, 80),  (250, 232, 205), None),
    "teen":   (0.88, (226, 180, 122), (170, 115, 72),  (248, 228, 200), "ear_up"),
    "sunny":  (1.00, (240, 205, 120), (205, 150, 70),  (252, 240, 210), "bandana"),
    "cozy":   (1.00, (215, 175, 140), (160, 120, 95),  (245, 225, 205), "round"),
    "rascal": (0.96, (150, 140, 135), (90, 80, 80),    (215, 205, 195), "patch"),
}


def ell(d, box, fill, outline=INK):
    x0, y0, x1, y1 = [round(v) for v in box]
    d.ellipse((x0, y0, x1, y1), fill=fill, outline=outline)


def draw_dog(pose, k, fur, ear, belly, extra):
    img = Image.new("RGBA", (48, 48), CLEAR)
    d = ImageDraw.Draw(img)
    if pose == "sick":
        fur, ear, belly = mix(fur, (150, 200, 130), 0.45), mix(ear, (110, 150, 95), 0.45), mix(belly, (190, 220, 170), 0.4)
    cx, ground = 24, 46
    bob = 1 if pose == "idle2" else 0
    head_dy = {"eat": 3, "sad": 2, "sleep": 7}.get(pose, 0) + bob
    bw = 26 * k * (1.25 if extra == "round" else 1.0)
    bh = 18 * k * (0.7 if pose == "sleep" else 1.0)

    # Schwanz
    tail_up = pose in ("happy", "idle2")
    tx = cx + bw / 2 - 2
    ty = ground - bh * (0.9 if tail_up else 0.5)
    ell(d, (tx - 2, ty - 5 * k, tx + 5 * k, ty + 2), ear)
    # Körper
    ell(d, (cx - bw / 2, ground - bh, cx + bw / 2, ground), fur)
    ell(d, (cx - bw / 4, ground - bh * 0.8, cx + bw / 4, ground - 1), belly, outline=None)
    # Pfoten
    for sx in (-1, 1):
        px = cx + sx * 6 * k
        ell(d, (px - 3 * k, ground - 4 * k, px + 3 * k, ground), belly)
    # Kopf
    hw, hh = 26 * k, 22 * k
    hy = ground - bh - 6 * k + head_dy
    if pose == "sleep":
        hy = ground - hh / 2 - 1
    ell(d, (cx - hw / 2, hy - hh / 2, cx + hw / 2, hy + hh / 2), fur)
    # Ohren
    ear_drop = 3 if pose in ("sad", "sick") else 0
    for sx in (-1, 1):
        if extra == "ear_up" and sx == 1 and pose not in ("sad", "sleep", "sick"):
            ex = cx + 9 * k
            d.polygon([(ex - 4 * k, hy - hh / 2 + 3), (ex + 4 * k, hy - hh / 2 + 3), (ex + 2 * k, hy - hh / 2 - 7 * k)],
                      fill=ear, outline=INK)
            continue
        ex0 = cx + sx * (hw / 2 + 2 * k)
        ex1 = cx + sx * (hw / 2 - 6 * k)
        ell(d, (min(ex0, ex1), hy - hh / 2 + 1 + ear_drop, max(ex0, ex1), hy + 5 * k + ear_drop), ear)
    # Extras
    if extra == "patch":
        ell(d, (cx + 1 * k, hy - 6 * k, cx + 10 * k, hy + 3 * k), ear, outline=None)
        d.line((cx - 3 * k, hy - hh / 2, cx - 1 * k, hy - hh / 2 - 3 * k), fill=INK)
        d.line((cx + 1 * k, hy - hh / 2, cx + 2 * k, hy - hh / 2 - 4 * k), fill=INK)
    if extra == "bandana" and pose != "sleep":
        by = ground - bh + 1
        d.polygon([(cx - 9 * k, by), (cx + 9 * k, by), (cx, by + 7 * k)], fill=ROSE, outline=INK)
    # Schnauze
    sy = hy + 4 * k
    ell(d, (cx - 6 * k, sy - 3 * k, cx + 6 * k, sy + 4 * k), belly, outline=None)
    d.rectangle((round(cx - 1.5 * k), round(sy - 3 * k), round(cx + 1.5 * k), round(sy - 1 * k)), fill=INK)
    # Bäckchen
    for sx in (-1, 1):
        x = round(cx + sx * 8 * k)
        d.point([(x, round(hy + 2 * k)), (x + 1, round(hy + 2 * k))], fill=BLUSH)
    # Augen
    ey = round(hy - 2 * k)
    for sx in (-1, 1):
        ex = round(cx + sx * 5 * k)
        if pose in ("happy", "eat"):
            d.line((ex - 2, ey + 1, ex, ey - 1), fill=INK)
            d.line((ex, ey - 1, ex + 2, ey + 1), fill=INK)
        elif pose == "sleep":
            d.line((ex - 2, ey, ex + 2, ey), fill=INK)
        elif pose == "sad":
            d.line((ex - 2, ey - sx, ex + 2, ey + sx), fill=INK)
            d.point((ex, ey + 1), fill=INK)
        elif pose == "sick":
            d.ellipse((ex - 2, ey - 2, ex + 2, ey + 2), outline=INK)
            d.point((ex, ey), fill=INK)
        else:
            d.rectangle((ex - 1, ey - 1, ex + 1, ey + 1), fill=INK)
            d.point((ex - 1, ey - 1), fill=WHITE)
    # Mund
    my = round(sy + 2 * k)
    if pose in ("happy", "eat"):
        ell(d, (cx - 3 * k, my - 1, cx + 3 * k, my + 4 * k), PINK)
    elif pose in ("sad", "sick"):
        d.line((cx - 2 * k, my + 1, cx, my), fill=INK)
        d.line((cx, my, cx + 2 * k, my + 1), fill=INK)
    else:
        d.point([(cx - 1, my), (cx + 1, my)], fill=INK)
    if pose == "sad":
        d.rectangle((round(cx - 5 * k), ey + 3, round(cx - 5 * k) + 1, ey + 5), fill=TEAR)
    if pose == "sick":
        d.rectangle((round(cx + hw / 2 - 2), round(hy - hh / 2 + 2), round(cx + hw / 2 - 1), round(hy - hh / 2 + 4)), fill=TEAR)
    return img


def sheet(frames):
    s = Image.new("RGBA", (48 * len(frames), 48), CLEAR)
    for i, f in enumerate(frames):
        s.paste(f, (48 * i, 0))
    return s


def make_pets():
    poses = ["idle1", "idle2", "happy", "sad", "eat", "sleep", "sick"]
    for name, (k, fur, ear, belly, extra) in DOGS.items():
        save(sheet([draw_dog(p, k, fur, ear, belly, extra) for p in poses]), "pet_" + name)
    # Ei
    frames = []
    for tilt in (0, 1):
        img = Image.new("RGBA", (48, 48), CLEAR)
        d = ImageDraw.Draw(img)
        ox = tilt
        d.ellipse((12 + ox, 10, 36 + ox, 46), fill=(250, 242, 225, 255), outline=INK)
        for (x, y, r) in ((18, 22, 3), (28, 30, 4), (21, 38, 2), (30, 18, 2)):
            d.ellipse((x + ox - r, y - r, x + ox + r, y + r), fill=(214, 170, 130, 255))
        d.point((17 + ox, 15), fill=WHITE)
        frames.append(img)
    save(sheet(frames), "pet_egg")
    # Geist / Engel
    frames = []
    for bob in (0, 2):
        img = Image.new("RGBA", (48, 48), CLEAR)
        d = ImageDraw.Draw(img)
        y = 14 + bob
        d.ellipse((16, y - 10, 32, y - 6), outline=(240, 200, 90, 255))
        d.ellipse((12, y - 4, 36, y + 18), fill=(245, 245, 255, 255), outline=INK)
        d.rectangle((12, y + 8, 36, y + 26), fill=(245, 245, 255, 255))
        d.line((12, y + 8, 12, y + 26), fill=INK); d.line((36, y + 8, 36, y + 26), fill=INK)
        for i in range(4):
            x = 12 + i * 6
            d.arc((x, y + 23, x + 6, y + 29), 0, 180, fill=INK)
        for sx in (-1, 1):
            d.ellipse((24 + sx * 14 - 4, y - 2, 24 + sx * 14 + 4, y + 12), fill=(230, 230, 245, 255), outline=INK)
        d.line((19, y + 6, 21, y + 6), fill=INK); d.line((27, y + 6, 29, y + 6), fill=INK)
        d.rectangle((23, y + 9, 25, y + 10), fill=INK)
        frames.append(img)
    save(sheet(frames), "pet_ghost")


# ---------------------------------------------------------- Symbole 16x16 ---
def icon(draw_fn):
    img = Image.new("RGBA", (16, 16), CLEAR)
    draw_fn(ImageDraw.Draw(img))
    return img


SAGE = (120, 160, 115, 255)
BROWN = (160, 110, 70, 255)
CREAM = (250, 240, 220, 255)
YELLOW = (245, 205, 90, 255)
RED = (220, 90, 100, 255)


def make_icons():
    save(icon(lambda d: (d.pieslice((1, 2, 14, 15), 0, 180, fill=ROSE, outline=INK),
                         d.ellipse((3, 5, 12, 10), fill=BROWN))), "icon_food")
    save(icon(lambda d: (d.ellipse((2, 2, 13, 13), fill=SAGE, outline=INK),
                         d.arc((2, 5, 13, 16), 200, 340, fill=CREAM), d.arc((2, -1, 13, 10), 20, 160, fill=CREAM))), "icon_play")
    save(icon(lambda d: (d.line((12, 1, 6, 9), fill=BROWN, width=2), d.polygon([(2, 9), (9, 9), (11, 14), (1, 14)], fill=YELLOW, outline=INK))), "icon_clean")
    save(icon(lambda d: (d.ellipse((3, 1, 12, 10), fill=YELLOW, outline=INK), d.rectangle((5, 10, 10, 14), fill=(170, 170, 180, 255), outline=INK))), "icon_light")
    save(icon(lambda d: (d.rounded_rectangle((1, 5, 14, 10), 2, fill=WHITE, outline=INK), d.rectangle((2, 6, 7, 9), fill=RED))), "icon_medicine")
    save(icon(lambda d: (d.rounded_rectangle((1, 1, 14, 11), 3, fill=CREAM, outline=INK), d.polygon([(4, 11), (8, 11), (3, 15)], fill=CREAM, outline=INK),
                         d.rectangle((7, 3, 8, 6), fill=RED), d.rectangle((7, 8, 8, 9), fill=RED))), "icon_discipline")
    save(icon(lambda d: (d.rectangle((2, 9, 4, 14), fill=SAGE, outline=INK), d.rectangle((7, 5, 9, 14), fill=ROSE, outline=INK), d.rectangle((12, 2, 14, 14), fill=YELLOW, outline=INK))), "icon_status")

    def gear(d):
        for a in range(0, 360, 45):
            x, y = 7.5 + 6 * math.cos(math.radians(a)), 7.5 + 6 * math.sin(math.radians(a))
            d.rectangle((round(x) - 1, round(y) - 1, round(x) + 1, round(y) + 1), fill=(150, 150, 165, 255))
        d.ellipse((3, 3, 12, 12), fill=(170, 170, 185, 255), outline=INK)
        d.ellipse((6, 6, 9, 9), fill=CREAM, outline=INK)
    save(icon(gear), "icon_menu")


def heart(d, fill):
    d.polygon([(1, 5), (4, 2), (7, 4), (8, 4), (11, 2), (14, 5), (14, 7), (8, 14), (7, 14), (1, 7)], fill=fill, outline=INK)


def make_emotes():
    save(icon(lambda d: heart(d, PINK)), "emo_heart")
    save(icon(lambda d: heart(d, (235, 225, 225, 255))), "emo_heart_empty")
    save(icon(lambda d: (d.ellipse((1, 3, 14, 13), fill=(170, 215, 150, 255), outline=INK), d.line((4, 6, 6, 8), fill=INK), d.line((6, 6, 4, 8), fill=INK),
                         d.line((9, 6, 11, 8), fill=INK), d.line((11, 6, 9, 8), fill=INK), d.line((5, 11, 10, 11), fill=INK))), "emo_sick")

    def zzz(d):
        for (x, y, s) in ((1, 9, 5), (7, 4, 4), (11, 0, 3)):
            d.line((x, y, x + s, y), fill=(110, 120, 200, 255)); d.line((x + s, y, x, y + s), fill=(110, 120, 200, 255)); d.line((x, y + s, x + s, y + s), fill=(110, 120, 200, 255))
    save(icon(zzz), "emo_zzz")
    save(icon(lambda d: (d.line((3, 3, 6, 6), fill=RED, width=2), d.line((12, 3, 9, 6), fill=RED, width=2), d.line((3, 12, 6, 9), fill=RED, width=2), d.line((12, 12, 9, 9), fill=RED, width=2))), "emo_angry")
    save(icon(lambda d: (d.ellipse((2, 10, 7, 14), fill=INK), d.line((6, 2, 6, 12), fill=INK, width=2), d.line((6, 2, 12, 4), fill=INK, width=2))), "emo_note")
    save(icon(lambda d: (d.ellipse((1, 1, 14, 14), fill=YELLOW, outline=INK), d.rectangle((7, 3, 8, 9), fill=INK), d.rectangle((7, 11, 8, 12), fill=INK))), "emo_attention")
    save(icon(lambda d: (d.polygon([(8, 0), (10, 6), (16, 8), (10, 10), (8, 16), (6, 10), (0, 8), (6, 6)], fill=YELLOW, outline=INK))), "emo_sparkle")


def make_items():
    save(icon(lambda d: (d.pieslice((1, 3, 14, 15), 0, 180, fill=(120, 150, 200, 255), outline=INK), d.ellipse((3, 6, 12, 11), fill=BROWN, outline=INK))), "item_meal")
    save(icon(lambda d: (d.rectangle((4, 6, 11, 9), fill=CREAM, outline=INK), d.ellipse((1, 3, 5, 7), fill=CREAM, outline=INK), d.ellipse((1, 8, 5, 12), fill=CREAM, outline=INK),
                         d.ellipse((10, 3, 14, 7), fill=CREAM, outline=INK), d.ellipse((10, 8, 14, 12), fill=CREAM, outline=INK))), "item_snack")
    save(icon(lambda d: (d.ellipse((2, 10, 13, 15), fill=(130, 90, 60, 255), outline=INK), d.ellipse((4, 6, 11, 11), fill=(140, 98, 66, 255), outline=INK),
                         d.ellipse((6, 2, 10, 7), fill=(150, 105, 70, 255), outline=INK))), "item_poop")
    save(icon(lambda d: (d.rounded_rectangle((4, 4, 11, 15), 2, fill=(230, 150, 90, 255), outline=INK), d.rectangle((5, 1, 10, 4), fill=WHITE, outline=INK), d.rectangle((5, 8, 10, 11), fill=WHITE))), "item_medicine")


# ------------------------------------------------------- Hintergrund 120x120 -
def make_bg(night):
    img = Image.new("RGBA", (120, 120))
    d = ImageDraw.Draw(img)
    wall = (60, 64, 100, 255) if night else (246, 236, 220, 255)
    wain = (50, 72, 80, 255) if night else (185, 205, 175, 255)
    floor = (70, 58, 70, 255) if night else (222, 196, 160, 255)
    plank = (60, 50, 62, 255) if night else (205, 178, 142, 255)
    d.rectangle((0, 0, 119, 119), fill=wall)
    for x in range(0, 120, 12):  # dezente Tapete
        for y in range(4, 70, 12):
            d.point((x + (6 if (y // 12) % 2 else 0), y), fill=(70, 75, 112, 255) if night else (236, 220, 205, 255))
    d.rectangle((0, 70, 119, 99), fill=wain)
    d.line((0, 70, 119, 70), fill=INK)
    d.rectangle((0, 100, 119, 119), fill=floor)
    d.line((0, 100, 119, 100), fill=INK)
    for y in (106, 113):
        d.line((0, y, 119, y), fill=plank)
    # Fenster
    sky = (30, 34, 70, 255) if night else (190, 220, 240, 255)
    d.rectangle((14, 14, 46, 50), fill=sky, outline=INK)
    d.line((30, 14, 30, 50), fill=INK); d.line((14, 32, 46, 32), fill=INK)
    if night:
        d.ellipse((34, 18, 42, 26), fill=(250, 240, 190, 255))
        for (x, y) in ((18, 20), (24, 38), (40, 42), (20, 46)):
            d.point((x, y), fill=WHITE)
    else:
        d.ellipse((16, 36, 26, 42), fill=WHITE); d.ellipse((22, 34, 30, 41), fill=WHITE)
    # Bild an der Wand
    d.rectangle((80, 22, 100, 40), fill=(230, 170, 170, 255) if not night else (100, 80, 100, 255), outline=INK)
    d.polygon([(84, 36), (90, 28), (96, 36)], fill=(170, 200, 160, 255) if not night else (70, 90, 80, 255))
    # Pflanze
    d.rectangle((104, 86, 113, 99), fill=(200, 140, 110, 255) if not night else (90, 70, 70, 255), outline=INK)
    for (x0, y0, x1, y1) in ((102, 74, 108, 88), (107, 70, 113, 87), (110, 78, 117, 89)):
        d.ellipse((x0, y0, x1, y1), fill=(130, 170, 120, 255) if not night else (60, 85, 70, 255), outline=INK)
    return img


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    print("Platzhalter:")
    make_pets(); make_icons(); make_emotes(); make_items()
    save(make_bg(False), "bg_room_day")
    save(make_bg(True), "bg_room_night")
    print("fertig.")
