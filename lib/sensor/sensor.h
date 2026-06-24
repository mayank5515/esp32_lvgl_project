#ifndef SENSOR_H
#define SENSOR_H

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        SENSOR_OK = 0,
        SENSOR_NO_MAGNET,
        SENSOR_MAGNET_WEAK,
        SENSOR_MAGNET_STRONG

    } SensorStatus_t;

    SensorStatus_t Sensor_GetStatus(void);

    float Sensor_GetPositionMM(void);
    float Sensor_GetAngle(void);

#ifdef __cplusplus
}
#endif

#endif