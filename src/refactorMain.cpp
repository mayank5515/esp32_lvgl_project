

/*
======================================================
Display (MDT0154C3IX-SPI)

GPIO23 -> TFT MOSI
GPIO18 -> TFT SCLK
GPIO5  -> TFT CS
GPIO2  -> TFT DC
GPIO4  -> TFT RST

======================================================
ESP32 3V3    -> VCC
ESP32 GND    -> GND


--> AS5600 (I2C)

GPIO21 -> SDA
GPIO22 -> SCL

--> MMC5603 (I2C)

GPIOXX -> SDA
GPIOXX -> SCL


--> MOTOR (PWM)

GPIO14        -> MOTOR_IN1_PIN
GPIO27        -> MOTOR_IN2_PIN

--> HX711 LOAD CELL

GPIO16        -> HX711 DATA PIN
GPIO17        -> HX711 CLOCK PIN

BUTTONS
GPIO32        -> ANVIL BUTTON PIN
GPIO13        -> LOCK BUTTON PIN
GPIO33        -> FIRE BUTTON PIN
GPIO25        -> FWD STOP BTN PIN
GPIO26        -> REV STOP BTN PIN


======================================================
*/

/* -> Btn Driven flow for screen we have three buttons , button 1,2 & 3
-- Button 1 (anvilBtn) is responsbile for showing anvil attached pop-up screen
-- Button 2 (lockBtn) is responsbile for locking the lock icon at the top of marker and freezing the marker and anvil then and there
OLD LOGIC(Not part of refactor): -- Button 3 will check if marker and anvil are locked then it will display the firing complete screen for 2 secs and then reset the state of anvil and marker and lock icon and move back to screen 2
NEW LOGIC (Part of refactored code): -- Button 3 is fireBtn will handle MGB only
IMP NOTE: Firing button will handle the firing of the motor and is not dependent on firing of the lockBtn being done before pressing the fireBtn , Fire Btn will handle MGB Motor only !!
*/

// THESE MACROS REPRESENT MODULE
// #define ENABLE_AS5600_ENCODER
// #define ENABLE_MMC5603_MAGNETOMETER
// #define ENABLE_MGB_MOTOR
#define ENABLE_UI_DISPLAY
// #define ENABLE_AS5600_ENCODER

/* Automatically use the standalone UI demo when AS5600 is not enabled. */
#if defined(ENABLE_UI_DISPLAY) && !defined(ENABLE_AS5600_ENCODER)
#define ENABLE_UI_DEMO
#endif
// #define ENABLE_HX711_LOAD_CELL

#include <Arduino.h>

#if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)
#include <lvgl.h>
#include <TFT_eSPI.h>
#include "generated/ui.h" // Import code layout map generated from SquareLine
#endif

#if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)
#include "screen_sequence.h"
#endif

#ifdef ENABLE_AS5600_ENCODER
#include "sensor.h" //abstraction over as5600
#include "as5600.h"
#endif

#if defined(ENABLE_AS5600_ENCODER) || defined(ENABLE_MMC5603_MAGNETOMETER)
#include <Wire.h>
#endif

#ifdef ENABLE_MMC5603_MAGNETOMETER
#include "mmc5603.h"
#endif

#ifdef ENABLE_MGB_MOTOR
#include "motor.h"
#endif

#ifdef ENABLE_HX711_LOAD_CELL
#include "hx711.h"
#endif

//--------------------------------------------------------------------
// UI MODULE
//--------------------------------------------------------------------
#ifdef ENABLE_UI_DISPLAY
#define mS_Delay 20

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128

#define TFT_MOSI_PIN 23
#define TFT_SCLK_PIN 18
#define TFT_CS_PIN 5
#define TFT_DC_PIN 2
#define TFT_RST_PIN 4

#define ANVIL_BUTTON_PIN 32
#define LOCK_BUTTON_PIN 13 // changed from 33 to 13
#endif

//--------------------------------------------------------------------
// ENCODER
//--------------------------------------------------------------------
#ifdef ENABLE_AS5600_ENCODER
// /* HALL EFFECT SENSOR */
#define AS5600_SDA_PIN 21
#define AS5600_SCL_PIN 22
#endif

#ifdef ENABLE_MMC5603_MAGNETOMETER
#define MMC5603_SDA_PIN 27
#define MMC5603_SCL_PIN 14
#endif

#ifdef ENABLE_MGB_MOTOR
#define FWD_STOP_BTN 25
#define REV_STOP_BTN 26
#define FIRE_BUTTON_PIN 33 // used for firing motor
#endif

#ifdef ENABLE_HX711_LOAD_CELL
#define HX711_DATA_PIN 16
#define HX711_CLOCK_PIN 17
// Example calibration factor from the original HX711 Arduino example.
// IMPORTANT: 2280 is NOT guaranteed to be correct for your load cell.
// Replace this after calibrating your actual load cell with a known weight.
// #define HX711_CALIBRATION_FACTOR 2280.0f
#define HX711_CALIBRATION_FACTOR 0.75f
#define MY_FACTOR 1.33f
#endif

//----------------------------------------------------
// UI MODULE
//----------------------------------------------------
#if defined(ENABLE_UI_DISPLAY) && !defined(ENABLE_UI_DEMO)

bool prevAnvilBtn = HIGH;
bool prevLockBtn = HIGH;

static uint32_t sensorUpdateTimer = 0;

// handles btn inputs for UI , anvilBtn & lockBtn
void UI_ProcessButtons()
{
    bool anvilBtn = digitalRead(ANVIL_BUTTON_PIN);
    bool lockBtn = digitalRead(LOCK_BUTTON_PIN);

    if ((prevAnvilBtn == HIGH) &&
        (anvilBtn == LOW))
    {
        screen_sequence_show_anvil_popup();
    }

    if ((prevLockBtn == HIGH) &&
        (lockBtn == LOW))
    {
        screen_sequence_lock_position();
    }

    prevAnvilBtn = anvilBtn;
    prevLockBtn = lockBtn;
}

#endif

//----------------------------------------------------
// MMC5603 MODULE
//----------------------------------------------------
#ifdef ENABLE_MMC5603_MAGNETOMETER

TwoWire MMC5603_I2C = TwoWire(1); // bus num

MMC5603 mmc5603(MMC5603_I2C);

// Latest MMC5603 values
int32_t g_MMC5603_X = 0;
int32_t g_MMC5603_Y = 0;
int32_t g_MMC5603_Z = 0;

// Initialization
void MMC5603_ModuleInit()
{
    MMC5603_I2C.begin(MMC5603_SDA_PIN, MMC5603_SCL_PIN);
    if (mmc5603.begin())
    {
        Serial.println("MMC5603 detected");
    }
    else
    {
        Serial.println("MMC5603 not detected");
    }
}

// Periodic MMC5603 task
void MMC5603_ModuleTask()
{
    static uint32_t mmc5603Timer = 0;

    // Read every 100 ms
    if (millis() - mmc5603Timer < 100)
    {
        return;
    }

    mmc5603Timer = millis();

    int32_t x;
    int32_t y;
    int32_t z;

    if (mmc5603.readMagnetometer(x, y, z))
    {
        g_MMC5603_X = x;
        g_MMC5603_Y = y;
        g_MMC5603_Z = z;

        Serial.printf(
            "MMC5603 | X: %ld | Y: %ld | Z: %ld\n",
            (long)g_MMC5603_X,
            (long)g_MMC5603_Y,
            (long)g_MMC5603_Z);
    }
    else
    {
        Serial.println("MMC5603 read failed");
    }
}

#endif

//----------------------------------------------------
// MOTOR MODULE
//----------------------------------------------------
#ifdef ENABLE_MGB_MOTOR

bool prevFwdBtn = HIGH;
bool prevRevBtn = HIGH;
bool prevFireBtn = HIGH;
// handles btn inputs for Motor
void Motor_ProcessButtons()
{
    bool fwdBtn = digitalRead(FWD_STOP_BTN);
    bool revBtn = digitalRead(REV_STOP_BTN);
    bool fireBtn = digitalRead(FIRE_BUTTON_PIN);

    if ((prevFwdBtn == HIGH) &&
        (fwdBtn == LOW))
    {
        Motor_RequestForwardStop();
    }

    if ((prevRevBtn == HIGH) &&
        (revBtn == LOW))
    {
        Motor_RequestReverseStop();
    }

    if ((prevFireBtn == HIGH) &&
        (fireBtn == LOW))
    {
        if (Motor_IsIdle())
        {
            Motor_StartFiring();
        }
    }
    prevFwdBtn = fwdBtn;
    prevRevBtn = revBtn;
    prevFireBtn = fireBtn;
}
#endif

//----------------------------------------------------
// HX711 MODULE
//----------------------------------------------------
#ifdef ENABLE_HX711_LOAD_CELL

HX711 loadCell;
// runs loadcell.begin and run_setup_example

// Function prototypes
float HX711_GetValue(uint8_t samples);
void HX711_RunSetupExample();
void HX711_ModuleInit();
void HX711_ModuleTask();

void HX711_ModuleInit()
{
    loadCell.begin(
        HX711_DATA_PIN,
        HX711_CLOCK_PIN);

    Serial.println("HX711 initialized");

    HX711_RunSetupExample();
}

void HX711_ModuleTask()
{
    static uint32_t hx711Timer = 0;

    if (millis() - hx711Timer < 1000) // prints once per second
        return;

    hx711Timer = millis();

    if (!loadCell.isReady())
    {
        return;
    }

    float raw = loadCell.read();
    float offset = loadCell.getOffset();
    float adjusted = raw - offset;
    float lbf =
        (adjusted / 1000.0f) * MY_FACTOR;

    Serial.printf(
        "Raw: %.2f | Offset: %.2f | Adjusted: %.2f | LBF: %.2f\n",
        raw,
        offset,
        adjusted,
        lbf);
}
#endif

//----------------------------------------------------
// AS5600 MODULE
//----------------------------------------------------
#ifdef ENABLE_AS5600_ENCODER
float g_PositionMM = 0;
// sets i2c pins & runs as5600_init()
void AS5600_ModuleInit()
{
    Wire.begin(
        AS5600_SDA_PIN,
        AS5600_SCL_PIN);

    if (AS5600_Init())
    {
        Serial.println("AS5600 detected");
    }
    else
    {
        Serial.println("AS5600 not detected");
    }
}
// stores encoder sensor value in new_position_mm into g_PositionMM variable
void AS5600_ModuleTask()
{
    g_PositionMM = Sensor_GetPositionMM();
}

#endif

#if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)

TFT_eSPI tft = TFT_eSPI();
#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
// LVGL partial frame buf**r used for display rendering
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

/**************************
 * @brief LVGL display flush callback.
 *
 * Called by LVGL whenever a portion of the screen needs to be updated.
 * Transfers pixel buffer data from LVGL to the TFT display using SPI.
 *
 * @param disp    LVGL display instance
 * @param area    Area of screen to update
 * @param px_map  Pixel data generated by LVGL
 **************************/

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

#endif

/**************************
 * @brief System initialization.
 *
 * Initializes:
 *  - Serial debug interface
 *  - GPIOs
 *  - PWM channels
 *  - Button inputs
 *  - I2C bus
 *  - AS5600 encoder
 *  - TFT display
 *  - LVGL graphics library
 *  - SquareLine generated UI
 **************************/

/**
 * @brief Get the HX711 value after subtracting the tare offset.
 *
 * This is equivalent to the original HX711 library's get_value(samples):
 *     average raw ADC reading - tare offset
 *
 * It is still a RAW HX711 value. It is not grams/kg until a scale factor
 * has been applied.
 */

#ifdef ENABLE_HX711_LOAD_CELL
float HX711_GetValue(uint8_t samples)
{
    if (samples == 0)
    {
        return 0.0f;
    }

    return static_cast<float>(
        loadCell.readAverage(samples) - loadCell.getOffset());
}
/**
 * @brief Demonstrate the different HX711 readings used by the original
 * Arduino HX711 example.
 *
 * This is intended as a startup diagnostic/calibration demonstration.
 * It prints:
 *   1. One raw ADC reading
 *   2. Average of 20 raw readings
 *   3. Average of 5 readings minus tare offset
 *   4. Calibrated units using the configured scale factor
 */
void HX711_RunSetupExample()
{
    Serial.println();
    Serial.println("========================================");
    Serial.println("HX711 Demo");
    Serial.println("Initializing the scale");
    Serial.println("========================================");

    // The HX711 is already initialized in setup() with begin().
    // Check that the ADC has produced a conversion before reading it.
    if (!loadCell.waitReady(1000))
    {
        Serial.println("HX711 not ready during initialization.");
        return;
    }

    Serial.println("Before setting up the scale:");

    // Equivalent to scale.read():
    // Reads ONE raw 24-bit ADC conversion from the HX711.
    Serial.print("read:                 ");
    Serial.println(loadCell.read());

    // Equivalent to scale.read_average(20):
    // Reads 20 conversions and returns their arithmetic average.
    Serial.print("read average (20):    ");
    Serial.println(loadCell.readAverage(20));

    // Equivalent to scale.get_value(5):
    // Average 5 raw readings and subtract the tare offset.
    // Tare has not been performed yet, so the offset is initially 0.
    Serial.print("get value (5):        ");
    Serial.println(HX711_GetValue(5));

    // Equivalent to scale.get_units(5):
    // (average raw reading - tare offset) / calibration factor.
    //
    // At this point the scale factor has not been calibrated yet, so the
    // result is only meaningful after setScale() is given a real factor.
    Serial.print("get units (5):        ");
    Serial.println(loadCell.getUnits(5), 1);

    // Equivalent to scale.set_scale(2280.f).
    // 2280 is ONLY the factor from the original example.
    // You MUST replace it after calibrating your own load cell.
    loadCell.setScale(HX711_CALIBRATION_FACTOR);

    // Equivalent to scale.tare():
    // Reads several samples with no load applied and stores the average
    // as the zero/reference offset.
    if (loadCell.tare(10))
    {
        Serial.println("Tare completed successfully.");
    }
    else
    {
        Serial.println("Tare failed: HX711 was not ready.");
    }

    Serial.println();
    Serial.println("After setting up the scale:");

    // One raw ADC reading after tare.
    Serial.print("read:                 ");
    Serial.println(loadCell.read());

    // Average of 20 raw ADC readings after tare.
    Serial.print("read average (20):    ");
    Serial.println(loadCell.readAverage(20));

    // Average of 5 raw readings minus the tare offset.
    Serial.print("get value (5):        ");
    Serial.println(HX711_GetValue(5));

    // Average of 5 readings minus tare, divided by calibration factor.
    Serial.print("get units (5):        ");
    Serial.println(loadCell.getUnits(5), 1);

    Serial.println();
    Serial.println("HX711 setup example complete.");
    Serial.println("Readings will now be printed from loop().");
    Serial.println("========================================");
    Serial.println();
}
#endif

void setup()
{

    Serial.begin(115200);
    Serial.print("System Boot \r\n");
#if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)
    tft.init();
    tft.setRotation(1);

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

    pinMode(
        ANVIL_BUTTON_PIN,
        INPUT_PULLUP);

    pinMode(
        LOCK_BUTTON_PIN,
        INPUT_PULLUP);

#ifdef ENABLE_UI_DEMO
    screen_sequence_start_demo();
#else
    screen_sequence_start();
#endif

    Serial.printf("UI initialized\r\n\r\n");

#endif

#ifdef ENABLE_MGB_MOTOR

    pinMode(
        FWD_STOP_BTN,
        INPUT_PULLUP);

    pinMode(
        REV_STOP_BTN,
        INPUT_PULLUP);

    pinMode(
        FIRE_BUTTON_PIN,
        INPUT_PULLUP);

    Motor_Init();

#endif

#ifdef ENABLE_AS5600_ENCODER

    AS5600_ModuleInit();
#endif

#ifdef ENABLE_MMC5603_MAGNETOMETER

    MMC5603_ModuleInit();

#endif

#ifdef ENABLE_HX711_LOAD_CELL
    HX711_ModuleInit();
#endif

    Serial.println("System Initialized");
}

/**************************
 * @brief Main application loop.
 *
 * Periodically updates:
 *  - LVGL timing and UI tasks
 *  - Button monitoring
 *  - Motor control state machine
 **************************/

void loop()
{
#ifdef ENABLE_UI_DISPLAY
    lv_tick_inc(mS_Delay); // ✅ THIS WAS MISSING //LVGL Tick counter , how much time has passed since timer_handler first scheduled
    lv_timer_handler();    // Updates display arrays and processes dynamic events asynchronously // "UI Scheduler"
    delay(mS_Delay);       // helps lvgl time synchronized with real time that

#ifndef ENABLE_UI_DEMO
    UI_ProcessButtons();

    if (screen_sequence_is_sensor_tracking_enabled())
    {
#ifdef ENABLE_AS5600_ENCODER
        if (millis() - sensorUpdateTimer >= 75)
        {
            sensorUpdateTimer = millis();
            screen_sequence_update_position(
                Sensor_GetPositionMM());
        }
#endif
    }
#endif

#endif

#ifdef ENABLE_MGB_MOTOR

    Motor_ProcessButtons();
    Motor_Task();
    if (Motor_IsCycleCompleted())
    {
        Motor_ClearCycleCompleted();
    }

#endif

#ifdef ENABLE_AS5600_ENCODER

    AS5600_ModuleTask();

#endif

#ifdef ENABLE_MMC5603_MAGNETOMETER

    MMC5603_ModuleTask();

#endif

#ifdef ENABLE_HX711_LOAD_CELL

    HX711_ModuleTask();

#endif
}

/*
 * IMPORTANT:
 * The original HX711 example powers the ADC down for 5 seconds:
 *
 *     scale.power_down();
 *     delay(5000);
 *     scale.power_up();
 *
 * We are NOT doing that here because this main.cpp also controls:
 *   - LVGL
 *   - TFT
 *   - buttons
 *   - motor state machine
 *
 * A blocking 5-second delay would stop those parts of your application.
 *
 * If you specifically want to test power-down later, do it separately.
 */

// /*
// ======================================================
// Display (MDT0154C3IX-SPI)

// GPIO23 -> TFT MOSI
// GPIO18 -> TFT SCLK
// GPIO5  -> TFT CS
// GPIO2  -> TFT DC
// GPIO4  -> TFT RST

// ======================================================
// ESP32 3V3    -> VCC
// ESP32 GND    -> GND

// --> AS5600 (I2C)

// GPIO21 -> SDA
// GPIO22 -> SCL

// --> MMC5603 (I2C)

// GPIOXX -> SDA
// GPIOXX -> SCL

// --> MOTOR (PWM)

// GPIO14        -> MOTOR_IN1_PIN
// GPIO27        -> MOTOR_IN2_PIN

// --> HX711 LOAD CELL

// GPIO16        -> HX711 DATA PIN
// GPIO17        -> HX711 CLOCK PIN

// BUTTONS
// GPIO32        -> ANVIL BUTTON PIN
// GPIO13        -> LOCK BUTTON PIN
// GPIO33        -> FIRE BUTTON PIN
// GPIO25        -> FWD STOP BTN PIN
// GPIO26        -> REV STOP BTN PIN

// ======================================================
// */

// /* -> Btn Driven flow for screen we have three buttons , button 1,2 & 3
// -- Button 1 (anvilBtn) is responsbile for showing anvil attached pop-up screen
// -- Button 2 (lockBtn) is responsbile for locking the lock icon at the top of marker and freezing the marker and anvil then and there
// OLD LOGIC(Not part of refactor): -- Button 3 will check if marker and anvil are locked then it will display the firing complete screen for 2 secs and then reset the state of anvil and marker and lock icon and move back to screen 2
// NEW LOGIC (Part of refactored code): -- Button 3 is fireBtn will handle MGB only
// IMP NOTE: Firing button will handle the firing of the motor and is not dependent on firing of the lockBtn being done before pressing the fireBtn , Fire Btn will handle MGB Motor only !!
// */

// // THESE MACROS REPRESENT MODULE
// // #define ENABLE_AS5600_ENCODER
// // #define ENABLE_MMC5603_MAGNETOMETER
// // #define ENABLE_MGB_MOTOR
// #define ENABLE_UI_DISPLAY
// #define ENABLE_UI_DEMO
// // #define ENABLE_HX711_LOAD_CELL

// #include <Arduino.h>

// #if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)
// #include <lvgl.h>
// #include <TFT_eSPI.h>
// #include "generated/ui.h" // Import code layout map generated from SquareLine
// #endif

// #ifndef ENABLE_UI_DISPLAY
// #include "screen_sequence.h"
// #endif

// #ifndef ENABLE_UI_DEMO
// #include "ui_sequence.h"
// #endif

// #ifdef ENABLE_AS5600_ENCODER
// #include "sensor.h" //abstraction over as5600
// #include "as5600.h"
// #endif

// #if defined(ENABLE_AS5600_ENCODER) || defined(ENABLE_MMC5603_MAGNETOMETER)
// #include <Wire.h>
// #endif

// #ifdef ENABLE_MMC5603_MAGNETOMETER
// #include "mmc5603.h"
// #endif

// #ifdef ENABLE_MGB_MOTOR
// #include "motor.h"
// #endif

// #ifdef ENABLE_HX711_LOAD_CELL
// #include "hx711.h"
// #endif

// //--------------------------------------------------------------------
// // UI MODULE
// //--------------------------------------------------------------------
// #ifdef ENABLE_UI_DISPLAY
// #define mS_Delay 20

// #define SCREEN_WIDTH 128
// #define SCREEN_HEIGHT 128

// #define TFT_MOSI_PIN 23
// #define TFT_SCLK_PIN 18
// #define TFT_CS_PIN 5
// #define TFT_DC_PIN 2
// #define TFT_RST_PIN 4

// #define ANVIL_BUTTON_PIN 32
// #define LOCK_BUTTON_PIN 13 // changed from 33 to 13
// #endif

// //--------------------------------------------------------------------
// // ENCODER
// //--------------------------------------------------------------------
// #ifdef ENABLE_AS5600_ENCODER
// // /* HALL EFFECT SENSOR */
// #define AS5600_SDA_PIN 21
// #define AS5600_SCL_PIN 22
// #endif

// #ifdef ENABLE_MMC5603_MAGNETOMETER
// #define MMC5603_SDA_PIN 27
// #define MMC5603_SCL_PIN 14
// #endif

// #ifdef ENABLE_MGB_MOTOR
// #define FWD_STOP_BTN 25
// #define REV_STOP_BTN 26
// #define FIRE_BUTTON_PIN 33 // used for firing motor
// #endif

// #ifdef ENABLE_HX711_LOAD_CELL
// #define HX711_DATA_PIN 16
// #define HX711_CLOCK_PIN 17
// // Example calibration factor from the original HX711 Arduino example.
// // IMPORTANT: 2280 is NOT guaranteed to be correct for your load cell.
// // Replace this after calibrating your actual load cell with a known weight.
// // #define HX711_CALIBRATION_FACTOR 2280.0f
// #define HX711_CALIBRATION_FACTOR 0.75f
// #define MY_FACTOR 1.33f
// #endif

// //----------------------------------------------------
// // UI MODULE
// //----------------------------------------------------
// #ifdef ENABLE_UI_DISPLAY

// bool prevAnvilBtn = HIGH;
// bool prevLockBtn = HIGH;

// static uint32_t sensorUpdateTimer = 0;

// // handles btn inputs for UI , anvilBtn & lockBtn
// void UI_ProcessButtons()
// {
//     bool anvilBtn = digitalRead(ANVIL_BUTTON_PIN);
//     bool lockBtn = digitalRead(LOCK_BUTTON_PIN);

//     if ((prevAnvilBtn == HIGH) &&
//         (anvilBtn == LOW))
//     {
//         screen_sequence_show_anvil_popup();
//     }

//     if ((prevLockBtn == HIGH) &&
//         (lockBtn == LOW))
//     {
//         screen_sequence_lock_position();
//     }

//     prevAnvilBtn = anvilBtn;
//     prevLockBtn = lockBtn;
// }

// #endif

// //----------------------------------------------------
// // MMC5603 MODULE
// //----------------------------------------------------
// #ifdef ENABLE_MMC5603_MAGNETOMETER

// TwoWire MMC5603_I2C = TwoWire(1); // bus num

// MMC5603 mmc5603(MMC5603_I2C);

// // Latest MMC5603 values
// int32_t g_MMC5603_X = 0;
// int32_t g_MMC5603_Y = 0;
// int32_t g_MMC5603_Z = 0;

// // Initialization
// void MMC5603_ModuleInit()
// {
//     MMC5603_I2C.begin(MMC5603_SDA_PIN, MMC5603_SCL_PIN);
//     if (mmc5603.begin())
//     {
//         Serial.println("MMC5603 detected");
//     }
//     else
//     {
//         Serial.println("MMC5603 not detected");
//     }
// }

// // Periodic MMC5603 task
// void MMC5603_ModuleTask()
// {
//     static uint32_t mmc5603Timer = 0;

//     // Read every 100 ms
//     if (millis() - mmc5603Timer < 100)
//     {
//         return;
//     }

//     mmc5603Timer = millis();

//     int32_t x;
//     int32_t y;
//     int32_t z;

//     if (mmc5603.readMagnetometer(x, y, z))
//     {
//         g_MMC5603_X = x;
//         g_MMC5603_Y = y;
//         g_MMC5603_Z = z;

//         Serial.printf(
//             "MMC5603 | X: %ld | Y: %ld | Z: %ld\n",
//             (long)g_MMC5603_X,
//             (long)g_MMC5603_Y,
//             (long)g_MMC5603_Z);
//     }
//     else
//     {
//         Serial.println("MMC5603 read failed");
//     }
// }

// #endif

// //----------------------------------------------------
// // MOTOR MODULE
// //----------------------------------------------------
// #ifdef ENABLE_MGB_MOTOR

// bool prevFwdBtn = HIGH;
// bool prevRevBtn = HIGH;
// bool prevFireBtn = HIGH;
// // handles btn inputs for Motor
// void Motor_ProcessButtons()
// {
//     bool fwdBtn = digitalRead(FWD_STOP_BTN);
//     bool revBtn = digitalRead(REV_STOP_BTN);
//     bool fireBtn = digitalRead(FIRE_BUTTON_PIN);

//     if ((prevFwdBtn == HIGH) &&
//         (fwdBtn == LOW))
//     {
//         Motor_RequestForwardStop();
//     }

//     if ((prevRevBtn == HIGH) &&
//         (revBtn == LOW))
//     {
//         Motor_RequestReverseStop();
//     }

//     if ((prevFireBtn == HIGH) &&
//         (fireBtn == LOW))
//     {
//         if (Motor_IsIdle())
//         {
//             Motor_StartFiring();
//         }
//     }
//     prevFwdBtn = fwdBtn;
//     prevRevBtn = revBtn;
//     prevFireBtn = fireBtn;
// }
// #endif

// //----------------------------------------------------
// // HX711 MODULE
// //----------------------------------------------------
// #ifdef ENABLE_HX711_LOAD_CELL

// HX711 loadCell;
// // runs loadcell.begin and run_setup_example

// // Function prototypes
// float HX711_GetValue(uint8_t samples);
// void HX711_RunSetupExample();
// void HX711_ModuleInit();
// void HX711_ModuleTask();

// void HX711_ModuleInit()
// {
//     loadCell.begin(
//         HX711_DATA_PIN,
//         HX711_CLOCK_PIN);

//     Serial.println("HX711 initialized");

//     HX711_RunSetupExample();
// }

// void HX711_ModuleTask()
// {
//     static uint32_t hx711Timer = 0;

//     if (millis() - hx711Timer < 1000) // prints once per second
//         return;

//     hx711Timer = millis();

//     if (!loadCell.isReady())
//     {
//         return;
//     }

//     float raw = loadCell.read();
//     float offset = loadCell.getOffset();
//     float adjusted = raw - offset;
//     float lbf =
//         (adjusted / 1000.0f) * MY_FACTOR;

//     Serial.printf(
//         "Raw: %.2f | Offset: %.2f | Adjusted: %.2f | LBF: %.2f\n",
//         raw,
//         offset,
//         adjusted,
//         lbf);
// }
// #endif

// //----------------------------------------------------
// // AS5600 MODULE
// //----------------------------------------------------
// #ifdef ENABLE_AS5600_ENCODER
// float g_PositionMM = 0;
// // sets i2c pins & runs as5600_init()
// void AS5600_ModuleInit()
// {
//     Wire.begin(
//         AS5600_SDA_PIN,
//         AS5600_SCL_PIN);

//     if (AS5600_Init())
//     {
//         Serial.println("AS5600 detected");
//     }
//     else
//     {
//         Serial.println("AS5600 not detected");
//     }
// }
// // stores encoder sensor value in new_position_mm into g_PositionMM variable
// void AS5600_ModuleTask()
// {
//     g_PositionMM = Sensor_GetPositionMM();
// }

// #endif

// #if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)

// TFT_eSPI tft = TFT_eSPI();
// #define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
// // LVGL partial frame buf**r used for display rendering
// uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// /**************************
//  * @brief LVGL display flush callback.
//  *
//  * Called by LVGL whenever a portion of the screen needs to be updated.
//  * Transfers pixel buffer data from LVGL to the TFT display using SPI.
//  *
//  * @param disp    LVGL display instance
//  * @param area    Area of screen to update
//  * @param px_map  Pixel data generated by LVGL
//  **************************/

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

// #endif

// /**************************
//  * @brief System initialization.
//  *
//  * Initializes:
//  *  - Serial debug interface
//  *  - GPIOs
//  *  - PWM channels
//  *  - Button inputs
//  *  - I2C bus
//  *  - AS5600 encoder
//  *  - TFT display
//  *  - LVGL graphics library
//  *  - SquareLine generated UI
//  **************************/

// /**
//  * @brief Get the HX711 value after subtracting the tare offset.
//  *
//  * This is equivalent to the original HX711 library's get_value(samples):
//  *     average raw ADC reading - tare offset
//  *
//  * It is still a RAW HX711 value. It is not grams/kg until a scale factor
//  * has been applied.
//  */

// #ifdef ENABLE_HX711_LOAD_CELL
// float HX711_GetValue(uint8_t samples)
// {
//     if (samples == 0)
//     {
//         return 0.0f;
//     }

//     return static_cast<float>(
//         loadCell.readAverage(samples) - loadCell.getOffset());
// }
// /**
//  * @brief Demonstrate the different HX711 readings used by the original
//  * Arduino HX711 example.
//  *
//  * This is intended as a startup diagnostic/calibration demonstration.
//  * It prints:
//  *   1. One raw ADC reading
//  *   2. Average of 20 raw readings
//  *   3. Average of 5 readings minus tare offset
//  *   4. Calibrated units using the configured scale factor
//  */
// void HX711_RunSetupExample()
// {
//     Serial.println();
//     Serial.println("========================================");
//     Serial.println("HX711 Demo");
//     Serial.println("Initializing the scale");
//     Serial.println("========================================");

//     // The HX711 is already initialized in setup() with begin().
//     // Check that the ADC has produced a conversion before reading it.
//     if (!loadCell.waitReady(1000))
//     {
//         Serial.println("HX711 not ready during initialization.");
//         return;
//     }

//     Serial.println("Before setting up the scale:");

//     // Equivalent to scale.read():
//     // Reads ONE raw 24-bit ADC conversion from the HX711.
//     Serial.print("read:                 ");
//     Serial.println(loadCell.read());

//     // Equivalent to scale.read_average(20):
//     // Reads 20 conversions and returns their arithmetic average.
//     Serial.print("read average (20):    ");
//     Serial.println(loadCell.readAverage(20));

//     // Equivalent to scale.get_value(5):
//     // Average 5 raw readings and subtract the tare offset.
//     // Tare has not been performed yet, so the offset is initially 0.
//     Serial.print("get value (5):        ");
//     Serial.println(HX711_GetValue(5));

//     // Equivalent to scale.get_units(5):
//     // (average raw reading - tare offset) / calibration factor.
//     //
//     // At this point the scale factor has not been calibrated yet, so the
//     // result is only meaningful after setScale() is given a real factor.
//     Serial.print("get units (5):        ");
//     Serial.println(loadCell.getUnits(5), 1);

//     // Equivalent to scale.set_scale(2280.f).
//     // 2280 is ONLY the factor from the original example.
//     // You MUST replace it after calibrating your own load cell.
//     loadCell.setScale(HX711_CALIBRATION_FACTOR);

//     // Equivalent to scale.tare():
//     // Reads several samples with no load applied and stores the average
//     // as the zero/reference offset.
//     if (loadCell.tare(10))
//     {
//         Serial.println("Tare completed successfully.");
//     }
//     else
//     {
//         Serial.println("Tare failed: HX711 was not ready.");
//     }

//     Serial.println();
//     Serial.println("After setting up the scale:");

//     // One raw ADC reading after tare.
//     Serial.print("read:                 ");
//     Serial.println(loadCell.read());

//     // Average of 20 raw ADC readings after tare.
//     Serial.print("read average (20):    ");
//     Serial.println(loadCell.readAverage(20));

//     // Average of 5 raw readings minus the tare offset.
//     Serial.print("get value (5):        ");
//     Serial.println(HX711_GetValue(5));

//     // Average of 5 readings minus tare, divided by calibration factor.
//     Serial.print("get units (5):        ");
//     Serial.println(loadCell.getUnits(5), 1);

//     Serial.println();
//     Serial.println("HX711 setup example complete.");
//     Serial.println("Readings will now be printed from loop().");
//     Serial.println("========================================");
//     Serial.println();
// }
// #endif

// void setup()
// {

//     Serial.begin(115200);
//     Serial.print("System Boot \r\n");
// #if defined(ENABLE_UI_DISPLAY) || defined(ENABLE_UI_DEMO)
//     tft.init();
//     tft.setRotation(1);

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

//     pinMode(
//         ANVIL_BUTTON_PIN,
//         INPUT_PULLUP);

//     pinMode(
//         LOCK_BUTTON_PIN,
//         INPUT_PULLUP);

//     screen_sequence_start();

//     Serial.printf("UI initialized\r\n\r\n");

// #endif

// #ifdef ENABLE_MGB_MOTOR

//     pinMode(
//         FWD_STOP_BTN,
//         INPUT_PULLUP);

//     pinMode(
//         REV_STOP_BTN,
//         INPUT_PULLUP);

//     pinMode(
//         FIRE_BUTTON_PIN,
//         INPUT_PULLUP);

//     Motor_Init();

// #endif

// #ifdef ENABLE_AS5600_ENCODER

//     AS5600_ModuleInit();
// #endif

// #ifdef ENABLE_MMC5603_MAGNETOMETER

//     MMC5603_ModuleInit();

// #endif

// #ifdef ENABLE_HX711_LOAD_CELL
//     HX711_ModuleInit();
// #endif

//     Serial.println("System Initialized");
// }

// /**************************
//  * @brief Main application loop.
//  *
//  * Periodically updates:
//  *  - LVGL timing and UI tasks
//  *  - Button monitoring
//  *  - Motor control state machine
//  **************************/

// void loop()
// {
// #ifdef ENABLE_UI_DISPLAY
//     lv_tick_inc(mS_Delay); // ✅ THIS WAS MISSING //LVGL Tick counter , how much time has passed since timer_handler first scheduled
//     lv_timer_handler();    // Updates display arrays and processes dynamic events asynchronously // "UI Scheduler"
//     delay(mS_Delay);       // helps lvgl time synchronized with real time that
//     UI_ProcessButtons();
//     if (screen_sequence_is_sensor_tracking_enabled())
//     {
// #ifdef ENABLE_AS5600_ENCODER
//         if (millis() - sensorUpdateTimer >= 75)
//         {
//             sensorUpdateTimer = millis();
//             screen_sequence_update_position(
//                 Sensor_GetPositionMM());
//         }
// #endif
//     }

// #endif

// #ifdef ENABLE_MGB_MOTOR

//     Motor_ProcessButtons();
//     Motor_Task();
//     if (Motor_IsCycleCompleted())
//     {
//         Motor_ClearCycleCompleted();
//     }

// #endif

// #ifdef ENABLE_AS5600_ENCODER

//     AS5600_ModuleTask();

// #endif

// #ifdef ENABLE_MMC5603_MAGNETOMETER

//     MMC5603_ModuleTask();

// #endif

// #ifdef ENABLE_HX711_LOAD_CELL

//     HX711_ModuleTask();

// #endif
// }

// /*
//  * IMPORTANT:
//  * The original HX711 example powers the ADC down for 5 seconds:
//  *
//  *     scale.power_down();
//  *     delay(5000);
//  *     scale.power_up();
//  *
//  * We are NOT doing that here because this main.cpp also controls:
//  *   - LVGL
//  *   - TFT
//  *   - buttons
//  *   - motor state machine
//  *
//  * A blocking 5-second delay would stop those parts of your application.
//  *
//  * If you specifically want to test power-down later, do it separately.
//  */