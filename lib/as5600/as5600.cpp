#include "as5600.h"

#include <Arduino.h>
#include <Wire.h>

#define AS5600_ADDR 0x36
#define STATUS_REG 0x0B

#define STATUS_MH (1 << 3)
#define STATUS_ML (1 << 4)
#define STATUS_MD (1 << 5)

#define RAW_ANGLE_H 0x0C
#define RAW_ANGLE_L 0x0D

static uint32_t printTimer = 0;

bool AS5600_Init(void)
{
    Wire.beginTransmission(AS5600_ADDR);

    return (Wire.endTransmission() == 0);
}

#define STATUS_REG 0x0B

AS5600_MagnetStatus_t AS5600_GetMagnetStatus(void)
{
    Wire.beginTransmission(AS5600_ADDR);
    Wire.write(STATUS_REG);

    if (Wire.endTransmission(false) != 0)
    {
        return AS5600_MAGNET_NOT_DETECTED;
    }

    Wire.requestFrom(
        (uint8_t)AS5600_ADDR,
        (uint8_t)1);

    if (Wire.available() < 1)
    {
        return AS5600_MAGNET_NOT_DETECTED;
    }

    uint8_t status = Wire.read();
    Serial.printf(
        "AS5600 STATUS=0x%02X MD=%d ML=%d MH=%d\n",
        status,
        (status & STATUS_MD) ? 1 : 0,
        (status & STATUS_ML) ? 1 : 0,
        (status & STATUS_MH) ? 1 : 0);
    // Serial.printf("AS5600 STATUS = 0x%02X\n", status);
    // Serial.printf(
    //     "STATUS=0x%02X MD=%d ML=%d MH=%d\n",
    //     status,
    //     (status & STATUS_MD) ? 1 : 0,
    //     (status & STATUS_ML) ? 1 : 0,
    //     (status & STATUS_MH) ? 1 : 0);

    if (status & STATUS_MD)
    {
        return AS5600_MAGNET_OK;
    }

    if (status & STATUS_ML)
    {
        return AS5600_MAGNET_TOO_WEAK;
    }

    if (status & STATUS_MH)
    {
        return AS5600_MAGNET_TOO_STRONG;
    }

    return AS5600_MAGNET_NOT_DETECTED;
    // Serial.printf(
    //     "STATUS = 0x%02X\n",
    //     status);
    return AS5600_MAGNET_OK;
}

bool AS5600_IsMagnetDetected(void)
{
    Wire.beginTransmission(AS5600_ADDR);
    Wire.write(STATUS_REG);

    if (Wire.endTransmission(false) != 0)
    {
        return false;
    }

    Wire.requestFrom((uint8_t)AS5600_ADDR,
                     (uint8_t)1);

    if (Wire.available() < 1)
    {
        return false;
    }

    uint8_t status = Wire.read();

    return (status & (1 << 5));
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

// float AS5600_ReadAngleDegrees(void)
// {
//     if (!AS5600_IsMagnetDetected())
//     {
//         return -1.0f;
//     }

//     uint16_t raw = AS5600_ReadRawAngle();
//     float angle =
//         ((float)raw * 360.0f) / 4096.0f;

//     float position_mm =
//         (angle * 10.0f) / 360.0f;

//     Serial.printf(
//         "RAW=%u ANGLE=%.2f deg POS=%.3f mm\n",
//         raw,
//         angle,
//         position_mm);

//     return ((float)raw * 360.0f) / 4096.0f;
// }
float AS5600_ReadAngleDegrees(void)
{
    if (!AS5600_IsMagnetDetected())
    {
        Serial.println("AS5600: Magnet NOT detected!");
        return -1.0f;
    }

    uint16_t raw = AS5600_ReadRawAngle();

    // Common angle calculation
    float angle = ((float)raw * 360.0f) / 4096.0f;

    // ---------- OLD FORMULA ----------
    // float position_old_mm = angle * 0.157f;

    // ---------- NEW FORMULA ----------
    float position_new_mm = (angle - 25.0f) * 0.157f;

    // ---------- NEAT PRINT ----------
    Serial.println("----- AS5600 READING -----");
    if (millis() - printTimer >= 500)
    {
        // ✅ RAW + ANGLE in one line
        Serial.printf("RAW=%u | ANGLE=%.2f deg\n", raw, angle);
        Serial.println("---- Position Calculation ----");
        // Serial.printf("OLD (no offset)  : %.3f mm\n", position_old_mm);
        Serial.printf("NEW (25deg corr) : %.3f mm\n", position_new_mm);
        Serial.println("------------------------------\n");
    }

    return position_new_mm;
    // return angle;
}
