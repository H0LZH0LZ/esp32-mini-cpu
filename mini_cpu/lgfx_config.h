// LovyanGFX-Konfiguration für die Waveshare-1.47"-Boards (ST7789, 172x320).
// Pins kommen aus board.h (ESP32-S3 oder ESP32-C6, automatisch erkannt).
// Offset/Invertierung ggf. am Gerät anpassen.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "board.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel;
  lgfx::Bus_SPI      _bus;
  lgfx::Light_PWM    _light;

public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;  // auf C6 und S3 vorhanden (S3: frei per GPIO-Matrix)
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
    {
      auto cfg = _panel.config();
      cfg.pin_cs          = board::LCD_CS;
      cfg.pin_rst         = board::LCD_RST;
      cfg.pin_busy        = -1;
      cfg.memory_width    = 240;    // ST7789-Controller-RAM
      cfg.memory_height   = 320;
      cfg.panel_width     = 172;    // sichtbarer Bereich
      cfg.panel_height    = 320;
      cfg.offset_x        = 34;     // (240 - 172) / 2
      cfg.offset_y        = 0;
      cfg.offset_rotation = 0;
      cfg.readable        = false;
      cfg.invert          = true;   // falls Farben negativ: auf false
      cfg.rgb_order       = false;  // falls Rot/Blau vertauscht: auf true
      cfg.dlen_16bit      = false;
      cfg.bus_shared      = board::LCD_BUS_SHARED;
      _panel.config(cfg);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl      = board::LCD_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 0;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
    setPanel(&_panel);
  }
};
