#include "MMC5603.h"
#include <math.h>

// MMC5603 registers
#define MMC5603_REG_XOUT0 0x00
#define MMC5603_REG_XOUT1 0x01
#define MMC5603_REG_YOUT0 0x02
#define MMC5603_REG_YOUT1 0x03
#define MMC5603_REG_ZOUT0 0x04
#define MMC5603_REG_ZOUT1 0x05

#define MMC5603_REG_XOUT2 0x06
#define MMC5603_REG_YOUT2 0x07
#define MMC5603_REG_ZOUT2 0x08

#define MMC5603_REG_STATUS 0x18
#define MMC5603_REG_CTRL0 0x1B
#define MMC5603_REG_CTRL1 0x1C
#define MMC5603_REG_CTRL2 0x1D

// CTRL0 bits
#define MMC5603_TAKE_MEAS_M 0x01
#define MMC5603_TAKE_MEAS_T 0x02

// STATUS bits
#define MMC5603_MEAS_M_DONE 0x40

// CTRL2 bits
#define MMC5603_CMM_FREQ_EN 0x80

MMC5603::MMC5603(TwoWire &wire, uint8_t address)
{
    _wire = &wire;
    _address = address;
}

bool MMC5603::begin()
{
    // Check communication first
    if (!isConnected())
    {
        return false;
    }

    // Reset/clear control configuration
    writeRegister(MMC5603_REG_CTRL0, 0x00);
    writeRegister(MMC5603_REG_CTRL1, 0x00);
    writeRegister(MMC5603_REG_CTRL2, 0x00);

    delay(10);

    return true;
}

bool MMC5603::isConnected()
{
    _wire->beginTransmission(_address);

    return (_wire->endTransmission() == 0);
}

uint8_t MMC5603::getAddress() const
{
    return _address;
}

bool MMC5603::writeRegister(uint8_t reg, uint8_t value)
{
    _wire->beginTransmission(_address);

    _wire->write(reg);
    _wire->write(value);

    return (_wire->endTransmission() == 0);
}

bool MMC5603::readRegisters(uint8_t reg, uint8_t *data, uint8_t length)
{
    _wire->beginTransmission(_address);
    _wire->write(reg);

    if (_wire->endTransmission(false) != 0)
    {
        return false;
    }

    uint8_t received = _wire->requestFrom(
        (int)_address,
        (int)length);

    if (received != length)
    {
        return false;
    }

    for (uint8_t i = 0; i < length; i++)
    {
        data[i] = _wire->read();
    }

    return true;
}

bool MMC5603::triggerMeasurement()
{
    // Trigger magnetic measurement
    return writeRegister(
        MMC5603_REG_CTRL0,
        MMC5603_TAKE_MEAS_M);
}

bool MMC5603::waitForMeasurement()
{
    const uint32_t timeout = 100;

    uint32_t startTime = millis();

    while ((millis() - startTime) < timeout)
    {
        uint8_t status = 0;

        if (!readRegisters(
                MMC5603_REG_STATUS,
                &status,
                1))
        {
            return false;
        }

        if (status & MMC5603_MEAS_M_DONE)
        {
            return true;
        }

        delay(1);
    }

    return false;
}

uint32_t MMC5603::convert20Bit(
    uint8_t msb,
    uint8_t mid,
    uint8_t lsb)
{
    /*
     * MMC5603 provides 20-bit measurement data.
     *
     * XOUT0 = bits 19:12
     * XOUT1 = bits 11:4
     * XOUT2 = bits 3:0
     */

    uint32_t value = 0;

    value |= ((uint32_t)msb << 12);
    value |= ((uint32_t)mid << 4);
    value |= ((uint32_t)(lsb & 0x0F));

    return value;
}

bool MMC5603::readMagnetometer(
    int32_t &x,
    int32_t &y,
    int32_t &z)
{
    if (!triggerMeasurement())
    {
        return false;
    }

    if (!waitForMeasurement())
    {
        return false;
    }

    uint8_t data[9];

    /*
     * Read:
     *
     * XOUT0
     * XOUT1
     * XOUT2
     * YOUT0
     * YOUT1
     * YOUT2
     * ZOUT0
     * ZOUT1
     * ZOUT2
     */

    if (!readRegisters(
            MMC5603_REG_XOUT0,
            data,
            9))
    {
        return false;
    }

    uint32_t rawX = convert20Bit(
        data[0],
        data[1],
        data[2]);

    uint32_t rawY = convert20Bit(
        data[3],
        data[4],
        data[5]);

    uint32_t rawZ = convert20Bit(
        data[6],
        data[7],
        data[8]);

    /*
     * MMC5603 20-bit output is unsigned.
     *
     * The zero-field output is approximately at the
     * middle of the 20-bit range.
     *
     * Convert it to signed representation by
     * subtracting the midpoint.
     */

    x = (int32_t)rawX - 524288;
    y = (int32_t)rawY - 524288;
    z = (int32_t)rawZ - 524288;

    return true;
}

bool MMC5603::readMagnetometerGauss(
    float &x,
    float &y,
    float &z)
{
    int32_t rawX;
    int32_t rawY;
    int32_t rawZ;

    if (!readMagnetometer(
            rawX,
            rawY,
            rawZ))
    {
        return false;
    }

    /*
     * MMC5603 20-bit sensitivity:
     *
     * Approximately 16384 counts / Gauss.
     */

    x = (float)rawX / 16384.0f;
    y = (float)rawY / 16384.0f;
    z = (float)rawZ / 16384.0f;

    return true;
}

float MMC5603::getMagnitude(
    float x,
    float y,
    float z)
{
    return sqrtf(
        (x * x) +
        (y * y) +
        (z * z));
}