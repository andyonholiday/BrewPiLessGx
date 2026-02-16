#pragma once

#define LGFX_USE_V1

#include <LovyanGFX.hpp>
#include "lv_drv_conf.h"

class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ILI9341      _panel_instance;
  lgfx::Bus_SPI            _bus_instance;
  lgfx::Light_PWM          _light_instance;
  lgfx::Touch_XPT2046      _touch_instance;

public:

  LGFX(void)
  {
    { // SPI bus config — VSPI shared between display and touch
      auto cfg = _bus_instance.config();

      cfg.spi_host = VSPI_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read  = 16000000;
      cfg.spi_3wire  = false;
      cfg.use_lock   = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = 18;
      cfg.pin_mosi = 23;
      cfg.pin_miso = 19;
      cfg.pin_dc   = 27;

      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }

    { // Panel config — ILI9341 320x240
      auto cfg = _panel_instance.config();

      cfg.pin_cs           =    14;
      cfg.pin_rst          =    33;
      cfg.pin_busy         =    -1;

      cfg.panel_width      =   240;
      cfg.panel_height     =   320;
      cfg.offset_x         =     0;
      cfg.offset_y         =     0;
      cfg.offset_rotation  =     0;
      cfg.dummy_read_pixel =     8;
      cfg.dummy_read_bits  =     1;
      cfg.readable         =  true;
      cfg.invert           = false;
      cfg.rgb_order        = false;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       =  true;  // shared SPI with touch

      _panel_instance.config(cfg);
    }

    { // Backlight — PWM on GPIO 32
      auto cfg = _light_instance.config();

      cfg.pin_bl = 32;
      cfg.invert = false;
      cfg.freq   = 5000;
      cfg.pwm_channel = 7;

      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }

    { // Touch — XPT2046 resistive, SPI shared with display
      auto cfg = _touch_instance.config();

      cfg.x_min      =  300;
      cfg.x_max      = 3900;
      cfg.y_min      =  400;
      cfg.y_max      = 3900;
      cfg.pin_int    =   -1;
      cfg.bus_shared =  true;
      cfg.offset_rotation = 0;

      cfg.spi_host = VSPI_HOST;
      cfg.freq = 1000000;
      cfg.pin_sclk = 18;
      cfg.pin_mosi = 23;
      cfg.pin_miso = 19;
      cfg.pin_cs   = 12;

      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }

    setPanel(&_panel_instance);
  }
};
