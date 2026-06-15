#include "sensor.h"
#include "as5600.h"

extern "C"
{
    float Sensor_GetPositionMM(void);
    float Sensor_GetAngle(void);
}

float Sensor_GetAngle(void)
{
    return AS5600_ReadAngleDegrees();
}

float Sensor_GetPositionMM(void)
{
    float angle = Sensor_GetAngle();

    return (angle * 10.0f) / 360.0f;
}