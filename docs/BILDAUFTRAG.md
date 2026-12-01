# Bildauftrag für die Bild-KI – Pfotchi

Pfotchi läuft schon jetzt mit selbst gemalten Platzhaltern. Für das richtige Aussehen brauchst du **30 Grafiken**. Die Hunde bestehen aus mehreren Posen, insgesamt sind es 46 Einzelbilder vom Hund.

| Gruppe | Anzahl | Größe (Pixel) | Wo im Spiel |
|---|---|---|---|
| Hunde-Sets (Posen) | 8 Sets, zusammen 46 Posen | 48 × 48 je Pose | Mitte des Bildschirms |
| Menü-Symbole | 8 | 16 × 16 | linke und rechte Seitenspalte |
| Gefühls-Symbole | 8 | 16 × 16 | Blase neben dem Hund |
| Gegenstände | 4 | 16 × 16 | Napf, Knochen, Häufchen, Medizin |
| Hintergründe | 2 | 120 × 120 | das Zimmer (Tag und Nacht) |

**Stil:** Schwarz-Weiß wie ein klassisches LCD-Taschenhaustier, dazu etwas Grau. Keine Farben. Alle Regeln stehen in der **[Stil-Richtlinie](STIL.md)**. Die Hunde sollen besonders niedlich sein und das 48×48-Bild fast komplett ausfüllen, damit sie groß wirken.

**Bildschirm quer:** 320 × 240 Pixel. Links und rechts je eine Spalte mit 4 Symbolen, dazwischen das Zimmer (240 × 240).

Im Spiel wird alles **2-fach vergrößert**. Ein 48er-Hund ist also 96 Pixel groß, ein Hintergrund füllt 240 × 240.

---

## 1. So gehst du vor

1. **Stil-Vorgabe immer mitgeben.** Den Block unten (Abschnitt 2) kopierst du vor jeden Prompt. So sehen alle Bilder einheitlich aus.
2. **Referenzbild mitgeben.** Gib der Bild-KI einen Platzhalter aus `assets/sprites/` mit (z. B. `pet_sunny.png`, vergrößert) und schreibe „same character and style as reference“. So bleibt es erkennbar derselbe Hund.
3. **Prompts auf Englisch.** Die meisten Bild-KIs liefern damit genauere Ergebnisse. Deshalb sind die Prompts unten englisch, die Erklärungen deutsch.
4. **Auf Pixelgröße bringen.** Bild-KIs liefern meist große Bilder (z. B. 1024 × 1024), bei denen die „Pixel“ nicht exakt auf einem Raster liegen. Am schönsten wird es so:
   - Bild in **Piskel** (kostenlos, im Browser), **LibreSprite** oder **Aseprite** öffnen.
   - Auf die Zielgröße verkleinern (z. B. 48 × 48), mit der Einstellung **„Nearest Neighbor“**.
   - Kurz nachputzen: einzelne Störpixel entfernen, Umriss schließen.

   Faule Variante: Das große KI-Bild direkt ablegen. Das Konvertierskript verkleinert es automatisch, das Ergebnis wird aber etwas matschiger.
5. **Hintergrund durchsichtig.** Entweder echtes PNG mit Transparenz oder reines Magenta `#FF00FF` als Hintergrund. Magenta wird automatisch durchsichtig. Ausnahme sind die Zimmer-Hintergründe: die sind komplett gefüllt.
6. **Ablegen** in `assets/sprites/` unter dem Dateinamen aus den Tabellen. Dann ausführen:
   ```
   python3 tools/build_assets.py
   ```
   und neu aufs Board spielen. Mit `cd sim && make preview` siehst du das Ergebnis vorher am PC.

### Hunde: ein Streifen oder Einzelbilder

Für jeden Hund gibt es zwei Möglichkeiten:

- **Einzelbilder** (für die KI am einfachsten): `pet_baby_idle1.png`, `pet_baby_idle2.png`, `pet_baby_happy.png`, …
  Sobald alle 7 Posen eines Hundes da sind, werden sie benutzt.
- **Ein Streifen**: `pet_baby.png` mit allen Posen nebeneinander in fester Reihenfolge (7 × 48 = 336 × 48 Pixel).

Reihenfolge und Dateiendungen der Posen:

| # | Endung | Pose | Wann im Spiel |
|---|---|---|---|
| 1 | `_idle1` | sitzt, neutral, wach | Normalzustand |
| 2 | `_idle2` | wie 1, aber leicht „eingeatmet“: Kopf 1 px tiefer, Schwanz anders | Wechsel mit 1, wirkt lebendig |
| 3 | `_happy` | Augen zu (^ ^), Maul offen, Zunge, Schwanz hoch | nach Füttern, Spielen, Gewinnen |
| 4 | `_sad` | Ohren hängen, feuchte Augen, kleine Träne | hat Hunger, ist traurig, wurde geschimpft |
| 5 | `_eat` | Kopf leicht gesenkt, Maul offen, kaut | Fressen-Animation |
| 6 | `_sleep` | liegt zusammengerollt, Augen zu | nachts |
| 7 | `_sick` | grau schattiertes Gesicht, Spiralaugen, Schweißtropfen | krank |

Ei und Geist haben nur die Posen 1 und 2.

---

## 2. Stil-Vorgabe (vor jeden Prompt kopieren)

```
Pixel art sprite in the style of a 1990s monochrome LCD virtual pet toy: black pixels on a pale background,
bold closed 1-pixel black outline, white fill, very few interior lines. Mostly pure black and white, with only
a little grey as accent (light grey #B4B4B4 and dark grey #5A5A5A for soft shading, cheeks or spots, at most a
quarter of the sprite). Strictly no colors, no gradients, no anti-aliasing, no blur, no text, no watermark.
Small checkerboard dithering allowed. Round, soft, simple shapes, extremely cute. Original character, not a copy
of any existing mascot. Single subject centered, whole body visible, plain solid magenta (#FF00FF) background
(technical transparency key, not part of the artwork).
```

**Der Hund (immer gleich beschreiben):**

```
The character "Pfotchi": a small fluffy white dog drawn with very chunky pixels (24x24 pixel grid, each pixel
doubled). Wide round head, upright ears with folded-over tips pointing outwards and dark grey inner ears,
round solid black eyes with one white highlight pixel, wide apart, a small nose and a tiny "人" shaped mouth,
two light grey cheek pixels, a small body with short stubby legs and a big bushy tail curling up on the left
behind the body. Front view. The character fills the whole canvas, feet on the bottom row.
```

> **Blickrichtung:** Alle Hunde schauen leicht nach **rechts**. Läuft der Hund nach links, spiegelt das Spiel ihn automatisch.

---

## 3. Hunde-Sets (48 × 48 je Pose)

Pro Hund erzeugst du am besten jede Pose einzeln. Dazu ersetzt du `<POSE>` durch eine Zeile aus dieser Liste:

```
idle1:  sitting upright, calm neutral expression, eyes open
idle2:  same as sitting neutral, but head slightly lower as if breathing in, tail on the other side
happy:  sitting, eyes closed in happy arcs (^ ^), mouth open with little light grey tongue, tail raised and wagging
sad:    sitting, ears drooping down, eyes watery with one small tear, mouth turned down
eat:    head lowered towards the ground, mouth open, chewing, eyes closed happily
sleep:  lying curled up on the floor, eyes closed, peaceful, small and round
sick:   sitting, face shaded light grey, dizzy spiral eyes, a white sweat drop, wobbly mouth
```

### 3.1 Welpe – `pet_baby`
Die erste Form nach dem Schlüpfen. Klein, fast nur Kopf.
```
[STIL] [HUND] Baby puppy version: very small, head almost as big as the body, white fur with light grey
ears, extra big eyes, tiny paws. Pose: <POSE>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.2 Junghund – `pet_child`
Etwas größer, neugierig, erste Fellflecken.
```
[STIL] [HUND] Young dog version: a bit bigger than a puppy, white fur with light grey patches on ears and back,
curious lively expression. Pose: <POSE>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.3 Halbstarker – `pet_teen`
Teenager: schlaksiger, ein Ohr steht frech hoch.
```
[STIL] [HUND] Teenage dog version: slightly lanky, longer legs, mid-grey fur, one ear standing up cheekily while
the other flops down, a confident little grin. Pose: <POSE>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.4 Erwachsen „Sonnenschein“ – `pet_sunny`
Die beste Form, nur bei sehr guter Pflege und Erziehung.
```
[STIL] [HUND] Adult dog, best-cared-for version: fluffy white-and-light-grey fur that shines, a dark grey bandana around the
neck, proud and joyful posture, sparkling eyes. Pose: <POSE>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.5 Erwachsen „Gemütlich“ – `pet_cozy`
Die mittlere Form: rund, gemütlich, liebenswert.
```
[STIL] [HUND] Adult dog, cozy version: round and chubby, soft light grey fur, wearing a small
dark grey knitted sweater, gentle sleepy half-closed eyes, very huggable. Pose: <POSE>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.6 Erwachsen „Strolch“ – `pet_rascal`
Die Form bei wenig Pflege oder Erziehung. Zerzaust, aber trotzdem süß.
```
[STIL] [HUND] Adult dog, scruffy rascal version: messy dark grey fur with a wild tuft on the head, a black patch
around one eye, one slightly tattered ear, mischievous but still cute expression. Pose: <POSE>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.7 Ei – `pet_egg` (2 Posen: `_idle1`, `_idle2`)
```
[STIL] A cute egg, white shell with light grey spots and a tiny paw print on the front, standing upright.
Pose: <idle1: standing still | idle2: slightly tilted to the right as if wobbling>. Sprite size 48x48 pixels, dog fills the whole frame.
```

### 3.8 Hundehimmel – `pet_ghost` (2 Posen: `_idle1`, `_idle2`)
Nach dem Tod. Bitte tröstlich, nicht gruselig.
```
[STIL] A gentle, friendly ghost version of the little dog: soft white translucent-looking body with floppy ears,
closed peaceful eyes, a white halo with black outline above the head and two tiny white wings, floating. Comforting, not spooky.
Pose: <idle1: floating | idle2: floating a little higher>. Sprite size 48x48 pixels, dog fills the whole frame.
```

---

## 4. Menü-Symbole (16 × 16)

Die Symbole müssen auch winzig klar erkennbar sein. Dicke Formen, wenig Details.

```
[STIL] Tiny 16x16 pixel icon, grayscale only, bold simple shape, readable at small size: <MOTIV>
```

| Datei | Motiv (für `<MOTIV>`) | Funktion |
|---|---|---|
| `icon_food.png` | `a dog food bowl filled with kibble, light grey bowl` | Füttern |
| `icon_play.png` | `a mid-grey tennis ball with white curved lines` | Spielen |
| `icon_clean.png` | `a small broom with white bristles` | Putzen |
| `icon_light.png` | `a white light bulb with black outline` | Licht an/aus |
| `icon_medicine.png` | `a dark grey and white medicine capsule` | Medizin |
| `icon_discipline.png` | `a white speech bubble with a black exclamation mark` | Erziehen |
| `icon_status.png` | `three vertical bars like a bar chart in dark grey, mid grey and light grey` | Status |
| `icon_menu.png` | `a dark grey cog wheel` | Menü |

---

## 5. Gefühls-Symbole (16 × 16)

Erscheinen in einer Blase neben dem Kopf des Hundes.

| Datei | Motiv | Wann |
|---|---|---|
| `emo_heart.png` | `a full black heart with a white highlight` | glücklich, Status „voll“ |
| `emo_heart_empty.png` | `an empty heart, only outline with white fill` | Status „leer“ |
| `emo_sick.png` | `a small light grey face with x eyes, feeling sick` | krank |
| `emo_zzz.png` | `three dark grey letters Z getting smaller, sleeping symbol` | schläft |
| `emo_angry.png` | `a black anger vein symbol (four curved lines)` | wird geschimpft |
| `emo_note.png` | `a single black music note` | will Aufmerksamkeit (Erziehungs-Test) |
| `emo_attention.png` | `a white circle with black outline and black exclamation mark` | Ruf: braucht dich |
| `emo_sparkle.png` | `a white four-pointed sparkle star with black outline` | Freude, Entwicklung |

---

## 6. Gegenstände (16 × 16)

| Datei | Motiv |
|---|---|
| `item_meal.png` | `a dark grey dog bowl full of kibble, side view` |
| `item_snack.png` | `a white dog bone treat` |
| `item_poop.png` | `a cute cartoon poop swirl, dark grey, with tiny white highlight` |
| `item_medicine.png` | `a small dark grey medicine bottle with white label` |

---

## 7. Hintergründe (120 × 120, komplett gefüllt, ohne Magenta)

**Wichtig für den Aufbau:**
- Der **Boden** beginnt ungefähr bei **Höhe 100 von 120**. Darauf steht der Hund.
- Die **Mitte und die untere Hälfte** frei lassen, dort läuft der Hund herum. Möbel nur an den Rand.
- **Oben links** (ca. 40 × 12 Pixel) ruhig halten, dort steht die Uhrzeit.
- **Oben rechts** ruhig halten, dort blinkt das Ruf-Symbol.
- Das Zimmer sitzt im Querformat **in der Mitte**. Links und rechts davon sind die Symbol-Spalten, der Hintergrund bleibt also quadratisch.

### `bg_room_day.png`
```
Pixel art background, 120x120 pixels, side view of a cozy small room for a virtual pet game.
Light grey wallpaper with a subtle dotted pattern, mid-grey wainscoting on the lower wall, light grey wooden floor
starting at the bottom sixth of the image. A small window with a white cloud on the upper left side,
a small framed picture on the upper right, a potted plant in the bottom right corner. Keep the center and the
floor area empty. Grayscale only (black, dark grey, light grey, white), no colors, 1-pixel black outlines,
flat shading, no gradients, no anti-aliasing, no text.
```

### `bg_room_night.png`
```
The exact same room as the reference image, but at night with the lights off: very dark grey and black tones,
window shows a black sky with a white moon and a few stars, everything darker and calm. Same layout,
same size 120x120 pixels, grayscale only, pixel art, no gradients, no anti-aliasing.
```
(Das Tag-Bild als Referenz mitgeben.)

---

## 8. Checkliste

- [ ] Platzhalter-Hund als Referenzbild mitgegeben
- [ ] `pet_baby` (7) · `pet_child` (7) · `pet_teen` (7)
- [ ] `pet_sunny` (7) · `pet_cozy` (7) · `pet_rascal` (7)
- [ ] `pet_egg` (2) · `pet_ghost` (2)
- [ ] 8 Menü-Symbole
- [ ] 8 Gefühls-Symbole
- [ ] 4 Gegenstände
- [ ] 2 Hintergründe
- [ ] `python3 tools/build_assets.py` ausgeführt, Vorschau mit `make preview` geprüft

**Tipp:** Du musst nicht alles auf einmal tauschen. Jede Datei, die du ablegst, ersetzt genau ihren Platzhalter.
