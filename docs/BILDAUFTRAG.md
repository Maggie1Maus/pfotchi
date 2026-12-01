# Bildauftrag für die Bild-KI – Pfotchi

Pfotchi läuft schon jetzt mit selbst gemalten Platzhaltern. Für das richtige Aussehen brauchst du **30 Grafiken**. Die Hunde bestehen aus mehreren Posen, insgesamt sind es 46 Einzelbilder vom Hund.

| Gruppe | Anzahl | Größe (Pixel) | Wo im Spiel |
|---|---|---|---|
| Hunde-Sets (Posen) | 8 Sets, zusammen 46 Posen | 48 × 48 je Pose | Mitte des Bildschirms |
| Menü-Symbole | 8 | 16 × 16 | obere und untere Leiste |
| Gefühls-Symbole | 8 | 16 × 16 | Blase neben dem Hund |
| Gegenstände | 4 | 16 × 16 | Napf, Knochen, Häufchen, Medizin |
| Hintergründe | 2 | 120 × 120 | das Zimmer (Tag und Nacht) |

Im Spiel wird alles **2-fach vergrößert**. Ein 48er-Hund ist also 96 Pixel groß, ein Hintergrund füllt 240 × 240.

---

## 1. So gehst du vor

1. **Stil-Vorgabe immer mitgeben.** Den Block unten (Abschnitt 2) kopierst du vor jeden Prompt. So sehen alle Bilder einheitlich aus.
2. **Mit dem Welpen anfangen.** Wenn er dir gefällt, nimm ihn als **Referenzbild** für alle weiteren Hunde („same character as reference“). So bleibt es erkennbar derselbe Hund.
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
| 7 | `_sick` | grünliches Gesicht, Spiralaugen, Schweißtropfen | krank |

Ei und Geist haben nur die Posen 1 und 2.

---

## 2. Stil-Vorgabe (vor jeden Prompt kopieren)

```
Pixel art sprite in the style of a modern retro handheld game. Clean 1-pixel outline in dark aubergine (#3B3045).
Soft pastel palette: cream, sage green, dusty rose, warm caramel and brown tones. Flat shading with at most
2 shades per color, no gradients, no anti-aliasing, no blur, no text, no watermark. Cute, cozy, slightly chibi
proportions. Single subject centered, whole body visible, plain solid magenta (#FF00FF) background.
```

**Der Hund (immer gleich beschreiben):**

```
The character "Pfotchi": a small round fluffy dog with big floppy ears, big shiny dark eyes, a tiny black nose,
soft pink cheeks, short stubby legs and a small curled tail. Seen in 3/4 view, body facing slightly to the right.
```

> **Blickrichtung:** Alle Hunde schauen leicht nach **rechts**. Läuft der Hund nach links, spiegelt das Spiel ihn automatisch.

---

## 3. Hunde-Sets (48 × 48 je Pose)

Pro Hund erzeugst du am besten jede Pose einzeln. Dazu ersetzt du `<POSE>` durch eine Zeile aus dieser Liste:

```
idle1:  sitting upright, calm neutral expression, eyes open
idle2:  same as sitting neutral, but head slightly lower as if breathing in, tail on the other side
happy:  sitting, eyes closed in happy arcs (^ ^), mouth open with little pink tongue, tail raised and wagging
sad:    sitting, ears drooping down, eyes watery with one small tear, mouth turned down
eat:    head lowered towards the ground, mouth open, chewing, eyes closed happily
sleep:  lying curled up on the floor, eyes closed, peaceful, small and round
sick:   sitting, face tinted pale green, dizzy spiral eyes, a blue sweat drop, wobbly mouth
```

### 3.1 Welpe – `pet_baby`
Die erste Form nach dem Schlüpfen. Klein, fast nur Kopf.
```
[STIL] [HUND] Baby puppy version: very small, head almost as big as the body, cream colored fur with light
caramel ears, extra big eyes, tiny paws. Pose: <POSE>. Sprite size 48x48 pixels.
```

### 3.2 Junghund – `pet_child`
Etwas größer, neugierig, erste Farbflecken.
```
[STIL] [HUND] Young dog version: a bit bigger than a puppy, cream fur with caramel patches on ears and back,
curious lively expression. Pose: <POSE>. Sprite size 48x48 pixels.
```

### 3.3 Halbstarker – `pet_teen`
Teenager: schlaksiger, ein Ohr steht frech hoch.
```
[STIL] [HUND] Teenage dog version: slightly lanky, longer legs, caramel fur, one ear standing up cheekily while
the other flops down, a confident little grin. Pose: <POSE>. Sprite size 48x48 pixels.
```

### 3.4 Erwachsen „Sonnenschein“ – `pet_sunny`
Die beste Form, nur bei sehr guter Pflege und Erziehung.
```
[STIL] [HUND] Adult dog, best-cared-for version: fluffy golden fur that shines, a dusty rose bandana around the
neck, proud and joyful posture, sparkling eyes. Pose: <POSE>. Sprite size 48x48 pixels.
```

### 3.5 Erwachsen „Gemütlich“ – `pet_cozy`
Die mittlere Form: rund, gemütlich, liebenswert.
```
[STIL] [HUND] Adult dog, cozy version: round and chubby, soft beige and light brown fur, wearing a small
sage green knitted sweater, gentle sleepy half-closed eyes, very huggable. Pose: <POSE>. Sprite size 48x48 pixels.
```

### 3.6 Erwachsen „Strolch“ – `pet_rascal`
Die Form bei wenig Pflege oder Erziehung. Zerzaust, aber trotzdem süß.
```
[STIL] [HUND] Adult dog, scruffy rascal version: messy grey-brown fur with a wild tuft on the head, a dark patch
around one eye, one slightly tattered ear, mischievous but still cute expression. Pose: <POSE>. Sprite size 48x48 pixels.
```

### 3.7 Ei – `pet_egg` (2 Posen: `_idle1`, `_idle2`)
```
[STIL] A cute egg, cream colored shell with soft caramel spots and a tiny paw print on the front, standing upright.
Pose: <idle1: standing still | idle2: slightly tilted to the right as if wobbling>. Sprite size 48x48 pixels.
```

### 3.8 Hundehimmel – `pet_ghost` (2 Posen: `_idle1`, `_idle2`)
Nach dem Tod. Bitte tröstlich, nicht gruselig.
```
[STIL] A gentle, friendly ghost version of the little dog: soft white translucent-looking body with floppy ears,
closed peaceful eyes, a golden halo above the head and two tiny white wings, floating. Comforting, not spooky.
Pose: <idle1: floating | idle2: floating a little higher>. Sprite size 48x48 pixels.
```

---

## 4. Menü-Symbole (16 × 16)

Die Symbole müssen auch winzig klar erkennbar sein. Dicke Formen, wenig Details.

```
[STIL] Tiny 16x16 pixel icon, bold simple shape, readable at small size: <MOTIV>
```

| Datei | Motiv (für `<MOTIV>`) | Funktion |
|---|---|---|
| `icon_food.png` | `a dog food bowl filled with kibble, dusty rose bowl` | Füttern |
| `icon_play.png` | `a sage green tennis ball` | Spielen |
| `icon_clean.png` | `a small broom with yellow bristles` | Putzen |
| `icon_light.png` | `a yellow light bulb` | Licht an/aus |
| `icon_medicine.png` | `a red and white medicine capsule` | Medizin |
| `icon_discipline.png` | `a cream speech bubble with a red exclamation mark` | Erziehen |
| `icon_status.png` | `three vertical bars like a bar chart in sage, rose and yellow` | Status |
| `icon_menu.png` | `a grey cog wheel` | Menü |

---

## 5. Gefühls-Symbole (16 × 16)

Erscheinen in einer Blase neben dem Kopf des Hundes.

| Datei | Motiv | Wann |
|---|---|---|
| `emo_heart.png` | `a full pink heart` | glücklich, Status „voll“ |
| `emo_heart_empty.png` | `an empty heart, only outline with very light grey-pink fill` | Status „leer“ |
| `emo_sick.png` | `a small pale green face with x eyes, feeling sick` | krank |
| `emo_zzz.png` | `three blue letters Z getting smaller, sleeping symbol` | schläft |
| `emo_angry.png` | `a red anger vein symbol (four curved lines)` | wird geschimpft |
| `emo_note.png` | `a single black music note` | will Aufmerksamkeit (Erziehungs-Test) |
| `emo_attention.png` | `a yellow circle with a dark exclamation mark` | Ruf: braucht dich |
| `emo_sparkle.png` | `a yellow four-pointed sparkle star` | Freude, Entwicklung |

---

## 6. Gegenstände (16 × 16)

| Datei | Motiv |
|---|---|
| `item_meal.png` | `a blue dog bowl full of brown food, side view` |
| `item_snack.png` | `a cream colored dog bone treat` |
| `item_poop.png` | `a cute cartoon poop swirl, brown, with tiny highlight` |
| `item_medicine.png` | `a small orange medicine bottle with white label` |

---

## 7. Hintergründe (120 × 120, komplett gefüllt, ohne Magenta)

**Wichtig für den Aufbau:**
- Der **Boden** beginnt ungefähr bei **Höhe 100 von 120**. Darauf steht der Hund.
- Die **Mitte und die untere Hälfte** frei lassen, dort läuft der Hund herum. Möbel nur an den Rand.
- **Oben links** (ca. 40 × 12 Pixel) ruhig halten, dort steht die Uhrzeit.
- **Oben rechts** ruhig halten, dort blinkt das Ruf-Symbol.

### `bg_room_day.png`
```
Pixel art background, 120x120 pixels, side view of a cozy small room for a virtual pet game.
Cream wallpaper with a subtle dotted pattern, sage green wainscoting on the lower wall, light wooden floor
starting at the bottom sixth of the image. A small window with blue sky and a cloud on the upper left side,
a small framed picture on the upper right, a potted plant in the bottom right corner. Keep the center and the
floor area empty. Soft pastel palette (cream, sage, dusty rose, caramel), 1-pixel dark aubergine outlines,
flat shading, no gradients, no anti-aliasing, no text.
```

### `bg_room_night.png`
```
The exact same room as the reference image, but at night with the lights off: deep blue and violet tones,
window shows a dark sky with a pale yellow moon and a few stars, everything darker and calm. Same layout,
same size 120x120 pixels, pixel art, no gradients, no anti-aliasing.
```
(Das Tag-Bild als Referenz mitgeben.)

---

## 8. Checkliste

- [ ] Welpe gefällt mir → als Referenz für alle weiteren Hunde
- [ ] `pet_baby` (7) · `pet_child` (7) · `pet_teen` (7)
- [ ] `pet_sunny` (7) · `pet_cozy` (7) · `pet_rascal` (7)
- [ ] `pet_egg` (2) · `pet_ghost` (2)
- [ ] 8 Menü-Symbole
- [ ] 8 Gefühls-Symbole
- [ ] 4 Gegenstände
- [ ] 2 Hintergründe
- [ ] `python3 tools/build_assets.py` ausgeführt, Vorschau mit `make preview` geprüft

**Tipp:** Du musst nicht alles auf einmal tauschen. Jede Datei, die du ablegst, ersetzt genau ihren Platzhalter.
