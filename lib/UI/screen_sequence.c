/******************************************************************************
 * File: screen_sequence.c
 * Handles complete UI demo sequence.
 * Screen1 (Boot) → Screen2 → wait → Screen3 → wait → Screen2 → Marker animation → Lock icon → Screen4
 ******************************************************************************/

#include "screen_sequence.h"

#include <stdio.h>
#include <stdbool.h>

#include "generated/ui.h"

/*==============================================================================
 *                              PRIVATE VARIABLES
 *============================================================================*/

/*------------------------- Timers -------------------------*/

static lv_timer_t *bootTimer = NULL;
/*-------------------- Marker Positions --------------------*/
static float displayedPositionMM = 10.0f;
/*--------------------- Loading Squares --------------------*/

static uint8_t currentSquare = 0;
static lv_obj_t *loadingSquares[5];

static bool sensorTrackingEnabled = false;

static bool positionLocked = false;
static bool anvilPopupActive = false;

static lv_timer_t *anvilPopupTimer = NULL;
static lv_timer_t *firingPopupTimer = NULL;

/* Automatic demo state */
static bool demoMode = false;
static lv_timer_t *demoMarkerTimer = NULL;
static lv_timer_t *demoFireDelayTimer = NULL;
static uint32_t demoMarkerStartTick = 0;

/*---------------------- Text Buffers ----------------------*/

static char markerText[16];
static char sensorText[16];

/*==============================================================================
 *                          PRIVATE FUNCTION DECLARATIONS
 *============================================================================*/

/* Boot Sequence */

static void boot_timer_cb(lv_timer_t *timer);
static void boot_finish_cb(lv_timer_t *timer);
static void update_loading_squares(uint8_t squareIndex);

static void demo_marker_timer_cb(lv_timer_t *timer);
static void demo_fire_delay_timer_cb(lv_timer_t *timer);

/* Screen Flow */

/* Helpers */

// static void update_marker(float progress);
static void reset_marker(void);

/*==============================================================================
 *                      BOOT SEQUENCE
 *============================================================================*/

static void update_loading_squares(uint8_t squareIndex)
{
    lv_obj_set_style_bg_color(
        loadingSquares[squareIndex],
        lv_color_hex(0x8BC34A),
        LV_PART_MAIN);
}

/*
 * Boot animation timer.
 * Called every 800ms.
 */
static void boot_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    /* Turn next square green */
    update_loading_squares(currentSquare);

    currentSquare++;

    if (currentSquare >= 5)
    {
        lv_timer_del(bootTimer);
        bootTimer = NULL;

        currentSquare = 0;

        /* Keep the last square visible briefly */
        bootTimer = lv_timer_create(
            boot_finish_cb,
            BOOT_FINISH_DELAY_MS,
            NULL);

        lv_timer_set_repeat_count(bootTimer, 1);
    }
}
static void boot_finish_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    lv_timer_del(bootTimer);
    bootTimer = NULL;

    lv_screen_load(ui_Screen2);

    reset_marker();
    // boot screen finished now display screen 2 with sensorTracking
    sensorTrackingEnabled = true;

    if (demoMode)
    {
        screen_sequence_show_anvil_popup();
    }
}
/*==============================================================================
 *                      START BOOT ANIMATION
 *============================================================================*/

static void start_boot_animation(void)
{
    /*
     * Reset all squares to grey.
     */

    lv_obj_set_style_bg_color(
        ui_loadingSquare1,
        lv_color_hex(0x808080),
        LV_PART_MAIN);

    lv_obj_set_style_bg_color(
        ui_loadingSquare2,
        lv_color_hex(0x808080),
        LV_PART_MAIN);

    lv_obj_set_style_bg_color(
        ui_loadingSquare3,
        lv_color_hex(0x808080),
        LV_PART_MAIN);

    lv_obj_set_style_bg_color(
        ui_loadingSquare4,
        lv_color_hex(0x808080),
        LV_PART_MAIN);

    lv_obj_set_style_bg_color(
        ui_loadingSquare5,
        lv_color_hex(0x808080),
        LV_PART_MAIN);

    currentSquare = 0;

    /*
     * Show Boot Screen
     */

    // screen_sequence_show_screen1();
    lv_screen_load(ui_Screen1);

    /*
     * Timer:
     *
     * 800ms × 5
     * =
     * 4000ms
     */

    bootTimer = lv_timer_create(
        boot_timer_cb,
        800,
        NULL);

    lv_timer_set_repeat_count(
        bootTimer,
        5);
}

static void anvil_popup_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    anvilPopupTimer = NULL;

    lv_screen_load(ui_Screen2);

    anvilPopupActive = false;

    if (demoMode && !positionLocked)
    {
        /* Start the automatic demo movement at exactly 3.0 mm. */
        displayedPositionMM = MARKER_START_VALUE;
        update_ui_from_demo_position(
            displayedPositionMM,
            0.0f);

        demoMarkerStartTick = lv_tick_get();

        if (demoMarkerTimer)
        {
            lv_timer_del(demoMarkerTimer);
            demoMarkerTimer = NULL;
        }

        demoMarkerTimer =
            lv_timer_create(
                demo_marker_timer_cb,
                50,
                NULL);
    }
}

void screen_sequence_show_anvil_popup(void)
{
    if (anvilPopupActive)
        return;

    if (positionLocked)
        return;

    if (anvilPopupActive)
        return;
    anvilPopupActive = true;

    lv_screen_load(ui_Screen3);

    anvilPopupTimer =
        lv_timer_create(
            anvil_popup_timer_cb,
            2000,
            NULL);

    lv_timer_set_repeat_count(
        anvilPopupTimer,
        1);
}

void screen_sequence_lock_position(void)
{
    if (positionLocked)
        return;
    if (anvilPopupActive)
        return;

    if (positionLocked)
        return;
    positionLocked = true;

    sensorTrackingEnabled = false;

    lv_obj_clear_flag(
        ui_lockIcon,
        LV_OBJ_FLAG_HIDDEN);
}

bool screen_sequence_is_locked(void)
{
    return positionLocked;
}

static void firing_popup_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    firingPopupTimer = NULL;

    positionLocked = false;

    sensorTrackingEnabled = true;

    displayedPositionMM = 10.0f;
    anvilPopupActive = false;
    reset_marker();

    lv_screen_load(ui_Screen2);
}

void screen_sequence_show_firing_complete(void)
{
    if (!positionLocked)
        return;
    if (anvilPopupActive)
        return;
    if (!positionLocked)
        return;

    lv_screen_load(ui_Screen4);

    firingPopupTimer =
        lv_timer_create(
            firing_popup_timer_cb,
            SCREEN4_DISPLAY_TIME_MS,
            NULL);

    lv_timer_set_repeat_count(
        firingPopupTimer,
        1);
}

/*==============================================================================
 *                      MARKER UPDATE HELPER
 *============================================================================*/

static void update_ui_from_demo_position(float positionMM, float progress)
{
    lv_coord_t markerY;
    lv_coord_t pistonY;

    if (progress < 0.0f)
        progress = 0.0f;
    if (progress > 1.0f)
        progress = 1.0f;

    /*
     * Demo motion is deliberately independent of the normal 0-10 mm
     * position mapping:
     *
     *   3.0 mm -> top
     *   1.5 mm -> bottom
     */
    markerY =
        MARKER_START_Y +
        progress * (MARKER_END_Y - MARKER_START_Y);

    pistonY =
        PISTON_HEAD_START_Y +
        progress * (PISTON_HEAD_END_Y - PISTON_HEAD_START_Y);

    lv_obj_set_y(
        ui_markerContainer,
        markerY);

    lv_obj_set_y(
        ui_pistonHead,
        pistonY);

    snprintf(
        markerText,
        sizeof(markerText),
        "%.1f",
        positionMM);

    lv_label_set_text(
        ui_markerReadingVal,
        markerText);
}

static void update_ui_from_position(float positionMM)
{
    float progress;
    lv_coord_t markerY;
    lv_coord_t pistonY;

    /*-----------------------------
      Clamp position
    ------------------------------*/

    if (positionMM < 0.0f)
        positionMM = 0.0f;

    if (positionMM > 10.0f)
        positionMM = 10.0f;

    /*-----------------------------
      Convert mm → progress

      10 mm = top
      0 mm = bottom
    ------------------------------*/

    progress =
        (10.0f - positionMM) / 10.0f;

    /*-----------------------------
      Marker Position
    ------------------------------*/

    markerY =
        MARKER_START_Y +
        progress *
            (MARKER_END_Y - MARKER_START_Y);

    // lv_obj_set_y(
    //     ui_markerPointer,
    //     markerY);

    lv_obj_set_y(ui_markerContainer, markerY);

    /*-----------------------------
      Piston
    ------------------------------*/

    pistonY =
        PISTON_HEAD_START_Y +
        progress *
            (PISTON_HEAD_END_Y -
             PISTON_HEAD_START_Y);

    lv_obj_set_y(
        ui_pistonHead,
        pistonY);

    /*-----------------------------
      Marker Label
    ------------------------------*/

    snprintf(markerText,
             sizeof(markerText),
             "%.1f",
             positionMM);

    lv_label_set_text(
        ui_markerReadingVal,
        markerText);

    /*-----------------------------
      Optional Sensor Label
    ------------------------------*/

    snprintf(sensorText,
             sizeof(sensorText),
             "%.1f",
             positionMM);

    // lv_label_set_text(
    //     ui_leftTopSensorReadingValue,
    //     sensorText);
}

bool screen_sequence_is_sensor_tracking_enabled(void)
{
    return sensorTrackingEnabled;
}

/*==============================================================================
 *                      RESET
 *============================================================================*/
static void reset_marker(void)
{
    // HACK update_marker(0.0f);
    displayedPositionMM = 10.0f;

    update_ui_from_position(displayedPositionMM);

    lv_obj_set_y(
        ui_pistonHead,
        PISTON_HEAD_START_Y);

    lv_obj_add_flag(
        ui_lockIcon,
        LV_OBJ_FLAG_HIDDEN);
}
/*==============================================================================
 *                      PUBLIC API
 *============================================================================*/

void screen_sequence_update_position(float positionMM)
{
    if (positionLocked)
        return;

    // NOTE: THIS IS DONE TO SMOOTHEN OUT MARKER MOVEMENT ON THE SCREEN
    // WE HAVE CREATED A LOW PASS FILTER
    displayedPositionMM +=
        (positionMM - displayedPositionMM) * 0.20f;

    update_ui_from_position(displayedPositionMM);
}

static void screen_sequence_begin(bool enableDemo)
{
    demoMode = enableDemo;

    loadingSquares[0] = ui_loadingSquare1;
    loadingSquares[1] = ui_loadingSquare2;
    loadingSquares[2] = ui_loadingSquare3;
    loadingSquares[3] = ui_loadingSquare4;
    loadingSquares[4] = ui_loadingSquare5;

    screen_sequence_reset();

    start_boot_animation();
}

void screen_sequence_start(void)
{
    screen_sequence_begin(false);
}

void screen_sequence_start_demo(void)
{
    screen_sequence_begin(true);
}

void screen_sequence_stop(void)
{
    if (bootTimer)
    {
        lv_timer_del(bootTimer);
        bootTimer = NULL;
    }

    if (anvilPopupTimer)
    {
        lv_timer_del(anvilPopupTimer);
        anvilPopupTimer = NULL;
    }

    if (firingPopupTimer)
    {
        lv_timer_del(firingPopupTimer);
        firingPopupTimer = NULL;
    }
}

void screen_sequence_reset(void)
{
    screen_sequence_stop();

    /*Reset boot animation*/
    currentSquare = 0;
    for (int i = 0; i < 5; i++)
    {
        lv_obj_set_style_bg_color(
            loadingSquares[i],
            lv_color_hex(0x808080),
            LV_PART_MAIN);
    }

    positionLocked = false;
    anvilPopupActive = false;
    sensorTrackingEnabled = false;
    /* Reset marker */
    reset_marker();
}

void screen_sequence_show_firing_progress(void)
{
    lv_screen_load(ui_Screen5);
}

// /******************************************************************************
//  * File: screen_sequence.c
//  * Handles complete UI demo sequence.
//  * Screen1 (Boot) → Screen2 → wait → Screen3 → wait → Screen2 → Marker animation → Lock icon → Screen4
//  ******************************************************************************/

// #include "screen_sequence.h"

// #include <stdio.h>
// #include <stdbool.h>

// #include "generated/ui.h"

// /*==============================================================================
//  *                              PRIVATE VARIABLES
//  *============================================================================*/

// /*------------------------- Timers -------------------------*/

// static lv_timer_t *bootTimer = NULL;
// /*-------------------- Marker Positions --------------------*/
// static float displayedPositionMM = 10.0f;
// /*--------------------- Loading Squares --------------------*/

// static uint8_t currentSquare = 0;
// static lv_obj_t *loadingSquares[5];

// static bool sensorTrackingEnabled = false;

// static bool positionLocked = false;
// static bool anvilPopupActive = false;

// static lv_timer_t *anvilPopupTimer = NULL;
// static lv_timer_t *firingPopupTimer = NULL;

// /*---------------------- Text Buffers ----------------------*/

// static char markerText[16];
// static char sensorText[16];

// /*==============================================================================
//  *                          PRIVATE FUNCTION DECLARATIONS
//  *============================================================================*/

// /* Boot Sequence */

// static void boot_timer_cb(lv_timer_t *timer);
// static void boot_finish_cb(lv_timer_t *timer);
// static void update_loading_squares(uint8_t squareIndex);

// /* Screen Flow */

// /* Helpers */

// // static void update_marker(float progress);
// static void reset_marker(void);

// /*==============================================================================
//  *                      BOOT SEQUENCE
//  *============================================================================*/

// static void update_loading_squares(uint8_t squareIndex)
// {
//     lv_obj_set_style_bg_color(
//         loadingSquares[squareIndex],
//         lv_color_hex(0x8BC34A),
//         LV_PART_MAIN);
// }

// /*
//  * Boot animation timer.
//  * Called every 800ms.
//  */
// static void boot_timer_cb(lv_timer_t *timer)
// {
//     LV_UNUSED(timer);

//     /* Turn next square green */
//     update_loading_squares(currentSquare);

//     currentSquare++;

//     if (currentSquare >= 5)
//     {
//         lv_timer_del(bootTimer);
//         bootTimer = NULL;

//         currentSquare = 0;

//         /* Keep the last square visible briefly */
//         bootTimer = lv_timer_create(
//             boot_finish_cb,
//             BOOT_FINISH_DELAY_MS,
//             NULL);

//         lv_timer_set_repeat_count(bootTimer, 1);
//     }
// }
// static void boot_finish_cb(lv_timer_t *timer)
// {
//     LV_UNUSED(timer);

//     lv_timer_del(bootTimer);
//     bootTimer = NULL;

//     lv_screen_load(ui_Screen2);

//     reset_marker();
//     // boot screen finished now display screen 2 with sensorTracking
//     sensorTrackingEnabled = true;
// }
// /*==============================================================================
//  *                      START BOOT ANIMATION
//  *============================================================================*/

// static void start_boot_animation(void)
// {
//     /*
//      * Reset all squares to grey.
//      */

//     lv_obj_set_style_bg_color(
//         ui_loadingSquare1,
//         lv_color_hex(0x808080),
//         LV_PART_MAIN);

//     lv_obj_set_style_bg_color(
//         ui_loadingSquare2,
//         lv_color_hex(0x808080),
//         LV_PART_MAIN);

//     lv_obj_set_style_bg_color(
//         ui_loadingSquare3,
//         lv_color_hex(0x808080),
//         LV_PART_MAIN);

//     lv_obj_set_style_bg_color(
//         ui_loadingSquare4,
//         lv_color_hex(0x808080),
//         LV_PART_MAIN);

//     lv_obj_set_style_bg_color(
//         ui_loadingSquare5,
//         lv_color_hex(0x808080),
//         LV_PART_MAIN);

//     currentSquare = 0;

//     /*
//      * Show Boot Screen
//      */

//     // screen_sequence_show_screen1();
//     lv_screen_load(ui_Screen1);

//     /*
//      * Timer:
//      *
//      * 800ms × 5
//      * =
//      * 4000ms
//      */

//     bootTimer = lv_timer_create(
//         boot_timer_cb,
//         800,
//         NULL);

//     lv_timer_set_repeat_count(
//         bootTimer,
//         5);
// }

// static void anvil_popup_timer_cb(lv_timer_t *timer)
// {
//     LV_UNUSED(timer);

//     anvilPopupTimer = NULL;

//     lv_screen_load(ui_Screen2);

//     anvilPopupActive = false;
// }

// void screen_sequence_show_anvil_popup(void)
// {
//     if (anvilPopupActive)
//         return;

//     if (positionLocked)
//         return;

//     if (anvilPopupActive)
//         return;
//     anvilPopupActive = true;

//     lv_screen_load(ui_Screen3);

//     anvilPopupTimer =
//         lv_timer_create(
//             anvil_popup_timer_cb,
//             2000,
//             NULL);

//     lv_timer_set_repeat_count(
//         anvilPopupTimer,
//         1);
// }

// void screen_sequence_lock_position(void)
// {
//     if (positionLocked)
//         return;
//     if (anvilPopupActive)
//         return;

//     if (positionLocked)
//         return;
//     positionLocked = true;

//     sensorTrackingEnabled = false;

//     lv_obj_clear_flag(
//         ui_lockIcon,
//         LV_OBJ_FLAG_HIDDEN);
// }

// bool screen_sequence_is_locked(void)
// {
//     return positionLocked;
// }

// static void firing_popup_timer_cb(lv_timer_t *timer)
// {
//     LV_UNUSED(timer);

//     firingPopupTimer = NULL;

//     positionLocked = false;

//     sensorTrackingEnabled = true;

//     displayedPositionMM = 10.0f;
//     anvilPopupActive = false;
//     reset_marker();

//     lv_screen_load(ui_Screen2);
// }

// void screen_sequence_show_firing_complete(void)
// {
//     if (!positionLocked)
//         return;
//     if (anvilPopupActive)
//         return;
//     if (!positionLocked)
//         return;

//     lv_screen_load(ui_Screen4);

//     firingPopupTimer =
//         lv_timer_create(
//             firing_popup_timer_cb,
//             2000,
//             NULL);

//     lv_timer_set_repeat_count(
//         firingPopupTimer,
//         1);
// }

// /*==============================================================================
//  *                      MARKER UPDATE HELPER
//  *============================================================================*/

// static void update_ui_from_position(float positionMM)
// {
//     float progress;
//     lv_coord_t markerY;
//     lv_coord_t pistonY;

//     /*-----------------------------
//       Clamp position
//     ------------------------------*/

//     if (positionMM < 0.0f)
//         positionMM = 0.0f;

//     if (positionMM > 10.0f)
//         positionMM = 10.0f;

//     /*-----------------------------
//       Convert mm → progress

//       10 mm = top
//       0 mm = bottom
//     ------------------------------*/

//     progress =
//         (10.0f - positionMM) / 10.0f;

//     /*-----------------------------
//       Marker Position
//     ------------------------------*/

//     markerY =
//         MARKER_START_Y +
//         progress *
//             (MARKER_END_Y - MARKER_START_Y);

//     // lv_obj_set_y(
//     //     ui_markerPointer,
//     //     markerY);

//     lv_obj_set_y(ui_markerContainer, markerY);

//     /*-----------------------------
//       Piston
//     ------------------------------*/

//     pistonY =
//         PISTON_HEAD_START_Y +
//         progress *
//             (PISTON_HEAD_END_Y -
//              PISTON_HEAD_START_Y);

//     lv_obj_set_y(
//         ui_pistonHead,
//         pistonY);

//     /*-----------------------------
//       Marker Label
//     ------------------------------*/

//     snprintf(markerText,
//              sizeof(markerText),
//              "%.1f",
//              positionMM);

//     lv_label_set_text(
//         ui_markerReadingVal,
//         markerText);

//     /*-----------------------------
//       Optional Sensor Label
//     ------------------------------*/

//     snprintf(sensorText,
//              sizeof(sensorText),
//              "%.1f",
//              positionMM);

//     // lv_label_set_text(
//     //     ui_leftTopSensorReadingValue,
//     //     sensorText);
// }

// bool screen_sequence_is_sensor_tracking_enabled(void)
// {
//     return sensorTrackingEnabled;
// }

// /*==============================================================================
//  *                      RESET
//  *============================================================================*/
// static void reset_marker(void)
// {
//     // HACK update_marker(0.0f);
//     displayedPositionMM = 10.0f;

//     update_ui_from_position(displayedPositionMM);

//     lv_obj_set_y(
//         ui_pistonHead,
//         PISTON_HEAD_START_Y);

//     lv_obj_add_flag(
//         ui_lockIcon,
//         LV_OBJ_FLAG_HIDDEN);
// }
// /*==============================================================================
//  *                      PUBLIC API
//  *============================================================================*/

// void screen_sequence_update_position(float positionMM)
// {
//     if (positionLocked)
//         return;

//     // NOTE: THIS IS DONE TO SMOOTHEN OUT MARKER MOVEMENT ON THE SCREEN
//     // WE HAVE CREATED A LOW PASS FILTER
//     displayedPositionMM +=
//         (positionMM - displayedPositionMM) * 0.20f;

//     update_ui_from_position(displayedPositionMM);
// }

// void screen_sequence_start(void)
// {
//     loadingSquares[0] = ui_loadingSquare1;
//     loadingSquares[1] = ui_loadingSquare2;
//     loadingSquares[2] = ui_loadingSquare3;
//     loadingSquares[3] = ui_loadingSquare4;
//     loadingSquares[4] = ui_loadingSquare5;

//     screen_sequence_reset();
//     /*
//      * Start complete demo
//      * from Screen1.
//      */
//     start_boot_animation();
// }

// void screen_sequence_stop(void)
// {
//     if (bootTimer)
//     {
//         lv_timer_del(bootTimer);
//         bootTimer = NULL;
//     }

//     if (anvilPopupTimer)
//     {
//         lv_timer_del(anvilPopupTimer);
//         anvilPopupTimer = NULL;
//     }

//     if (firingPopupTimer)
//     {
//         lv_timer_del(firingPopupTimer);
//         firingPopupTimer = NULL;
//     }
// }

// void screen_sequence_reset(void)
// {
//     screen_sequence_stop();

//     /*Reset boot animation*/
//     currentSquare = 0;
//     for (int i = 0; i < 5; i++)
//     {
//         lv_obj_set_style_bg_color(
//             loadingSquares[i],
//             lv_color_hex(0x808080),
//             LV_PART_MAIN);
//     }

//     positionLocked = false;
//     anvilPopupActive = false;
//     sensorTrackingEnabled = false;
//     /* Reset marker */
//     reset_marker();
// }

// void screen_sequence_show_firing_progress(void)
// {
//     lv_screen_load(ui_Screen5);
// }