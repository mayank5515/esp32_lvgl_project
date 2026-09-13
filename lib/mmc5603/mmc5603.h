#ifndef MMC5603_H
#define MMC5603_H

#include <Arduino.h>
#include <Wire.h>

class MMC5603
{
public:
    // Default MMC5603 I2C address
    static constexpr uint8_t DEFAULT_ADDRESS = 0x30;

    MMC5603(TwoWire &wire = Wire, uint8_t address = DEFAULT_ADDRESS);

    bool begin();

    // Read magnetic field values
    bool readMagnetometer(int32_t &x, int32_t &y, int32_t &z);

    // Read magnetic field values converted to Gauss
    bool readMagnetometerGauss(float &x, float &y, float &z);

    // Calculate magnetic field magnitude
    float getMagnitude(float x, float y, float z);

    // Check whether sensor is responding
    bool isConnected();

    uint8_t getAddress() const;

private:
    TwoWire *_wire;
    uint8_t _address;

    bool writeRegister(uint8_t reg, uint8_t value);
    bool readRegisters(uint8_t reg, uint8_t *data, uint8_t length);

    bool triggerMeasurement();
    bool waitForMeasurement();

    uint32_t convert20Bit(uint8_t msb, uint8_t mid, uint8_t lsb);
};

#endif