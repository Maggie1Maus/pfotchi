# 🐾 Pfotchi

Ein selbstgebautes Tamagotchi mit Hund, für das **Waveshare RP2350-Touch-LCD-2.8**.
Pixel-Art in Schwarz-Weiß mit Graustufen wie ein LCD-Taschenhaustier, Querformat, Piep-Töne, Echtzeit: Der Hund lebt rund zwei Wochen. Wie gut du dich kümmerst, entscheidet, was aus ihm wird.

![Vorschau](docs/vorschau.png)

*(Die Bilder zeigen noch die Platzhalter-Grafiken.)*

## Was drin ist (Version 1)
- Ei → Welpe → Junghund → Halbstarker → **3 erwachsene Formen** (Sonnenschein, Gemütlich, Strolch)
- Hunger, Laune, Häufchen, Krankheit, Erziehung, Gewicht, Tag-/Nachtrhythmus
- Der Hund kann sterben (verhungert, krank, oder alt und glücklich)
- Minispiel „Links oder rechts?“
- Pause-Funktion, Uhr stellen, Ton an/aus
- Speichert im Flash und rechnet nach dem Einschalten die verpasste Zeit nach

Details: [docs/DESIGN.md](docs/DESIGN.md)
Aussehen und Stil: [docs/STIL.md](docs/STIL.md)

## Ordner

```
firmware/pfotchi/     Arduino-Sketch (pfotchi.ino öffnen)
  balance.h           ← alle Spielwerte zum Drehen
  config.h            ← Pins, Tasten, Display-Optionen
  game.*  ui.*  render.*  canvas.*   Spiel, Menüs, Aussehen (laufen auch am PC)
  hw_*.cpp            Display, Uhr, Tasten, Ton, Speicher
  sprites.h, font.h   automatisch erzeugt
assets/sprites/       Grafiken als PNG (aktuell Platzhalter)
tools/                Grafik-Konverter & Platzhalter-Generator
sim/                  Tests und Vorschaubilder am PC
docs/                 Konzept, Hardware, Bildauftrag
```

## Schnellstart
1. Tasten anschließen und Arduino IDE einrichten: [docs/HARDWARE.md](docs/HARDWARE.md)
2. `firmware/pfotchi/pfotchi.ino` öffnen und hochladen
3. Ohne Tasten testen: Seriellen Monitor öffnen (115200 Baud), dann `w a s d j k` eintippen

## Eigene Grafiken
Was gebraucht wird und fertige Prompts für die Bild-KI stehen in [docs/BILDAUFTRAG.md](docs/BILDAUFTRAG.md).
PNGs in `assets/sprites/` ablegen und dann:
```
pip install pillow
python3 tools/build_assets.py
```

## Am PC testen (ohne Board)
```
cd sim
make test      # Spiellogik: simuliert 2 Wochen mit verschiedenen Pflege-Typen
make preview   # Bilder aller Bildschirme -> sim/out/vorschau.png
```

## Lizenzen
- Code: noch ohne Lizenz. Wenn du ihn veröffentlichst, füg eine hinzu (z. B. MIT).
- Schrift „Silkscreen“ von Jason Kottke: SIL Open Font License 1.1 (`tools/fonts/`)
