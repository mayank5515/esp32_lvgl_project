#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include "generated/ui.h" // Import code layout map generated from SquareLine
#include "ui_sequence.h"

#include <Wire.h>
#include "as5600.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128

#define TFT_MOSI_PIN 23
#define TFT_SCLK_PIN 18
#define TFT_CS_PIN 5
#define TFT_DC_PIN 2
#define TFT_RST_PIN 4

#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22

/*
======================================================
Display (MDT0154C3IX-SPI)

ESP32 GPIO23 -> TFT MOSI
ESP32 GPIO18 -> TFT SCLK
ESP32 GPIO5  -> TFT CS
ESP32 GPIO2  -> TFT DC
ESP32 GPIO4  -> TFT RST

======================================================
AS5600 (I2C)

ESP32 GPIO21 -> SDA
ESP32 GPIO22 -> SCL

ESP32 3V3    -> VCC
ESP32 GND    -> GND
======================================================
*/

TFT_eSPI tft = TFT_eSPI();
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors((uint16_t *)px_map, w * h, true);
  tft.endWrite();
  lv_display_flush_ready(disp);
}

void setup()
{
  Serial.begin(115200);

  Serial.println("System Boot");

  Wire.begin(
      I2C_SDA_PIN,
      I2C_SCL_PIN);

  if (AS5600_Init())
  {
    Serial.println("AS5600 detected");
  }
  else
  {
    Serial.println("AS5600 not detected");
    Serial.println("Expected if hardware is not connected");
  }

  tft.init();
  tft.setRotation(1);
  // NOTE: NEW CODE

  tft.fillScreen(TFT_BLACK);
  lv_init();

  lv_display_t *disp =
      lv_display_create(
          SCREEN_WIDTH,
          SCREEN_HEIGHT);

  lv_display_set_flush_cb(
      disp,
      my_disp_flush);

  lv_display_set_buffers(
      disp,
      draw_buf,
      NULL,
      sizeof(draw_buf),
      LV_DISPLAY_RENDER_MODE_PARTIAL);

  ui_init();
  ui_sequence_start();

  Serial.println("UI initialized");
}

void loop()
{
  lv_timer_handler(); // Updates display arrays and processes dynamic events asynchronously
  lv_tick_inc(5);     // ✅ THIS WAS MISSING
  delay(5);

  // Context sensor updates hook
  // static uint32_t trace_time = 0;
  // if (millis() - trace_time > 200)
  // {
  //   trace_time = millis();
  //   int sensor_reading = hallRead();

  //   // Target updating code dynamically mapped directly via SquareLine object handle keys
  //   // if (lv_screen_active() == ui_Screen_Run)
  //   // {
  //   //   char val_buf[16];
  //   //   snprintf(val_buf, sizeof(val_buf), "%d G", sensor_reading);
  //   //   lv_label_set_text(ui_Txt_Gauss, val_buf);
  //   //   lv_bar_set_value(ui_Gauge_Bar, abs(sensor_reading), LV_ANIM_ON);
  //   // }

  //   // REPLACED
  //   // Serial.println(sensor_reading);
  // }
}
