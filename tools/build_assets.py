#!/usr/bin/env python3
"""
build_assets.py – wandelt die PNG-Grafiken aus assets/sprites/ in C-Code um.

    python3 tools/build_assets.py           # erzeugt firmware/pfotchi/sprites.h
    python3 tools/build_assets.py --font    # erzeugt zusätzlich firmware/pfotchi/font.h

Benötigt: Python 3 + Pillow  (pip install pillow)

Grafiken dürfen GRÖSSER sein als gefordert (z. B. direkt aus der Bild-KI).
Dann wird jedes Bild/Einzelbild auf die Zielgröße verkleinert. Am schönsten wird es
aber, wenn du die Bilder vorher in einem Pixel-Editor (Piskel, LibreSprite, Aseprite)
auf die exakte Größe bringst.

Transparenz: echter Alpha-Kanal ODER reines Magenta (#FF00FF) als Hintergrund.
Farben: werden automatisch auf die 4 Grautöne aus docs/STIL.md umgerechnet.
"""
import argparse
import os
import sys

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError:
    sys.exit("Bitte zuerst Pillow installieren:  pip install pillow")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPRITES = os.path.join(ROOT, "assets", "sprites")
OUT_DIR = os.path.join(ROOT, "firmware", "pfotchi")

PET_FRAMES = ["idle1", "idle2", "happy", "sad", "eat", "sleep", "sick"]

# Name -> (Breite, Höhe, Anzahl Einzelbilder nebeneinander)
MANIFEST = {
    # Hunde-Sets: 7 Posen nebeneinander, je 48x48
    "pet_egg":    (48, 48, 2),
    "pet_baby":   (48, 48, 7),
    "pet_child":  (48, 48, 7),
    "pet_teen":   (48, 48, 7),
    "pet_sunny":  (48, 48, 7),
    "pet_cozy":   (48, 48, 7),
    "pet_rascal": (48, 48, 7),
    "pet_ghost":  (48, 48, 2),
    # Menü-Symbole
    "icon_food": (16, 16, 1), "icon_play": (16, 16, 1), "icon_clean": (16, 16, 1),
    "icon_light": (16, 16, 1), "icon_medicine": (16, 16, 1), "icon_discipline": (16, 16, 1),
    "icon_status": (16, 16, 1), "icon_menu": (16, 16, 1),
    # Gefühls-Blasen
    "emo_heart": (16, 16, 1), "emo_heart_empty": (16, 16, 1), "emo_sick": (16, 16, 1),
    "emo_zzz": (16, 16, 1), "emo_angry": (16, 16, 1), "emo_note": (16, 16, 1),
    "emo_attention": (16, 16, 1), "emo_sparkle": (16, 16, 1),
    # Gegenstände
    "item_meal": (16, 16, 1), "item_snack": (16, 16, 1), "item_poop": (16, 16, 1),
    "item_medicine": (16, 16, 1),
    # Hintergründe
    "bg_room_day": (120, 120, 1), "bg_room_night": (120, 120, 1),
}

KEY = 0xF81F  # Transparenzfarbe (Magenta) im Code


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def fit(img, w, h):
    """Verkleinert img (RGBA) so, dass es in w x h passt, zentriert, unten bündig."""
    if img.size == (w, h):
        return img
    bbox = img.getbbox() or (0, 0, img.width, img.height)
    img = img.crop(bbox)
    scale = min(w / img.width, h / img.height)
    nw, nh = max(1, round(img.width * scale)), max(1, round(img.height * scale))
    img = img.resize((nw, nh), Image.BOX)
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    out.paste(img, ((w - nw) // 2, h - nh), img)
    return out


def magenta_to_alpha(img):
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if r > 240 and g < 16 and b > 240:
                px[x, y] = (0, 0, 0, 0)
    return img


def load_frames(name, w, h, n):
    # Variante 1: jede Pose als eigene Datei, z. B. pet_baby_happy.png (hat Vorrang)
    if n > 1:
        paths = [os.path.join(SPRITES, f"{name}_{p}.png") for p in PET_FRAMES[:n]]
        if all(os.path.exists(p) for p in paths):
            return [fit(magenta_to_alpha(Image.open(p).convert("RGBA")), w, h) for p in paths]
        if any(os.path.exists(p) for p in paths):
            print(f"  {name}: Einzelbilder unvollständig, es fehlen:",
                  ", ".join(os.path.basename(p) for p in paths if not os.path.exists(p)))
    # Variante 2: ein Streifen mit allen Posen nebeneinander (name.png)
    path = os.path.join(SPRITES, name + ".png")
    if not os.path.exists(path):
        return None
    img = Image.open(path).convert("RGBA")
    # Magenta als transparent behandeln
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if r > 240 and g < 16 and b > 240:
                px[x, y] = (0, 0, 0, 0)
    fw = img.width / n
    frames = []
    for i in range(n):
        f = img.crop((round(i * fw), 0, round((i + 1) * fw), img.height))
        frames.append(fit(f, w, h))
    return frames


# Palette laut docs/STIL.md: jedes Pixel wird auf den nächsten dieser 4 Grautöne gesetzt.
# So passen auch bunte oder weich gezeichnete KI-Bilder automatisch zum Stil.
PALETTE = [(26, 26, 26), (90, 90, 90), (180, 180, 180), (244, 244, 238)]


def to_palette(r, g, b):
    lum = 0.3 * r + 0.59 * g + 0.11 * b
    return min(PALETTE, key=lambda c: abs(c[0] - lum))


def frame_to_array(img):
    vals = []
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = img.getpixel((x, y))
            if a < 128:
                vals.append(KEY)
            else:
                r, g, b = to_palette(r, g, b)
                v = rgb565(r, g, b)
                vals.append(KEY - 1 if v == KEY else v)
    return vals


def build_sprites():
    lines = [
        "// AUTOMATISCH ERZEUGT von tools/build_assets.py – nicht von Hand ändern!",
        "#pragma once",
        '#include "canvas.h"',
        "",
        "namespace pf {",
        "",
    ]
    table = {}
    missing = []
    for name, (w, h, n) in MANIFEST.items():
        frames = load_frames(name, w, h, n)
        if frames is None:
            missing.append(name)
            table[name] = [None] * n
            continue
        table[name] = []
        for i, f in enumerate(frames):
            ident = f"{name}_{i}"
            vals = frame_to_array(f)
            lines.append(f"static const uint16_t {ident}_px[{len(vals)}] PF_PROGMEM = {{")
            for k in range(0, len(vals), 16):
                lines.append("  " + ", ".join(f"0x{v:04X}" for v in vals[k:k + 16]) + ",")
            lines.append("};")
            lines.append(f"static const Sprite {ident} = {{{w}, {h}, {ident}_px}};")
            table[name].append(ident)
        lines.append("")

    def ref(ident):
        return f"&{ident}" if ident else "nullptr"

    # Hunde-Tabelle [Form][Pose]
    pet_order = ["pet_egg", "pet_baby", "pet_child", "pet_teen", "pet_sunny", "pet_cozy", "pet_rascal", "pet_ghost"]
    lines.append(f"constexpr int PET_FRAME_COUNT = {len(PET_FRAMES)};")
    lines.append("// Reihenfolge der Posen: " + ", ".join(PET_FRAMES))
    lines.append("static const Sprite *const PET_SPRITES[8][PET_FRAME_COUNT] = {")
    for p in pet_order:
        ids = table[p] + [None] * (len(PET_FRAMES) - len(table[p]))
        lines.append("  {" + ", ".join(ref(i) for i in ids) + "},  // " + p)
    lines.append("};")
    lines.append("")
    for name, (w, h, n) in MANIFEST.items():
        if n == 1:
            lines.append(f"static const Sprite *const SPR_{name.upper()} = {ref(table[name][0])};")
    lines.append("")
    lines.append("}  // namespace pf")
    out = os.path.join(OUT_DIR, "sprites.h")
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("\n".join(lines) + "\n")
    print(f"sprites.h geschrieben ({os.path.getsize(out) // 1024} KB Quelltext)")
    if missing:
        print("Fehlende Grafiken (werden als leer behandelt):", ", ".join(missing))


# ---------------------------------------------------------------- Schrift ---
EXTRA_CHARS = "ÄÖÜäöüß"


def build_font():
    ttf = os.path.join(ROOT, "tools", "fonts", "Silkscreen-Regular.ttf")
    font = ImageFont.truetype(ttf, 8)
    chars = [chr(c) for c in range(32, 127)] + list(EXTRA_CHARS)
    glyphs = []
    for ch in chars:
        im = Image.new("1", (16, 12), 0)
        d = ImageDraw.Draw(im)
        d.fontmode = "1"
        d.text((0, 0), ch, font=font, fill=1)
        adv = round(font.getlength(ch))
        rows = []
        for y in range(2, 10):  # Zeilen 2..9 enthalten Umlautpunkte + Buchstabe
            bits = 0
            for x in range(8):
                if im.getpixel((x, y)):
                    bits |= 0x80 >> x
            rows.append(bits)
        if ch == " ":
            adv = 3
        glyphs.append((ch, max(1, adv), rows))
    lines = [
        "// AUTOMATISCH ERZEUGT von tools/build_assets.py --font",
        "// Schrift: Silkscreen von Jason Kottke, SIL Open Font License 1.1 (siehe tools/fonts/)",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "namespace pf {",
        "constexpr int FONT_HEIGHT = 8;",
        f"constexpr int FONT_GLYPHS = {len(glyphs)};",
        "// je Zeichen: Breite, dann 8 Zeilen (Bit 7 = linkes Pixel)",
        "static const uint8_t FONT_DATA[FONT_GLYPHS][9] = {",
    ]
    for ch, adv, rows in glyphs:
        label = "space" if ch == " " else ("backslash" if ch == "\\" else ch)
        lines.append("  {" + f"{adv}, " + ", ".join(f"0x{r:02X}" for r in rows) + "},  // " + label)
    lines += ["};", "}  // namespace pf", ""]
    out = os.path.join(OUT_DIR, "font.h")
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("\n".join(lines))
    print("font.h geschrieben")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--font", action="store_true", help="auch font.h neu erzeugen")
    a = ap.parse_args()
    if a.font:
        build_font()
    build_sprites()
