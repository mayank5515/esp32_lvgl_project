#include "ui_sequence.h"

#include "generated/ui.h"
#include "sensor_ui.h"

////////////////////////////////////////////////////////////
// External UI Objects
////////////////////////////////////////////////////////////

extern lv_obj_t *ui_Screen1;
extern lv_obj_t *ui_Screen2;
extern lv_obj_t *ui_Screen3;
extern lv_obj_t *ui_Screen4;

extern lv_obj_t *uic_initializing;

extern lv_obj_t *uic_anvilAttachedLabel;
extern lv_obj_t *uic_firingComplete;

////////////////////////////////////////////////////////////
// State Machine
////////////////////////////////////////////////////////////

typedef enum
{
    UI_BOOT = 0,

    UI_SENSOR,

    UI_SCREEN3_IMAGE,
    UI_SCREEN3_TEXT,

    UI_SCREEN4_IMAGE,
    UI_SCREEN4_TEXT

} UI_State_t;

static UI_State_t g_state = UI_BOOT;

////////////////////////////////////////////////////////////

static lv_timer_t *sequence_timer = NULL;
static lv_timer_t *loading_timer = NULL;

static uint8_t loading_dots = 0;

////////////////////////////////////////////////////////////
// Forward declarations
////////////////////////////////////////////////////////////

static void loading_timer_cb(lv_timer_t *timer);
static void sequence_timer_cb(lv_timer_t *timer);

////////////////////////////////////////////////////////////
// Screen Helpers
////////////////////////////////////////////////////////////

static void show_sensor_screen(void)
{
    // lv_screen_load_anim(
    //     ui_Screen2,
    //     LV_SCR_LOAD_ANIM_FADE_ON,
    //     500,
    //     0,
    //     false);

    lv_screen_load(ui_Screen2);

    g_state = UI_SENSOR;

    sensor_ui_start();
}

static void show_screen3(void)
{
    // lv_screen_load_anim(
    //     ui_Screen3,
    //     LV_SCR_LOAD_ANIM_FADE_ON,
    //     500,
    //     0,
    //     false);

    lv_screen_load(ui_Screen3);

    lv_obj_add_flag(
        uic_anvilAttachedLabel,
        LV_OBJ_FLAG_HIDDEN);

    g_state = UI_SCREEN3_IMAGE;
}

static void show_screen4(void)
{
    // lv_screen_load_anim(
    //     ui_Screen4,
    //     LV_SCR_LOAD_ANIM_FADE_ON,
    //     500,
    //     0,
    //     false);

    lv_screen_load(ui_Screen4);

    lv_obj_add_flag(
        uic_firingComplete,
        LV_OBJ_FLAG_HIDDEN);

    g_state = UI_SCREEN4_IMAGE;
}

////////////////////////////////////////////////////////////
// Loading animation
////////////////////////////////////////////////////////////

static void loading_timer_cb(lv_timer_t *timer)
{
    (void)timer;

    loading_dots++;

    switch (loading_dots)
    {
    case 1:
        lv_label_set_text(
            uic_initializing,
            "Initializing.   ");
        break;

    case 2:
        lv_label_set_text(
            uic_initializing,
            "Initializing..  ");
        break;

    case 3:
        lv_label_set_text(
            uic_initializing,
            "Initializing... ");
        break;

    default:
        lv_label_set_text(
            uic_initializing,
            "Initializing.   ");

        loading_dots = 0;
        break;
    }
}

////////////////////////////////////////////////////////////
// Sequence
////////////////////////////////////////////////////////////

static void sequence_timer_cb(lv_timer_t *timer)
{
    switch (g_state)
    {
    case UI_BOOT:

        show_sensor_screen();

        lv_timer_set_period(timer, 10000);

        break;

    case UI_SENSOR:

        show_screen3();

        lv_timer_set_period(timer, 2000);

        break;

    case UI_SCREEN3_IMAGE:

        lv_obj_clear_flag(
            uic_anvilAttachedLabel,
            LV_OBJ_FLAG_HIDDEN);

        g_state = UI_SCREEN3_TEXT;

        lv_timer_set_period(timer, 8000);

        break;

    case UI_SCREEN3_TEXT:

        show_screen4();

        lv_timer_set_period(timer, 2000);

        break;

    case UI_SCREEN4_IMAGE:

        lv_obj_clear_flag(
            uic_firingComplete,
            LV_OBJ_FLAG_HIDDEN);

        g_state = UI_SCREEN4_TEXT;

        lv_timer_set_period(timer, 8000);

        break;

    case UI_SCREEN4_TEXT:

        show_sensor_screen();

        lv_timer_set_period(timer, 10000);

        break;
    }
}

////////////////////////////////////////////////////////////
// Public API
////////////////////////////////////////////////////////////

void ui_sequence_start(void)
{
    lv_screen_load(ui_Screen1);

    g_state = UI_BOOT;

    loading_timer =
        lv_timer_create(
            loading_timer_cb,
            500,
            NULL);

    sequence_timer =
        lv_timer_create(
            sequence_timer_cb,
            10000,
            NULL);
}

void ui_sequence_stop(void)
{
    if (sequence_timer)
    {
        lv_timer_del(sequence_timer);
        sequence_timer = NULL;
    }

    if (loading_timer)
    {
        lv_timer_del(loading_timer);
        loading_timer = NULL;
    }

    sensor_ui_stop();
}