#ifndef AS5600_H
#define AS5600_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    AS5600_MAGNET_OK = 0,
    AS5600_MAGNET_NOT_DETECTED,
    AS5600_MAGNET_TOO_WEAK,
    AS5600_MAGNET_TOO_STRONG

} AS5600_MagnetStatus_t;

AS5600_MagnetStatus_t AS5600_GetMagnetStatus(void);

bool AS5600_Init(void);

uint16_t AS5600_ReadRawAngle(void);

float AS5600_ReadAngleDegrees(void);

bool AS5600_IsMagnetDetected(void);

#endif