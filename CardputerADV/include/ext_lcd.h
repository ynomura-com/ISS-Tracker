#pragma once
#include <M5GFX.h>
#include <lgfx/v1/panel/Panel_ST7789.hpp>
#include <lgfx/v1/platforms/esp32/Bus_SPI.hpp>
#include "config.h"

class ExtLCD : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 panel;
  lgfx::Bus_SPI bus;
  lgfx::Light_PWM light;
public:
  ExtLCD() {
    auto b = bus.config();
    b.spi_host = SPI2_HOST;   // 内蔵LCDとは別のSPI
    b.freq_write = 40000000;
    b.pin_sclk = PIN_SCK; b.pin_mosi = PIN_MOSI; b.pin_miso = -1; b.pin_dc = PIN_DC;
    bus.config(b);
    panel.setBus(&bus);
    auto p = panel.config();
    p.pin_cs = PIN_CS; p.pin_rst = PIN_RST;
    p.panel_width = 240; p.panel_height = 320;
    p.invert = LCD_INVERT;
    p.readable = false;
    panel.config(p);
    auto l = light.config();
    l.pin_bl = PIN_BL; l.pwm_channel = 5;
    light.config(l);
    panel.setLight(&light);
    setPanel(&panel);
  }
};
