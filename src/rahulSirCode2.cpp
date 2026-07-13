// #include <Arduino.h>
// #include <lvgl.h>
// #include <TFT_eSPI.h>
// #include "generated/ui.h" // Import code layout map generated from SquareLine
// #include "ui_sequence.h"

// #include <Wire.h>
// #include "as5600.h"

// #define mS_Delay 5

// #define SCREEN_WIDTH 128
// #define SCREEN_HEIGHT 128

// #define TFT_MOSI_PIN 23
// #define TFT_SCLK_PIN 18
// #define TFT_CS_PIN 5
// #define TFT_DC_PIN 2
// #define TFT_RST_PIN 4

// #define I2C_SDA_PIN 21
// #define I2C_SCL_PIN 22

// #define LED_PIN 13

// #define LED_PWM_CHANNEL 0
// #define LED_PWM_FREQ 5000
// #define LED_PWM_RESOLUTION 8 // 0-255 duty //2^8

// #define MOTOR_IN1_PIN 14
// #define MOTOR_IN2_PIN 27

// #define MOTOR_FWD_CHANNEL 1
// #define MOTOR_REV_CHANNEL 2
// #define MOTOR_PWM_FREQ 5000
// #define MOTOR_PWM_RESOLUTION 8 // 0-255 duty //2^8

// #define FWD_STOP_BTN 25
// #define REV_STOP_BTN 26

// #define FWD_RAMP_UP_TIME 100
// #define FWD_RAMP_DOWN_TIME 50
// #define FWD_RUN_TIME 5000
// #define RVS_RAMP_UP_TIME 100
// #define RVS_RAMP_DOWN_TIME 50
// #define RVS_RUN_TIME 5000

// #define PAUSE_TIME 1000

// volatile bool forwardStopRequest = false;
// volatile bool reverseStopRequest = false;

// enum MotorState
// {
//     FORWARD_RAMP_UP,
//     FORWARD_RUN,
//     FORWARD_RAMP_DOWN,
//     PAUSE_BEFORE_REV,
//     REVERSE_RAMP_UP,
//     REVERSE_RUN,
//     REVERSE_RAMP_DOWN,
//     PAUSE_BEFORE_FWD
// };

// MotorState motorState = FORWARD_RAMP_UP;

// int motorDuty = 0;

// uint32_t stateTimer = 0;
// // uint32_t rampTimer = 0;
// static int brightness = 0;
// static int fadeAmount = 5;
// static uint32_t pwmTimer = 0;

// static uint32_t rampStartTime = 0;
// static bool rampActive = false;

// bool prevFwdBtn = HIGH;
// bool prevRevBtn = HIGH;

// /*
// ======================================================
// Display (MDT0154C3IX-SPI)

// ESP32 GPIO23 -> TFT MOSI
// ESP32 GPIO18 -> TFT SCLK
// ESP32 GPIO5  -> TFT CS
// ESP32 GPIO2  -> TFT DC
// ESP32 GPIO4  -> TFT RST

// ======================================================
// AS5600 (I2C)

// ESP32 GPIO21 -> SDA
// ESP32 GPIO22 -> SCL

// ESP32 3V3    -> VCC
// ESP32 GND    -> GND
// ======================================================
// */

// TFT_eSPI tft = TFT_eSPI();
// #define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
// uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
// {
//     uint32_t w = lv_area_get_width(area);
//     uint32_t h = lv_area_get_height(area);
//     tft.startWrite();
//     tft.setAddrWindow(area->x1, area->y1, w, h);
//     tft.pushColors((uint16_t *)px_map, w * h, true);
//     tft.endWrite();
//     lv_display_flush_ready(disp);
// }

// void checkButtons()
// {
//     bool fwdBtn = digitalRead(FWD_STOP_BTN);
//     bool revBtn = digitalRead(REV_STOP_BTN);

//     //--------------------------------------------------
//     // Forward stop button pressed
//     //--------------------------------------------------
//     if ((prevFwdBtn == HIGH) && (fwdBtn == LOW))
//     {
//         forwardStopRequest = true;

//         Serial.println("Forward Stop Request");
//     }

//     //--------------------------------------------------
//     // Reverse stop button pressed
//     //--------------------------------------------------
//     if ((prevRevBtn == HIGH) && (revBtn == LOW))
//     {
//         reverseStopRequest = true;

//         Serial.println("Reverse Stop Request");
//     }

//     prevFwdBtn = fwdBtn;
//     prevRevBtn = revBtn;
// }

// /*Forward Ramp Up 1sec ->Forward Run 5sec -> Forward Ramp Down    1 sec -> Pause 1 sec -> Reverse Ramp Up 1 sec ->
// Reverse Run 5sec -> Reverse Ramp Down 1sec -> Pause  1sec */
// void MotorControlTask()
// {
//     uint32_t now = millis();

//     switch (motorState)
//     {
//     case FORWARD_RAMP_UP:

//         //        digitalWrite(MOTOR_IN1_PIN, HIGH);
//         //        digitalWrite(MOTOR_IN2_PIN, LOW);

//         if (now - stateTimer >= FWD_RAMP_UP_TIME) // FWD_SOFT_START_TIME
//         {
//             // rampTimer = now;

//             if (motorDuty < 255)
//             {
//                 motorDuty += ((255 * mS_Delay) / FWD_RAMP_UP_TIME); // increase duty by 5% , -> 0 5 10 15

//                 ledcWrite(MOTOR_REV_CHANNEL, 0);
//                 ledcWrite(MOTOR_FWD_CHANNEL, motorDuty);
//             }
//             else
//             {
//                 Serial.println("Forward Full Speed");

//                 stateTimer = millis();
//                 ;
//                 motorState = FORWARD_RUN;
//             }
//         }
//         break;

//         //    case FORWARD_RUN:
//         //
//         //        if (now - stateTimer >= 5000) //5 secs later
//         //        {
//         //            motorState = FORWARD_RAMP_DOWN; //state changed
//         //        }
//         //        break;
//     case FORWARD_RUN:
//     {
//         //          motorForwardPWM(PWM_MAX);
//         if (forwardStopRequest)
//         {
//             forwardStopRequest = false;
//             motorState = FORWARD_RAMP_DOWN;
//             stateTimer = millis();
//             Serial.println("FORWARD_RAMP_DOWN triggered by GPIO25");
//         }
//         else if (now - stateTimer >= FWD_RUN_TIME)
//         {
//             motorState = FORWARD_RAMP_DOWN;
//             stateTimer = millis();
//         }
//     }
//     break;

//     case FORWARD_RAMP_DOWN:

//         if (now - stateTimer >= FWD_RAMP_DOWN_TIME) // every 20ms decelerate
//         {
//             // rampTimer = now;

//             if (motorDuty > 0)
//             {
//                 motorDuty -= ((255 * mS_Delay) / FWD_RAMP_DOWN_TIME);

//                 ledcWrite(MOTOR_REV_CHANNEL, 0);
//                 ledcWrite(MOTOR_FWD_CHANNEL, motorDuty);
//             }
//             else
//             {
//                 Serial.println("Forward Stop");

//                 stateTimer = millis();
//                 ;
//                 motorState = PAUSE_BEFORE_REV;
//             }
//         }
//         break;

//     case PAUSE_BEFORE_REV:

//         if (now - stateTimer >= PAUSE_TIME) // 1sec pause
//         {
//             motorState = REVERSE_RAMP_UP;
//         }
//         break;

//     case REVERSE_RAMP_UP:

//         //        digitalWrite(MOTOR_IN1_PIN, LOW);
//         //        digitalWrite(MOTOR_IN2_PIN, HIGH);

//         if (now - stateTimer >= RVS_RAMP_UP_TIME) // every 20ms ramp up in reverse
//         {
//             // rampTimer = now;

//             if (motorDuty < 255)
//             {
//                 motorDuty += ((255 * mS_Delay) / RVS_RAMP_UP_TIME);

//                 ledcWrite(MOTOR_REV_CHANNEL, motorDuty);
//                 ledcWrite(MOTOR_FWD_CHANNEL, 0);
//             }
//             else
//             {
//                 Serial.println("Reverse Full Speed");

//                 stateTimer = millis();
//                 ;
//                 motorState = REVERSE_RUN;
//             }
//         }
//         break;

//         //    case REVERSE_RUN:
//         //
//         //        if (now - stateTimer >= 5000) //after 5 sec
//         //        {
//         //            motorState = REVERSE_RAMP_DOWN;
//         //        }
//         //        break;
//     case REVERSE_RUN:
//     {
//         //          motorReversePWM(PWM_MAX);
//         if (reverseStopRequest)
//         {
//             reverseStopRequest = false;
//             motorState = REVERSE_RAMP_DOWN;
//             stateTimer = millis();
//             Serial.println("REVERSE_RAMP_DOWN triggered by GPIO26");
//         }
//         else if (now - stateTimer >= RVS_RUN_TIME)
//         {
//             motorState = REVERSE_RAMP_DOWN;
//             stateTimer = millis();
//         }
//     }
//     break;

//     case REVERSE_RAMP_DOWN:

//         if (now - stateTimer >= RVS_RAMP_DOWN_TIME)
//         {
//             // rampTimer = now;

//             if (motorDuty > 0)
//             {
//                 motorDuty -= ((255 * mS_Delay) / RVS_RAMP_DOWN_TIME);

//                 ledcWrite(MOTOR_REV_CHANNEL, motorDuty);
//                 ledcWrite(MOTOR_FWD_CHANNEL, 0);
//             }
//             else
//             {
//                 Serial.println("Reverse Stop");

//                 stateTimer = millis();
//                 ;
//                 motorState = PAUSE_BEFORE_FWD;
//             }
//         }
//         break;

//     case PAUSE_BEFORE_FWD:

//         if (now - stateTimer >= PAUSE_TIME)
//         {
//             motorState = FORWARD_RAMP_UP;
//         }

//         ledcWrite(MOTOR_REV_CHANNEL, 0);
//         ledcWrite(MOTOR_FWD_CHANNEL, 0);

//         break;
//     }
// }

// void setup()
// {
//     Serial.begin(115200);

//     // Serial.println("System Boot");
//     Serial.printf("System Boot");

//     // Configure PWM for LED brightness control
//     ledcSetup(
//         LED_PWM_CHANNEL,
//         LED_PWM_FREQ,
//         LED_PWM_RESOLUTION);

//     ledcAttachPin(
//         LED_PIN,
//         LED_PWM_CHANNEL);

//     // Start with LED OFF
//     ledcWrite(
//         LED_PWM_CHANNEL,
//         0);
//     ////////////////////////////////////////
//     pinMode(MOTOR_IN1_PIN, OUTPUT);
//     pinMode(MOTOR_IN2_PIN, OUTPUT);

//     pinMode(FWD_STOP_BTN, INPUT_PULLUP);
//     pinMode(REV_STOP_BTN, INPUT_PULLUP);

//     ledcSetup(MOTOR_FWD_CHANNEL, MOTOR_PWM_FREQ, MOTOR_PWM_RESOLUTION);
//     ledcSetup(MOTOR_REV_CHANNEL, MOTOR_PWM_FREQ, MOTOR_PWM_RESOLUTION);

//     ledcAttachPin(MOTOR_IN1_PIN, MOTOR_FWD_CHANNEL);

//     ledcAttachPin(MOTOR_IN2_PIN, MOTOR_REV_CHANNEL);

//     ledcWrite(MOTOR_FWD_CHANNEL, 0);
//     ledcWrite(MOTOR_REV_CHANNEL, 0);

//     digitalWrite(MOTOR_IN1_PIN, LOW);
//     digitalWrite(MOTOR_IN2_PIN, LOW);

//     Wire.begin(
//         I2C_SDA_PIN,
//         I2C_SCL_PIN);
//     //  Pressed = LOW
//     //  Released = HIGH

//     if (AS5600_Init())
//     {
//         // Serial.println("AS5600 detected");
//         Serial.printf("AS5600 detected");
//     }
//     else
//     {
//         //   Serial.println("AS5600 not detected");
//         //   Serial.println("Expected if hardware is not connected");
//         Serial.printf("AS5600 not detected");
//         Serial.printf("Expected if hardware is not connected\r\n\r\n");
//     }

//     tft.init();
//     tft.setRotation(1);
//     // NOTE: NEW CODE

//     tft.fillScreen(TFT_BLACK);
//     lv_init();

//     lv_display_t *disp =
//         lv_display_create(
//             SCREEN_WIDTH,
//             SCREEN_HEIGHT);

//     lv_display_set_flush_cb(
//         disp,
//         my_disp_flush);

//     lv_display_set_buffers(
//         disp,
//         draw_buf,
//         NULL,
//         sizeof(draw_buf),
//         LV_DISPLAY_RENDER_MODE_PARTIAL);

//     ui_init();
//     ui_sequence_start();

//     // Serial.println("UI initialized");
//     Serial.printf("UI initialized\r\n\r\n");
//     stateTimer = millis();
// }

// void loop()
// {
//     lv_tick_inc(mS_Delay); // ✅ THIS WAS MISSING //LVGL Tick counter , how much time has passed since timer_handler first scheduled
//     lv_timer_handler();    // Updates display arrays and processes dynamic events asynchronously // "UI Scheduler"
//     delay(mS_Delay);       // helps lvgl time synchronized with real time that
//     checkButtons();
//     MotorControlTask(); // gets called every 5ms
//     // updates PWM every 30ms // so brightness +=5 // 255/5 = 51 steps
//     // millis -> time since esp32 booted in ms
//     if (millis() - pwmTimer >= 30)
//     {
//         pwmTimer = millis();

//         // Start timing at beginning of ramp
//         if (brightness == 0)
//         {
//             rampStartTime = millis();
//             Serial.println("\n--- Starting PWM Ramp ---");
//         }

//         brightness += fadeAmount;

//         // Display current PWM duty and elapsed time
//         Serial.printf(
//             "[%6lu ms] Duty = %3d (%3d%%)\r\n",
//             millis(),
//             brightness,
//             map(brightness, 0, 255, 0, 100));

//         // Reached maximum duty
//         if (brightness >= 255)
//         {
//             Serial.printf(
//                 "Reached 255 duty in %lu ms\r\n\r\n",
//                 millis() - rampStartTime);

//             brightness = 255;
//             fadeAmount = -5;
//         }

//         // Reached minimum duty
//         if (brightness <= 0)
//         {
//             brightness = 0;
//             fadeAmount = 5;
//         }

//         ledcWrite(LED_PWM_CHANNEL, brightness);
//     }
// }
