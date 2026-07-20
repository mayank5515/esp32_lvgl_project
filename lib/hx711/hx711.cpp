#include "hx711.h"

HX711::HX711()
    : _dataPin(0),
      _clockPin(0),
      _gain(GAIN_128),
      _offset(0),
      _scale(1.0f)
{
}

void HX711::begin(uint8_t dataPin,
                  uint8_t clockPin,
                  Gain gain)
{
    _dataPin = dataPin;
    _clockPin = clockPin;
    _gain = gain;

    pinMode(_dataPin, INPUT);
    pinMode(_clockPin, OUTPUT);

    // CLK must remain LOW during normal operation
    digitalWrite(_clockPin, LOW);
}

bool HX711::isReady() const
{
    // HX711 pulls DATA LOW when a conversion is ready
    return digitalRead(_dataPin) == LOW;
}

bool HX711::waitReady(uint32_t timeoutMs) const
{
    uint32_t start = millis();

    while (!isReady())
    {
        if (timeoutMs != 0 &&
            (millis() - start) >= timeoutMs)
        {
            return false;
        }

        delay(1);
    }

    return true;
}

uint8_t HX711::gainPulses() const
{
    return static_cast<uint8_t>(_gain);
}

void HX711::pulseClock()
{
    digitalWrite(_clockPin, HIGH);

    delayMicroseconds(1);

    digitalWrite(_clockPin, LOW);

    delayMicroseconds(1);
}

int32_t HX711::read()
{
    // Wait for conversion to finish
    if (!waitReady())
    {
        return 0;
    }

    uint32_t data = 0;

    noInterrupts();

    // HX711 sends 24 bits, MSB first
    for (uint8_t i = 0; i < 24; i++)
    {
        digitalWrite(_clockPin, HIGH);

        delayMicroseconds(1);

        data <<= 1;

        if (digitalRead(_dataPin))
        {
            data |= 1;
        }

        digitalWrite(_clockPin, LOW);

        delayMicroseconds(1);
    }

    // Extra clock pulses select channel/gain
    for (uint8_t i = 0; i < gainPulses(); i++)
    {
        pulseClock();
    }

    interrupts();

    // Convert 24-bit two's complement
    // into a signed 32-bit integer
    if (data & 0x800000UL)
    {
        data |= 0xFF000000UL;
    }

    return static_cast<int32_t>(data);
}

bool HX711::readIfReady(int32_t &value)
{
    if (!isReady())
    {
        return false;
    }

    value = read();

    return true;
}

int32_t HX711::readAverage(uint8_t samples)
{
    if (samples == 0)
    {
        return 0;
    }

    int64_t total = 0;

    for (uint8_t i = 0; i < samples; i++)
    {
        total += read();
    }

    return static_cast<int32_t>(
        total / samples);
}

void HX711::setGain(Gain gain)
{
    _gain = gain;
}

void HX711::powerDown()
{
    digitalWrite(_clockPin, HIGH);

    // HX711 enters power-down after >60 us
    delayMicroseconds(80);
}

void HX711::powerUp()
{
    digitalWrite(_clockPin, LOW);
}

bool HX711::tare(uint8_t samples)
{
    if (samples == 0)
    {
        return false;
    }

    if (!waitReady(1000))
    {
        return false;
    }

    _offset = readAverage(samples);

    return true;
}

int32_t HX711::getOffset() const
{
    return _offset;
}

void HX711::setOffset(int32_t offset)
{
    _offset = offset;
}

void HX711::setScale(float scale)
{
    _scale = scale;
}

float HX711::getScale() const
{
    return _scale;
}

float HX711::getUnits(uint8_t samples)
{
    if (samples == 0)
    {
        return 0.0f;
    }

    int32_t raw = readAverage(samples);

    return (
        static_cast<float>(raw - _offset) / _scale);
}