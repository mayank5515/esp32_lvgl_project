#ifndef HX711_H
#define HX711_H

#include <Arduino.h>

class HX711
{
public:
    enum Gain : uint8_t
    {
        GAIN_128 = 1,
        GAIN_32 = 2,
        GAIN_64 = 3
    };

    HX711();

    // Initialize DATA and CLK pins
    void begin(uint8_t dataPin,
               uint8_t clockPin,
               Gain gain = GAIN_128);

    // Check whether HX711 has new data
    bool isReady() const;

    // Wait for HX711 to become ready
    bool waitReady(uint32_t timeoutMs = 0) const;

    // Read raw 24-bit ADC value
    int32_t read();

    // Read only if data is ready
    bool readIfReady(int32_t &value);

    // Average multiple readings
    int32_t readAverage(uint8_t samples);

    // Change channel/gain
    void setGain(Gain gain);

    // Power management
    void powerDown();
    void powerUp();

    // Tare / calibration
    bool tare(uint8_t samples = 10);

    int32_t getOffset() const;
    void setOffset(int32_t offset);

    void setScale(float scale);
    float getScale() const;

    // Return calibrated value
    float getUnits(uint8_t samples = 1);

private:
    uint8_t _dataPin;
    uint8_t _clockPin;

    Gain _gain;

    int32_t _offset;
    float _scale;

    uint8_t gainPulses() const;

    void pulseClock();
};

#endif