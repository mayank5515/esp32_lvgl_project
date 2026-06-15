#include "sensor.h"

float Sensor_GetAngleSim(void)
{

    static float angle = 0.0f;

    angle += 15.0f;

    if (angle > 360.0f)
    {
        angle = 0.0f;
    }

    return angle;
}
