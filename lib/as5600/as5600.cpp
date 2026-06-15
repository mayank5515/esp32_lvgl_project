#include "as5600.h"

#include <Arduino.h>
#include <Wire.h>

#define AS5600_ADDR 0x36

#define RAW_ANGLE_H 0x0C
#define RAW_ANGLE_L 0x0D

bool AS5600_Init(void)
{
    Wire.beginTransmission(AS5600_ADDR);

    return (Wire.endTransmission() == 0);
}

uint16_t AS5600_ReadRawAngle(void)
{
    Wire.beginTransmission(AS5600_ADDR);
    Wire.write(RAW_ANGLE_H);

    if (Wire.endTransmission(false) != 0)
    {
        return 0;
    }

    Wire.requestFrom((uint8_t)AS5600_ADDR,
                     (uint8_t)2);

    if (Wire.available() < 2)
    {
        return 0;
    }

    uint8_t high = Wire.read();
    uint8_t low = Wire.read();

    return (((uint16_t)high << 8) | low) & 0x0FFF;
}

float AS5600_ReadAngleDegrees(void)
{
    uint16_t raw = AS5600_ReadRawAngle();

    return ((float)raw * 360.0f) / 4096.0f;
}