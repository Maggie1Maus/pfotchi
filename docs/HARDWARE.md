# Hardware & Einrichtung

## Board: Waveshare RP2350-Touch-LCD-2.8
Was Pfotchi davon nutzt (Pins laut Waveshare-Schaltplan):

| Teil | Chip | Pins | Wofür |
|---|---|---|---|
| Display 2,8″, 240×320 (quer genutzt: 320×240) | ST7789T3 (SPI1) | SCK 10, MOSI 11, MISO 12, CS 13, DC 14, RST 15, Licht 16 | alles |
| Echtzeituhr | PCF85063 (I2C 0x51) | SDA 6, SCL 7 | Uhrzeit, auch wenn das Gerät aus ist |
| Audio | PCM5101 (I2S) + Verstärker | BCK 2, LRCK 3, DIN 4 | Piep-Töne über den mitgelieferten Lautsprecher |
| Strom halten | – | GPIO 26 (BAT_EN) | muss beim Akkubetrieb sofort HIGH sein |
| *(nicht genutzt)* | Touch CST328, Lagesensor QMI8658, SD-Karte | | für später |

> **Board-Version prüfen:** Es gibt eine zweite Revision mit anderem Touch-Chip (CST3530). Für Pfotchi ist das egal, weil der Touch nicht benutzt wird.

> **Uhr ohne Strom:** Damit die Uhr weiterläuft, wenn das Board ganz aus ist, braucht der RTC eine **wiederaufladbare Knopfzelle** am RTC-Batterie-Stecker. Sonst fragt Pfotchi nach dem Einschalten ggf. nach der Uhrzeit (Menü → Uhr stellen).

## Tasten anschließen

Das Board hat **kaum freie GPIOs**: nur GP28/GP29 und die beiden UART-Pins (GP0/GP1). Für Steuerkreuz + A + B + Start + Select brauchst du aber 8.

### Empfohlen: PCF8574-Modul (ca. 2–3 €)
Ein I²C-Port-Expander mit 8 Eingängen. Er kommt an den **I²C-Stecker** des Boards (4-polig SH1.0, Kabel liegt bei):

```
Board I2C-Stecker        PCF8574-Modul
   3V3  ───────────────── VCC
   GND  ───────────────── GND
   SDA  ───────────────── SDA
   SCL  ───────────────── SCL

PCF8574   Taste            (jede Taste: ein Bein an Px, das andere an GND)
   P0 ─── Hoch
   P1 ─── Runter
   P2 ─── Links
   P3 ─── Rechts
   P4 ─── A
   P5 ─── B
   P6 ─── Start
   P7 ─── Select / „Reset“
```
- **Reihenfolge der Adern** am Stecker auf der Platinenbeschriftung bzw. im Waveshare-Pinout prüfen. Das Board hat einen I2C- und einen UART-Stecker, die gleich aussehen.
- Keine Widerstände nötig: Der PCF8574 hat eingebaute Pull-ups.
- Adresse: Bei den meisten Modulen sind A0–A2 auf GND, das ergibt **0x20**. Bei einem **PCF8574A** ist es **0x38**. Einstellen in `config.h` → `PCF8574_ADDR`.
- Falls deine Tasten anders verdrahtet sind, änderst du einfach die `PCF_BIT_…`-Zeilen in `config.h`.
- Betrieb mit **3,3 V**, nicht 5 V.

### Alternative: direkt an GPIOs
Mit `INPUT_GPIO 1` in `config.h` kannst du bis zu 4 Tasten direkt an GP28, GP29, GP0, GP1 anschließen (jeweils gegen GND). Das reicht aber nicht für alle 8 Tasten.

### Zum Testen ganz ohne Tasten
Über den **seriellen Monitor** (115200 Baud) steuern:
`w a s d` = Steuerkreuz · `j` = A · `k` = B · Leertaste = Start · `l` = Select (dann jeweils Enter).
Zusätzlich gibt es diese Befehle:
- `#zeit 2026-12-01 20:30` stellt die Uhr.
- `#vor 60` spult 60 Minuten vor (super zum Testen von Hunger, Wachsen usw.).
- `#status` gibt alle Werte aus.

## Arduino IDE einrichten

1. **Board-Paket:** In *Datei → Einstellungen → Zusätzliche Boardverwalter-URLs* eintragen:
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
   Dann im *Boardverwalter* „**Raspberry Pi Pico/RP2040/RP2350**“ (Earle Philhower) installieren.
2. **Board wählen:** *Werkzeuge → Board → Raspberry Pi Pico 2*. So macht es auch die Waveshare-Anleitung.
3. **Bibliotheken** (*Bibliotheksverwalter*):
   - **Adafruit ST7735 and ST7789 Library**
   - **Adafruit GFX Library** (wird meist automatisch mit installiert, ebenso *Adafruit BusIO*)

   `Wire`, `SPI`, `I2S` und `EEPROM` sind im Board-Paket schon dabei.
4. Ordner `firmware/pfotchi/` öffnen (Datei `pfotchi.ino`) und hochladen.
   Klappt das Hochladen nicht: **BOOT** gedrückt halten, **RESET** kurz drücken, BOOT loslassen. Dann erscheint das Board als Laufwerk.

## Wenn das Display komisch aussieht

| Problem | Lösung in `config.h` |
|---|---|
| Bild wie ein Negativ (hell und dunkel vertauscht) | `LCD_INVERT` auf `0` |
| (bei Graustufen egal) Rot und Blau vertauscht | `LCD_BGR` auf `1` |
| Bild kopfüber | `LCD_ROTATION` auf `3` (Querformat andersherum) |
| Bild flackert oder hat Fehler | `LCD_SPI_HZ` auf `20000000` |
| Kein Ton | Lautstärkeregler am Board aufdrehen, `SOUND_VOLUME` erhöhen |

## Ehrlicher Hinweis
Der Code wurde am PC getestet: Spiellogik mit automatischen Tests, Aussehen mit Vorschau-Bildern, Hardware-Teile mit einer Syntaxprüfung. **Auf dem echten Board ist er noch nicht gelaufen.** Rechne beim ersten Flashen mit kleinen Anpassungen, am ehesten bei Display-Einstellungen, Ton oder Tasten-Adresse.
