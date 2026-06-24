// THIS CODE IS TO CHECK IF HALL EFFECT SENSOR IS WORKING OR NOT (UART + I2C)

// #include <Arduino.h>
// #include <Wire.h>

// /* ===== CONFIG ===== */
// #define LED_PIN 2              // Built-in LED (change if needed)
// #define AS5600_ADDR 0x36       // I2C address of AS5600

// #define SDA_PIN 21
// #define SCL_PIN 22

// /* ===== FUNCTIONS ===== */

// // Read raw angle (12-bit: 0–4095)
// uint16_t readAS5600RawAngle()
// {
//     Wire.beginTransmission(AS5600_ADDR);
//     Wire.write(0x0C); // RAW ANGLE register (high byte)
//     Wire.endTransmission(false);

//     Wire.requestFrom(AS5600_ADDR, 2);

//     if (Wire.available() == 2)
//     {
//         uint8_t highByte = Wire.read();
//         uint8_t lowByte  = Wire.read();

//         return ((highByte << 8) | lowByte) & 0x0FFF; // 12-bit value
//     }

//     return 0;
// }

// // Convert to degrees
// float rawToDegrees(uint16_t raw)
// {
//     return (raw * 360.0f) / 4096.0f;
// }

// /* ===== SETUP ===== */
// void setup()
// {
//     pinMode(LED_PIN, OUTPUT);

//     Serial.begin(115200);
//     delay(1000);

//     Serial.println("ESP32 + AS5600 Test Start");

//     Wire.begin(SDA_PIN, SCL_PIN);

//     Serial.println("I2C Initialized");
// }

// /* ===== LOOP ===== */
// void loop()
// {
//     static uint32_t lastBlink = 0;
//     static uint32_t lastPrint = 0;
//     static bool ledState = false;

//     uint32_t now = millis();

//     /* ----- LED BLINK ----- */
//     if (now - lastBlink > 500)
//     {
//         lastBlink = now;
//         ledState = !ledState;
//         digitalWrite(LED_PIN, ledState);
//     }

//     /* ----- SENSOR READ + UART ----- */
//     if (now - lastPrint > 1000)
//     {
//         lastPrint = now;

//         uint16_t raw = readAS5600RawAngle();
//         float angle = rawToDegrees(raw);

//         Serial.print("Raw: ");
//         Serial.print(raw);

//         Serial.print(" | Angle: ");
//         Serial.print(angle);
//         Serial.println(" deg");
//     }
// }