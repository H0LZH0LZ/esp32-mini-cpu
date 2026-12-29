// LovyanGFX-Konfiguration für die unterstützten Boards (240x320-RAM):
//   Waveshare ESP32-S3/C3/C5/C6-LCD-1.47   ST7789, SPI, sichtbar 172x320
//   Waveshare ESP32-S3/C6-Touch-LCD-1.47   JD9853, SPI, sichtbar 172x320
//   LILYGO T-Display-S3                    ST7789, 8-Bit-Parallelbus, sichtbar 170x320
// Pins, Breite und Offset kommen aus board.h. Offset/Invertierung ggf. am Gerät anpassen.
// Vor lcd.init() immer lcdPrepare() aufrufen (Display-Strom, Portexpander).
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "board.h"
#if defined(BOARD_LCD_EXPANDER)
#include <Wire.h>
#endif

#if defined(BOARD_LCD_JD9853)
// JD9853 mit der Init-Sequenz aus der Waveshare-Demo (esp_lcd_jd9853.c der Touch-LCD-1.47-Boards).
// LovyanGFX bringt zwar Panel_JD9853 mit, aber mit den Werten eines anderen (240x240-)Panels.
// Ausrichtung (MADCTL) und Fenster wie beim ST7789 aus Panel_LCD.
struct Panel_JD9853_Waveshare : public lgfx::Panel_LCD {
  Panel_JD9853_Waveshare() { _cfg.dummy_read_pixel = 16; }
protected:
  uint8_t getColMod(uint8_t bpp) const override { return bpp > 16 ? 0x66 : 0x05; }
  const uint8_t* getInitCommands(uint8_t listno) const override {
    static constexpr uint8_t list0[] = {
      0x11, 0 + CMD_INIT_DELAY, 120,
      0xDF, 2, 0x98, 0x53,
      0xDF, 2, 0x98, 0x53,
      0xB2, 1, 0x23,
      0xB7, 4, 0x00, 0x47, 0x00, 0x6F,
      0xBB, 6, 0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0,
      0xC0, 2, 0x44, 0xA4,
      0xC1, 1, 0x16,
      0xC3, 8, 0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77,
      0xC4, 12, 0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82,
      0xC8, 32,
        0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
        0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
      0xD0, 5, 0x04, 0x06, 0x6B, 0x0F, 0x00,
      0xD7, 2, 0x00, 0x30,
      0xE6, 1, 0x14,
      0xDE, 1, 0x01,
      0xB7, 5, 0x03, 0x13, 0xEF, 0x35, 0x35,
      0xC1, 3, 0x14, 0x15, 0xC0,
      0xC2, 2, 0x06, 0x3A,
      0xC4, 2, 0x72, 0x12,
      0xBE, 1, 0x00,
      0xDE, 1, 0x02,
      0xE5, 3, 0x00, 0x02, 0x00,
      0xE5, 3, 0x01, 0x02, 0x00,
      0xDE, 1, 0x00,
      0x35, 1, 0x00,
      0x3A, 1, 0x05,
      0xDE, 1, 0x02,
      0xE5, 3, 0x00, 0x02, 0x00,
      0xDE, 1, 0x00,
      0x29, 0 + CMD_INIT_DELAY, 10,
      0xFF, 0xFF,
    };
    return listno == 0 ? list0 : nullptr;
  }
};
#endif

#if defined(BOARD_LCD_EXPANDER)
// ESP32-C3-LCD-1.47: Portexpander (Waveshare „IO_EXTENSION“) an I2C. Register 0x02 = Richtung
// (1 = Ausgang), 0x03 = Ausgänge, 0x05 = PWM des Hintergrundlichts (0-255).
// Ausgänge: IO0 = Display-CS, IO1 = Display-Reset, IO2 = SD-CS (bleibt HIGH).
namespace expander {
inline void write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(board::EXP_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}
// Startwert wie in der Waveshare-Bibliothek (0xF7), dann CS des Displays dauerhaft LOW
// und Reset-Puls. Das Display hat den SPI-Bus damit für sich allein.
inline void begin() {
  Wire.begin(board::EXP_SDA, board::EXP_SCL, 400000);
  write(0x02, 0xFF);
  write(0x03, 0xF7);
  delay(10);
  write(0x03, 0xF6);   // IO0 (LCD-CS) LOW, IO2 (SD-CS) HIGH
  delay(10);
  write(0x03, 0xF4);   // IO1 (LCD-Reset) LOW
  delay(20);
  write(0x03, 0xF6);   // Reset loslassen
  delay(120);
}
}  // namespace expander

// Hintergrundlicht über den PWM-Ausgang des Portexpanders
struct Light_Expander : public lgfx::ILight {
  bool init(uint8_t brightness) override { setBrightness(brightness); return true; }
  void setBrightness(uint8_t brightness) override { expander::write(0x05, brightness); }
};
#endif

// Vor lcd.init() aufrufen: schaltet Display-Strom (T-Display-S3) bzw. Portexpander (C3) ein.
inline void lcdPrepare() {
  if (board::LCD_POWER >= 0) {
    pinMode(board::LCD_POWER, OUTPUT);
    digitalWrite(board::LCD_POWER, HIGH);
  }
#if defined(BOARD_LCD_EXPANDER)
  expander::begin();
#endif
}

class LGFX : public lgfx::LGFX_Device {
#if defined(BOARD_LCD_JD9853)
  Panel_JD9853_Waveshare _panel;
#else
  lgfx::Panel_ST7789 _panel;
#endif
#if defined(BOARD_LCD_PARALLEL8)
  lgfx::Bus_Parallel8 _bus;
#else
  lgfx::Bus_SPI      _bus;
#endif
#if defined(BOARD_LCD_EXPANDER)
  Light_Expander     _light;
#else
  lgfx::Light_PWM    _light;
#endif

public:
  LGFX() {
#if defined(BOARD_LCD_PARALLEL8)
    {
      auto cfg = _bus.config();
      cfg.freq_write = board::LCD_FREQ;   // bei Bildfehlern senken (z. B. 16 MHz)
      cfg.pin_wr = board::LCD_WR;
      cfg.pin_rd = board::LCD_RD;
      cfg.pin_rs = board::LCD_DC;   // D/C
      cfg.pin_d0 = board::LCD_D0; cfg.pin_d1 = board::LCD_D1;
      cfg.pin_d2 = board::LCD_D2; cfg.pin_d3 = board::LCD_D3;
      cfg.pin_d4 = board::LCD_D4; cfg.pin_d5 = board::LCD_D5;
      cfg.pin_d6 = board::LCD_D6; cfg.pin_d7 = board::LCD_D7;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
#else
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;  // auf allen Chips vorhanden (frei per GPIO-Matrix)
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;   // bei Bildfehlern auf 27 MHz senken
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = board::LCD_USE_DMA ? SPI_DMA_CH_AUTO : 0;   // 0 = ohne DMA
      cfg.pin_sclk    = board::LCD_SCLK;
      cfg.pin_mosi    = board::LCD_MOSI;
      cfg.pin_miso    = -1;         // Display wird nur beschrieben
      cfg.pin_dc      = board::LCD_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
#endif
    {
      auto cfg = _panel.config();
      cfg.pin_cs          = board::LCD_CS;
      cfg.pin_rst         = board::LCD_RST;
      cfg.pin_busy        = -1;
      cfg.memory_width    = 240;    // ST7789-Controller-RAM
      cfg.memory_height   = 320;
      cfg.panel_width     = board::LCD_PANEL_W;    // sichtbarer Bereich (172 bzw. 170)
      cfg.panel_height    = 320;
      cfg.offset_x        = board::LCD_OFFSET_X;   // (240 - Breite) / 2
      cfg.offset_y        = 0;
      cfg.offset_rotation = 0;
      cfg.readable        = false;
      cfg.invert          = true;   // falls Farben negativ: auf false
      cfg.rgb_order       = false;  // falls Rot/Blau vertauscht: auf true
      cfg.dlen_16bit      = false;
#if defined(BOARD_LCD_PARALLEL8)
      cfg.bus_shared      = false;  // eigener Parallelbus
#else
      cfg.bus_shared      = board::LCD_BUS_SHARED;
#endif
      _panel.config(cfg);
    }
#if !defined(BOARD_LCD_EXPANDER)
    {
      auto cfg = _light.config();
      cfg.pin_bl      = board::LCD_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 0;
      _light.config(cfg);
    }
#endif
    _panel.setLight(&_light);
    setPanel(&_panel);
  }
};
