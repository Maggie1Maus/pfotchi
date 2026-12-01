# Pfotchi – Spielkonzept (Version 1)

## Die Idee in einem Satz
Ein kleiner Hund lebt in Echtzeit etwa **zwei Wochen** lang auf dem Gerät. Wie gut du dich kümmerst, entscheidet, **was für ein Hund er wird** und ob er alt und glücklich wird.

## Rahmen
- **Stil:** wie ein klassisches LCD-Taschenhaustier: Pixel-Art in Schwarz-Weiß mit etwas Grau, dicke Umrisse, sehr niedlicher Hund, Piep-Töne. Details in der [Stil-Richtlinie](STIL.md).
- **Bildschirm:** Querformat, 320 × 240 (Waveshare RP2350-Touch-LCD-2.8 quer gehalten).
- **Konsequenzen:** Der Hund kann sterben.
- **Lebensdauer:** ca. 2 Wochen.
- **Zielgruppe:** ich selbst. Fordernd wie ein echtes Tamagotchi, aber mit Pause-Funktion für Arbeit und Unterwegs.

## Lebenslauf

| Phase | Dauer | Besonderheit |
|---|---|---|
| Ei | 5 Minuten | wackelt, braucht nichts |
| Welpe | 1 Stunde | braucht sehr oft etwas, kann aber nicht sterben |
| Junghund | 1 Tag | ab hier zählen Pflegefehler für die Endform |
| Halbstarker | 3 Tage | testet dich (Erziehung) |
| Erwachsen | bis Tag ~12–15 | eine von 3 Formen, je nach Pflege |
| Hundehimmel | – | danach neues Ei |

**Erwachsene Formen** (entschieden beim Übergang vom Halbstarken):
- **Sonnenschein:** höchstens 2 Pflegefehler, Erziehung ≥ 75 %, nicht pummelig. Lebt ca. 15 Tage.
- **Strolch:** 8+ Pflegefehler oder Erziehung unter 25 %. Lebt ca. 12 Tage.
- **Gemütlich:** alles dazwischen. Lebt ca. 14 Tage.

## Bedürfnisse

| Wert | Anzeige | Sinkt … | Auffüllen |
|---|---|---|---|
| Hunger | 4 Herzen | je nach Alter alle 10–70 min | Mahlzeit (+1 Herz, +1 g) |
| Laune | 4 Herzen | alle 12–80 min, krank doppelt so schnell | Snack (+1, +2 g) oder Minispiel gewinnen (+1, −1 g) |
| Sauberkeit | Häufchen im Zimmer | alle 30–180 min ein Häufchen | Putzen |
| Gesundheit | Krank-Symbol | Häufchen liegen 90 min, zu viele Snacks, selten Zufall | 2× Medizin |
| Erziehung | Balken 0–100 % | – | richtig schimpfen (+25 %) |

Nachts (Junghund ab 20 Uhr, Halbstarker ab 21 Uhr, Erwachsen ab 22 Uhr bis 8 Uhr) schläft der Hund. Dann sinkt nichts. Du solltest aber **das Licht ausmachen**.

## Rufe und Pflegefehler
Der Hund **ruft** (Piepen, blinkendes ❗), wenn:
- Hunger auf 0 ist,
- Laune auf 0 ist,
- er schläft und das Licht noch an ist,
- er dich **testet** (Note-Symbol). Dann ist schimpfen richtig.

Bleibt ein Ruf zu lange unbeantwortet, zählt er als **Pflegefehler**: 30 Minuten bei Hunger und Laune, 60 Minuten beim Licht. Einen verpassten Test-Ruf gibt es nach 60 Minuten nicht mehr. Er kostet keinen Fehler, aber du verpasst die Erziehung. Schimpfen ohne Grund kostet Laune.

## Tod
- **Verhungert:** 12 Stunden wach mit leerem Hunger.
- **Krankheit:** 8 Stunden krank ohne Medizin.
- **Alter:** am Ende der Lebensdauer. Das ist das „gute“ Ende.

Welpe und Ei können nicht sterben.

## Fairness
- **Pause** (Start-Taste oder Menü): Die Zeit steht still, nichts passiert und es gibt keinen Fortschritt.
- **Gerät aus:** Die Uhr läuft weiter, beim Einschalten wird die Zeit nachgerechnet. Für längere Pausen also lieber *Pause* drücken.
- **Uhr stellen** zählt nicht als vergangene Zeit.

## Bedienung

| Taste | Wirkung |
|---|---|
| Steuerkreuz | Symbol auswählen (hoch/runter blättert, links/rechts wechselt die Spalte) |
| A | ausführen / bestätigen |
| B | zurück / Auswahl aufheben |
| Start | Pause an/aus |
| Select („Reset“) | Status anzeigen |

**Linke Spalte:** Füttern · Spielen · Putzen · Licht
**Rechte Spalte:** Medizin · Erziehen · Status · Menü

**Minispiel „Links oder rechts?“:** 5 Runden. Rate, in welche Richtung der Hund schaut. Ab 3 Treffern gibt es +1 Laune und −1 g.

## Bewusst NICHT in Version 1
Damit Version 1 klein und fertig wird:
- Charakterzüge (verfressen, verspielt, verschlafen …)
- Tageswünsche
- Album aller bisherigen Hunde
- weitere Minispiele
- Touchscreen-Bedienung, Lagesensor („schütteln zum Spielen“)
- Akkuanzeige

Alle Zahlen stehen in `firmware/pfotchi/balance.h` und lassen sich leicht ändern.
