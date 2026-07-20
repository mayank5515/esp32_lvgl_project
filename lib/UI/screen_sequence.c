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
static lv_timer_t *screenTimer = NULL;
static lv_timer_t *lockTimer = NULL;
static lv_timer_t *screen4Timer = NULL;
static lv_timer_t *returnTimer = NULL;

/*---------------------- Marker Animation ------------------*/

static lv_anim_t markerAnim;
/*-------------------- Marker Positions --------------------*/

/*--------------------- Loading Squares --------------------*/

static uint8_t currentSquare = 0;
static lv_obj_t *loadingSquares[5];

/*---------------------- Marker Values ---------------------*/
static bool sensorTrackingEnabled = false;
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

/* Screen Flow */

static void screen2_timer_cb(lv_timer_t *timer);
static void screen3_timer_cb(lv_timer_t *timer);
static void lock_timer_cb(lv_timer_t *timer);

static void screen4_timer_cb(lv_timer_t *timer);
static void return_to_screen2_cb(lv_timer_t *timer);

/* Marker Animation */

static void marker_anim_exec_cb(void *obj, int32_t y);
static void marker_anim_ready_cb(lv_anim_t *anim);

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

    screenTimer = lv_timer_create(
        screen2_timer_cb,
        SCREEN2_INITIAL_WAIT_MS,
        NULL);

    lv_timer_set_repeat_count(screenTimer, 1);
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

/*==============================================================================
 *                      MARKER UPDATE HELPER
 *============================================================================*/

// static void update_marker(float progress)
// {
//     lv_coord_t y;
//     float markerReading;
//     uint16_t sensorReading;

//     /* Clamp progress */
//     if (progress < 0.0f)
//         progress = 0.0f;

//     if (progress > 1.0f)
//         progress = 1.0f;

//     /*-------------------------------------------------------
//      * Marker Position
//      *------------------------------------------------------*/

//     y = MARKER_START_Y +
//         (lv_coord_t)((MARKER_END_Y - MARKER_START_Y) * progress);

//     lv_obj_set_y(ui_markerPointer, y);

//     /*-------------------------------------------------------
//      * Piston Head Position
//      *
//      * Open (-32) -> Closed (-10)
//      *------------------------------------------------------*/

//     lv_coord_t pistonY =
//         PISTON_HEAD_START_Y +
//         (lv_coord_t)((PISTON_HEAD_END_Y - PISTON_HEAD_START_Y) * progress);

//     lv_obj_set_y(ui_pistonHead, pistonY);

//     /*-------------------------------------------------------
//      * Marker Reading
//      *
//      * 3.0 -> 1.5
//      *------------------------------------------------------*/

//     markerReading =
//         MARKER_START_VALUE -
//         progress *
//             (MARKER_START_VALUE - MARKER_END_VALUE);

//     snprintf(markerText,
//              sizeof(markerText),
//              "%.1f",
//              markerReading);

//     lv_label_set_text(
//         ui_markerReadingVal,
//         markerText);

//     /*-------------------------------------------------------
//      * Top Left Reading
//      *
//      * 0 -> 15
//      *------------------------------------------------------*/

//     sensorReading =
//         (uint16_t)(progress * 15.0f);

//     snprintf(sensorText,
//              sizeof(sensorText),
//              "%u",
//              sensorReading);

//     lv_label_set_text(
//         ui_leftTopSensorReadingValue,
//         sensorText);
// }

static void update_ui_from_position(float positionMM)
{
    float progress;
    lv_coord_t markerY;
    lv_coord_t pistonY;

    /*-----------------------------
      Clamp position
    ------------------------------*/

    if(positionMM < 0.0f)
        positionMM = 0.0f;

    if(positionMM > 10.0f)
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

    lv_obj_set_y(
        ui_markerPointer,
        markerY);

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


/*==============================================================================
 *                      MARKER ANIMATION
 *============================================================================*/

static void marker_anim_exec_cb(void *obj, int32_t value)
{
    LV_UNUSED(obj);

    float progress;

    progress =
        (float)value /
        1000.0f;

    // HACK update_marker(progress);
    update_ui_from_position(progress);

}

/*
 * Marker movement finished.
 *
 * Wait 5 seconds
 * before showing lock.
 */
static void marker_anim_ready_cb(lv_anim_t *anim)
{
    LV_UNUSED(anim);

    lockTimer =
        lv_timer_create(
            lock_timer_cb,
            LOCK_DELAY_MS,
            NULL);

    lv_timer_set_repeat_count(
        lockTimer,
        1);
}

/*==============================================================================
 *                  START MARKER ANIMATION
 *============================================================================*/

void screen_sequence_start_marker_animation(void)
{

    /* Reset labels */
    //HACK update_marker(0.0f); // moves the marker back
    update_ui_from_position(0.0f);

    lv_obj_add_flag(
        ui_lockIcon,
        LV_OBJ_FLAG_HIDDEN);

    /*
     * Animation
     */

    lv_anim_init(&markerAnim);

    lv_anim_set_var(
        &markerAnim,
        ui_markerPointer);

    /*
     * Animate
     * progress
     * from
     * 0
     * to
     * 1000
     */

    lv_anim_set_values(
        &markerAnim,
        0,
        1000);

    lv_anim_set_time(
        &markerAnim,
        MARKER_MOVE_TIME_MS);

    lv_anim_set_exec_cb(
        &markerAnim,
        marker_anim_exec_cb);

    lv_anim_set_path_cb(
        &markerAnim,
        lv_anim_path_linear);

    lv_anim_set_completed_cb(
        &markerAnim,
        marker_anim_ready_cb);

    lv_anim_start(
        &markerAnim);
}

/*==============================================================================
 *                      SCREEN FLOW
 *============================================================================*/

static void screen2_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    screenTimer = NULL;
    lv_screen_load(ui_Screen3);

    screenTimer =
        lv_timer_create(
            screen3_timer_cb,
            SCREEN3_DISPLAY_TIME_MS,
            NULL);

    lv_timer_set_repeat_count(
        screenTimer,
        1);
}

// static void screen3_timer_cb(lv_timer_t *timer)
// {
//     LV_UNUSED(timer);

//     screenTimer = NULL;
//     lv_screen_load(ui_Screen2);
//     reset_marker(); // marker position, readings, lock icon

//     /* Reset labels */
//     //HACK update_marker(0.0f);
//     update_ui_from_position(0.0f);
//     //HACK screen_sequence_start_marker_animation();
//     sensorTrackingEnabled=true;
// }


static void screen3_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    lv_screen_load(ui_Screen2);

    reset_marker();

    sensorTrackingEnabled = true;

    lockTimer = lv_timer_create(
        lock_timer_cb,
        LOCK_DELAY_MS,
        NULL);

    lv_timer_set_repeat_count(lockTimer,1);
}

/*==============================================================================
 *                      LOCK / SCREEN4 SEQUENCE
 *============================================================================*/

static void lock_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    lockTimer = NULL;
    /* Show lock icon */
    lv_obj_clear_flag(
        ui_lockIcon,
        LV_OBJ_FLAG_HIDDEN);
    /*
     * Wait before switching
     * to Screen4
     */
    screen4Timer =
        lv_timer_create(
            screen4_timer_cb,
            SCREEN4_DELAY_MS,
            NULL);

    lv_timer_set_repeat_count(
        screen4Timer,
        1);
}

static void screen4_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    screen4Timer = NULL;
    lv_screen_load(ui_Screen4);
    
    returnTimer =
        lv_timer_create(
            return_to_screen2_cb,
            2000,
            NULL);

    lv_timer_set_repeat_count(returnTimer,1);
}

static void return_to_screen2_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    returnTimer = NULL;
    /* hide lock icon */
     lv_obj_add_flag(
        ui_lockIcon,
        LV_OBJ_FLAG_HIDDEN);

    lv_screen_load(ui_Screen2);

    sensorTrackingEnabled = true;

    screenTimer =
        lv_timer_create(
            screen2_timer_cb,
            SCREEN2_INITIAL_WAIT_MS,
            NULL);

    lv_timer_set_repeat_count(
        screenTimer,
        1);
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
    //HACK update_marker(0.0f);
    update_ui_from_position(10.0f);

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
    update_ui_from_position(positionMM);
}

void screen_sequence_start(void)
{
    loadingSquares[0] = ui_loadingSquare1;
    loadingSquares[1] = ui_loadingSquare2;
    loadingSquares[2] = ui_loadingSquare3;
    loadingSquares[3] = ui_loadingSquare4;
    loadingSquares[4] = ui_loadingSquare5;

    screen_sequence_reset();
    /*
     * Start complete demo
     * from Screen1.
     */
    start_boot_animation();
}

void screen_sequence_stop(void)
{
    if (bootTimer)
    {
        lv_timer_del(bootTimer);
        bootTimer = NULL;
    }

    if (screenTimer)
    {
        lv_timer_del(screenTimer);
        screenTimer = NULL;
    }

    if (lockTimer)
    {
        lv_timer_del(lockTimer);
        lockTimer = NULL;
    }

    if (screen4Timer)
    {
        lv_timer_del(screen4Timer);
        screen4Timer = NULL;
    }

    /*
     * Stop marker animation
     */
    lv_anim_delete(
        ui_markerPointer,
        marker_anim_exec_cb);
}

void screen_sequence_reset(void)
{
    screen_sequence_stop();

    /*
     * Reset boot animation
     */

    currentSquare = 0;
    for (int i = 0; i < 5; i++)
    {
        lv_obj_set_style_bg_color(
            loadingSquares[i],
            lv_color_hex(0x808080),
            LV_PART_MAIN);
    }
    /*
     * Reset marker
     */

    reset_marker();
}
