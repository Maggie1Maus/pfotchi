// hw_display.cpp – ST7789-Display über die Adafruit-Bibliothek
#ifdef ARDUINO
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "config.h"
#include "hw.h"

static Adafruit_ST7789 tft(&SPI1, PIN_LCD_CS, PIN_LCD_DC, PIN_LCD_RST);

void displayBacklight(uint8_t level) { analogWrite(PIN_LCD_BL, level); }

void displayBegin() {
  pinMode(PIN_LCD_BL, OUTPUT);
  displayBacklight(0);
  SPI1.setSCK(PIN_LCD_SCK);
  SPI1.setTX(PIN_LCD_MOSI);
  SPI1.setRX(PIN_LCD_MISO);
  tft.init(240, 320);
  tft.setSPISpeed(LCD_SPI_HZ);
  tft.setRotation(LCD_ROTATION);
  tft.invertDisplay(LCD_INVERT);
#if LCD_BGR
  // BGR-Bit im MADCTL-Register zusätzlich setzen
  uint8_t madctl = (LCD_ROTATION == 0 ? 0xC0 : 0x00) | 0x08;
  tft.sendCommand(ST77XX_MADCTL, &madctl, 1);
#endif
  tft.fillScreen(ST77XX_BLACK);
  displayBacklight(BACKLIGHT_LEVEL);
}

void displayPush(const uint16_t *fb) {
  tft.drawRGBBitmap(0, 0, const_cast<uint16_t *>(fb), 240, 320);
}
#endif
