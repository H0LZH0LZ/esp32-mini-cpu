// LovyanGFX-Konfiguration für die unterstützten Boards (alle ST7789, 240x320-RAM):
//   Waveshare ESP32-S3/C6-LCD-1.47  SPI, sichtbar 172x320
//   LILYGO T-Display-S3             8-Bit-Parallelbus, sichtbar 170x320
// Pins, Breite und Offset kommen aus board.h. Offset/Invertierung ggf. am Gerät anpassen.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "board.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel;
#if defined(BOARD_LCD_PARALLEL8)
  lgfx::Bus_Parallel8 _bus;
#else
  lgfx::Bus_SPI      _bus;
#endif
  lgfx::Light_PWM    _light;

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
