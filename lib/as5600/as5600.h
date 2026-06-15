#ifndef AS5600_H
#define AS5600_H

#include <stdint.h>
#include <stdbool.h>

bool AS5600_Init(void);

uint16_t AS5600_ReadRawAngle(void);

float AS5600_ReadAngleDegrees(void);

#endif