// config.h – Hardware-Einstellungen. Hier passt du Pins & Optionen an DEIN Gerät an.
#pragma once

// ============================================================================
//  Board: Waveshare RP2350-Touch-LCD-2.8  (Pins laut Waveshare-Schaltplan)
// ============================================================================
// Display (ST7789T3, 240x320, SPI1)
#define PIN_LCD_SCK   10
#define PIN_LCD_MOSI  11
#define PIN_LCD_MISO  12
#define PIN_LCD_CS    13
#define PIN_LCD_DC    14
#define PIN_LCD_RST   15
#define PIN_LCD_BL    16      // Hintergrundbeleuchtung (PWM)

#define LCD_SPI_HZ    40000000
#define LCD_ROTATION  1       // 1 oder 3 = Querformat (320x240). Bild kopfüber? -> 3 probieren
#define LCD_INVERT    1       // Bild wie ein Negativ (hell/dunkel vertauscht)? -> 0 probieren
#define LCD_BGR       0       // Rot und Blau vertauscht? -> 1 probieren

// I2C-Bus (Touch, Lagesensor, RTC – und der Tasten-Expander am I2C-Stecker)
#define PIN_I2C_SDA   6
#define PIN_I2C_SCL   7
#define RTC_I2C_ADDR  0x51    // PCF85063

// Audio (PCM5101 DAC über I2S). LRCK ist automatisch BCK+1 = GPIO 3.
#define SOUND_ENABLED 1
#define PIN_I2S_BCK   2
#define PIN_I2S_DIN   4
#define SOUND_VOLUME  2200    // 0..32767 – laut Lautstärkeregler am Board zusätzlich

// Stromversorgung: muss beim Akkubetrieb sofort HIGH gesetzt werden,
// sonst geht das Board beim Loslassen des Power-Knopfs aus.
#define PIN_BAT_EN    26

// ============================================================================
//  Tasten
// ============================================================================
// Das Board hat fast keine freien GPIOs (nur GP28/GP29 und die UART-Pins).
// Empfehlung: ein PCF8574-Modul (8 Eingänge über I2C) an den I2C-Stecker hängen.
// Taster jeweils zwischen Px und GND – keine Widerstände nötig.
#define INPUT_PCF8574  1
#define PCF8574_ADDR   0x20   // Modul mit Lötbrücken A0-A2 auf GND = 0x20 (PCF8574A: 0x38)
// Welcher Eingang P0..P7 ist welche Taste?
#define PCF_BIT_UP     0
#define PCF_BIT_DOWN   1
#define PCF_BIT_LEFT   2
#define PCF_BIT_RIGHT  3
#define PCF_BIT_A      4
#define PCF_BIT_B      5
#define PCF_BIT_START  6
#define PCF_BIT_SELECT 7      // deine "Reset"-Taste – öffnet den Status

// Alternative: Taster direkt an GPIOs (gegen GND). -1 = nicht verwendet.
#define INPUT_GPIO     0
#define PIN_BTN_UP     -1
#define PIN_BTN_DOWN   -1
#define PIN_BTN_LEFT   28
#define PIN_BTN_RIGHT  29
#define PIN_BTN_A      0
#define PIN_BTN_B      1
#define PIN_BTN_START  -1
#define PIN_BTN_SELECT -1

// Steuerung über den seriellen Monitor (115200 Baud) – praktisch zum Testen ohne Tasten:
//   w/a/s/d = Steuerkreuz, j = A, k = B, Leertaste = Start, l = Select
//   #zeit 2026-12-01 20:30   Uhr stellen
//   #vor 60                  60 Minuten vorspulen (Testen!)
//   #status                  Werte ausgeben
#define INPUT_SERIAL   1

// ============================================================================
//  Sonstiges
// ============================================================================
#define BACKLIGHT_LEVEL   200      // 0..255
#define SCREEN_TIMEOUT_MS 60000    // Display geht nach 1 min ohne Tastendruck aus
#define FRAME_MS          66       // ~15 Bilder pro Sekunde
#define SAVE_EVERY_MS     1800000  // zusätzlich alle 30 min speichern (Flash hält ~100.000 Schreibvorgänge)
