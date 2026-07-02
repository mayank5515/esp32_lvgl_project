#include "sensor_ui.h"

#include "generated/ui.h"
#include "sensor.h"

#include <stdio.h>

extern lv_obj_t *uic_hallSensorValue;

static lv_timer_t *sensor_timer = NULL;

static void sensor_timer_cb(lv_timer_t *timer)
{
    (void)timer;

    char buf[32];

    SensorStatus_t status =
        Sensor_GetStatus();

    switch (status)
    {
    case SENSOR_OK:
    {
        float displacement_mm =
            Sensor_GetPositionMM();

        snprintf(
            buf,
            sizeof(buf),
            "%06.3f mm",
            displacement_mm);

        lv_label_set_text(
            uic_hallSensorValue,
            buf);

        break;
    }

    case SENSOR_NO_MAGNET:

        lv_label_set_text(
            uic_hallSensorValue,
            "NO MAG");

        break;

    case SENSOR_MAGNET_WEAK:

        lv_label_set_text(
            uic_hallSensorValue,
            "MAG WEAK");

        break;

    case SENSOR_MAGNET_STRONG:

        lv_label_set_text(
            uic_hallSensorValue,
            "MAG HIGH");

        break;
    }
}

void sensor_ui_start(void)
{
    if (sensor_timer == NULL)
    {
        sensor_timer =
            lv_timer_create(
                sensor_timer_cb,
                1200,
                NULL);
    }
}

void sensor_ui_stop(void)
{
    if (sensor_timer)
    {
        lv_timer_del(sensor_timer);
        sensor_timer = NULL;
    }
}