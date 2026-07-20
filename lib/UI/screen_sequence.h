#ifndef SCREEN_SEQUENCE_H
#define SCREEN_SEQUENCE_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl.h"
// ------TIMING CONFIGURATION------ //

/* Screen timings */
#define SCREEN2_INITIAL_WAIT_MS 4000
#define SCREEN3_DISPLAY_TIME_MS 2000

/* Piston Head Movement */
#define PISTON_HEAD_START_Y (-32)
#define PISTON_HEAD_END_Y (-10)

/* Marker animation */
#define MARKER_MOVE_TIME_MS 7000

/* Delay after movement finishes before going to Screen4 */
#define SCREEN4_DELAY_MS 3000

#define LOCK_DELAY_MS 5000

#define BOOT_FINISH_DELAY_MS 200

    // ---------- MARKER CONFIGURATION --------------- //

    /*
     * NOTE:
     * Marker start position is automatically read from the UI.
     * Only destination needs to be configured.
     */

#define MARKER_START_Y (-17)
// #define MARKER_END_Y 38
#define MARKER_END_Y 56

    /* Reading values */

#define MARKER_START_VALUE 3.0f
#define MARKER_END_VALUE 1.5f

/* Decimal places shown */
#define MARKER_VALUE_DECIMALS 1

    /**
     * @brief Starts complete demo sequence.
     * Screen2 → wait → Screen3 → wait → Screen2 → Marker animation → Lock icon → Screen4
     */
    void screen_sequence_start(void);

    /**
     * @brief Stops all timers and animations.
     */
    void screen_sequence_stop(void);

    /**
     * @brief Resets marker position, value and lock icon.
     *
     * Can be called before restarting sequence.
     */
    void screen_sequence_reset(void);

    /* Screen loading */

    void screen_sequence_show_screen2(void);
    void screen_sequence_show_screen3(void);
    void screen_sequence_show_screen4(void);

    /* Marker */

    void screen_sequence_start_marker_animation(void);

    void screen_sequence_update_position(float positionMM);

    bool screen_sequence_is_sensor_tracking_enabled(void);

#ifdef __cplusplus
}
#endif

#endif /* SCREEN_SEQUENCE_H */