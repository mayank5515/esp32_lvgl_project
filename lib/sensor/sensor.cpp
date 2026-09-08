#include "sensor.h"
#include "as5600.h"

extern "C"
{
    float Sensor_GetPositionMM(void);
    float Sensor_GetAngle(void);
    SensorStatus_t Sensor_GetStatus(void);
}

SensorStatus_t Sensor_GetStatus(void)
{
    switch (AS5600_GetMagnetStatus())
    {
    case AS5600_MAGNET_OK:
        return SENSOR_OK;

    case AS5600_MAGNET_TOO_WEAK:
        return SENSOR_MAGNET_WEAK;

    case AS5600_MAGNET_TOO_STRONG:
        return SENSOR_MAGNET_STRONG;

    default:
        return SENSOR_NO_MAGNET;
    }
}
float Sensor_GetAngle(void)
{
    return AS5600_ReadAngleDegrees();
}

// returning value from AS5600_ReadAngleDegrees();
float Sensor_GetPositionMM(void)
{
    // float angle = Sensor_GetAngle();
    // return (angle * 10.0f) / 360.0f;
    return AS5600_ReadAngleDegrees();
}