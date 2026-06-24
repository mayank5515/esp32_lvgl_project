// #include <Arduino.h>
// #include <Wire.h>
// #include <TFT_eSPI.h>

// #define SDA_PIN 21
// #define SCL_PIN 22
// #define AS5600_ADDR 0x36

// TFT_eSPI tft = TFT_eSPI();

// /* ===== AS5600 FUNCTIONS ===== */
// uint16_t readAS5600RawAngle()
// {
//     Wire.beginTransmission(AS5600_ADDR);
//     Wire.write(0x0C);
//     Wire.endTransmission(false);

//     Wire.requestFrom(AS5600_ADDR, 2);

//     if (Wire.available() == 2)
//     {
//         uint8_t highByte = Wire.read();
//         uint8_t lowByte  = Wire.read();

//         return ((highByte << 8) | lowByte) & 0x0FFF;
//     }

//     return 0;
// }

// float rawToDegrees(uint16_t raw)
// {
//     return (raw * 360.0f) / 4096.0f;
// }

// bool isMagnetDetected()
// {
//     Wire.beginTransmission(AS5600_ADDR);
//     Wire.write(0x0B);  // STATUS register
//     Wire.endTransmission(false);

//     Wire.requestFrom(AS5600_ADDR, 1);

//     if (Wire.available())
//     {
//         uint8_t status = Wire.read();

//         // Bit 5 = MD (magnet detected)
//         return status & (1 << 5);
//     }

//     return false;
// }

// /* ===== SETUP ===== */
// void setup()
// {
//     Serial.begin(115200);
//     delay(1000);

//     Wire.begin(SDA_PIN, SCL_PIN);

//     tft.init();
//     tft.setRotation(0);
//     tft.fillScreen(TFT_BLACK);

//     // Static labels
//     tft.setTextFont(2);
//     tft.setTextColor(TFT_WHITE, TFT_BLACK);

//     tft.drawString("Angle:", 10, 10);
//     tft.drawString("Position:", 10, 60);
// }

// /* ===== LOOP ===== */

// void loop()
// {
//     bool magnetPresent = isMagnetDetected();

//     tft.setTextFont(2);
//     tft.setTextColor(TFT_YELLOW, TFT_BLACK);
//     tft.setTextPadding(140);

//     if (magnetPresent)
//     {
//         uint16_t raw = readAS5600RawAngle();
//         float angle = rawToDegrees(raw);
//         float position_mm = (angle / 360.0f) * 10.0f;

//         char buf1[20];
//         sprintf(buf1, "%.2f deg", angle);
//         tft.drawString(buf1, 10, 30);

//         char buf2[20];
//         sprintf(buf2, "%.2f mm", position_mm);
//         tft.drawString(buf2, 10, 80);
//     }
//     else
//     {
//         tft.drawString("No Magnet!", 10, 30);
//         tft.drawString("-- mm", 10, 80);
//     }

//     delay(200);
// }