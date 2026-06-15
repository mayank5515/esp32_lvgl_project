#ifndef SENSOR_H
#define SENSOR_H

#ifdef __cplusplus
extern "C"
{
#endif

    float Sensor_GetPositionMM(void);
    float Sensor_GetAngle(void);

#ifdef __cplusplus
}
#endif

#endif