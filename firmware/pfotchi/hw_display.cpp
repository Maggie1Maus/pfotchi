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
  tft.init(240, 320);  // Panel ist physisch 240x320, gedreht ergibt das 320x240
  tft.setSPISpeed(LCD_SPI_HZ);
  tft.setRotation(LCD_ROTATION);
  tft.invertDisplay(LCD_INVERT);
#if LCD_BGR
  // BGR-Bit im MADCTL-Register zusätzlich setzen
  static const uint8_t MADCTL[4] = {0xC0, 0xA0, 0x00, 0x60};  // wie Adafruit setRotation()
  uint8_t madctl = MADCTL[LCD_ROTATION & 3] | 0x08;
  tft.sendCommand(ST77XX_MADCTL, &madctl, 1);
#endif
  tft.fillScreen(ST77XX_BLACK);
  displayBacklight(BACKLIGHT_LEVEL);
}

void displayPush(const uint16_t *fb) {
  tft.drawRGBBitmap(0, 0, const_cast<uint16_t *>(fb), 320, 240);
}
#endif
