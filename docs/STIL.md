# Stil-Richtlinie – Pfotchi

Diese Richtlinie gilt für alles, was man auf dem Bildschirm sieht: Hunde, Symbole, Hintergründe, Schrift und Menüs.
Der `BILDAUFTRAG.md` setzt sie in Prompts für die Bild-KI um.

## 1. Grundidee

Pfotchi sieht aus wie ein **klassisches Taschen-Haustier mit LCD aus den 90ern**:
schwarze Pixel auf hellem Grund, dicke klare Umrisse, wenige Details, sehr niedlich.
Dazu kommen **ein paar Graustufen**, die Tiefe und Weichheit geben. Bunte Farben gibt es nicht.

Merksatz: *Schwarz zeichnet, Weiß füllt, Grau verziert.*

## 2. Palette (4 Töne)

| Name | Wert | Wofür | Anteil im Bild |
|---|---|---|---|
| Tinte | `#1A1A1A` | Umrisse, Augen, Nase, Schrift | trägt das Bild |
| Dunkelgrau | `#5A5A5A` | Schatten, dunkle Flecken, Nacht | wenig |
| Hellgrau | `#B4B4B4` | weiche Schattierung, Bäckchen, Muster | wenig |
| Papier | `#F4F4EE` | Füllung, Hintergrund, Flächen | am meisten |

- Ein Sprite ist zu **mindestens drei Vierteln Schwarz und Weiß**. Grau ist nur Akzent.
- Keine Verläufe, kein Anti-Aliasing, keine halbtransparenten Pixel.
- Raster-Muster (Dithering, z. B. Schachbrett aus Hellgrau und Weiß) sind erlaubt, sparsam für Bäckchen, Fell oder Schatten.
- Durchsichtig ist nur der Magenta-Hintergrund `#FF00FF` beim Erstellen. Im Bild selbst kommt Magenta nie vor.

## 3. Linien und Formen

- **Umriss:** geschlossen, 1 Sprite-Pixel dick (auf dem Bildschirm 2 Pixel), immer Tinte.
- **Formen:** rund und weich. Möglichst keine langen geraden Kanten am Tier. Ecken werden mit einem schrägen Pixel abgerundet.
- **Innenlinien:** nur dort, wo sie etwas erklären (Ohr, Pfote, Maul). Lieber eine Linie zu wenig als zu viel.
- **Keine Einzelpixel-Krümel:** jedes Detail muss auch bei 2-facher Vergrößerung als Form erkennbar sein.

## 4. Der Hund

Er soll niedlich wirken wie ein Plüschtier und nicht realistisch aussehen.

| Merkmal | Vorgabe |
|---|---|
| Pixel | **grob**: gezeichnet auf einem 24 × 24-Raster, jedes Pixel doppelt → 48 × 48. So wirkt er wie auf einem echten LCD. |
| Proportionen | breiter, runder Kopf (gut die Hälfte der Höhe), kleiner Körper, kurze Stummelbeine |
| Ohren | aufgestellt mit **umgeknickten Spitzen** nach außen, innen dunkelgrau. Traurig, krank, schlafend: Ohren hängen seitlich. |
| Augen | rund, schwarz, 4 × 4 Raster-Pixel mit **einem weißen Lichtpunkt** oben links, weit auseinander |
| Nase und Maul | kleine Nase (3 Pixel), darunter Maul wie „人“ |
| Bäckchen | 2 hellgraue Pixel neben den Augen |
| Schwanz | großer buschiger Schwanz, links hinter dem Körper nach oben geringelt |
| Ansicht | von **vorn**, Schwanz links. Läuft er nach links, spiegelt das Spiel ihn. |
| Größe | Erwachsene füllen die 48 × 48 Pixel ganz aus, Pfoten auf der untersten Zeile. Welpe = Kopf mit Füßchen. |

**Vorlage:** Die Platzhalter in `assets/sprites/pet_*.png` (gezeichnet in `tools/dog_pixels.py`) zeigen genau diesen Hund in allen Posen.
Für die Bild-KI kannst du sie als Referenzbild mitgeben.

**Unterschied der Formen** nur durch Silhouette, Fellflecken und ein Accessoire (Halstuch, Pulli, zerzaustes Büschel), nicht durch Farbe.
Sie sollen auch als reine Schwarz-Weiß-Silhouette unterscheidbar sein.

**Gefühle** zeigt vor allem das Gesicht: Augen (offen, `^ ^`, Spirale, zu), Ohren (oben/hängend) und Schwanz.
Graustufen helfen nur nach, z. B. ein grau schattiertes Gesicht bei „krank“.

## 5. Symbole (16 × 16)

- Dicke, einfache Silhouette in Tinte, innen Papier, höchstens ein Grauton als Füllung.
- Muss als **Schattenriss** erkennbar sein.
- 1 Pixel Rand rundherum frei lassen.

## 6. Bildschirm: Querformat

Das Waveshare RP2350-Touch-LCD-2.8 wird **quer** gehalten: **320 × 240 Pixel**.
Alle Grafiken werden 2-fach vergrößert.

```
 ┌──────┬────────────────────────────┬──────┐
 │ Füt- │ 09:02                    ! │ Medi-│
 │ tern │                            │ zin  │
 ├──────┤                            ├──────┤
 │ Spie-│        Zimmer              │ Erzie│
 │ len  │      240 × 240             │ hen  │
 ├──────┤   (Hintergrund 120×120     ├──────┤
 │ Put- │        2-fach)             │Status│
 │ zen  │                            │      │
 ├──────┤          🐶                ├──────┤
 │ Licht│ ════════ Boden ═══════════ │ Menü │
 └──────┴────────────────────────────┴──────┘
   40 px          240 px              40 px
```

- **Links** eine Spalte mit 4 Symbolen: Füttern, Spielen, Putzen, Licht.
- **Rechts** eine Spalte mit 4 Symbolen: Medizin, Erziehen, Status, Menü.
- Jedes Symbol bekommt ein Feld von 40 × 60 Pixeln. Das Symbol selbst ist 32 × 32 (16 × 16 doppelt).
- **Mitte:** das Zimmer, 240 × 240. Der Hund steht mittig auf dem Boden.
- Uhrzeit oben links im Zimmer, Ruf-Symbol oben rechts im Zimmer.
- Fenster (Menüs, Status, Sprechblasen) liegen im Zimmer und lassen die Seitenspalten frei.

## 7. Menüs, Fenster, Schrift

- Fenster: Papier-Fläche mit 2 Pixel Tinte-Rand und abgerundeten Ecken.
- **Auswahl** = umgekehrt dargestellt (Tinte-Fläche, Papier-Schrift) oder hellgrau hinterlegt. Ausgewähltes Seitensymbol: Feld hellgrau.
- Schrift: Pixel-Schrift in Großbuchstaben, Tinte. Hinweise und Nebensachen in Dunkelgrau.
- Herzen: voll = Tinte, leer = nur Umriss.
- **Nacht / Licht aus:** Zimmer in Dunkelgrau und Tinte, Hund und Symbole bleiben erkennbar. Die Seitenspalten bleiben hell.

## 8. Nicht erlaubt

- Bunte Farben, auch keine „fast grauen“ Pastelltöne
- Verläufe, Glanzeffekte, Weichzeichner, Anti-Aliasing
- Text in Grafiken
- Realistische Hunde, spitze oder gruselige Formen (auch der Geist ist tröstlich)
- Nachgemachte bekannte Figuren: Der Stil darf an 90er-Taschenhaustiere erinnern, Pfotchi ist aber eine eigene Figur.
