// // ---------------------------- older setup code ------------------------------------------------- //

// //  BELOW CODE IS JUST FOR TESTING GPIO , UART , SPI + TODO: TRY I2C
// #include <Arduino.h>
// #include <SPI.h>

// #define LED_PIN 2

// SPIClass spi(VSPI);

// void testSPI()
// {
//   uint8_t tx = 0x55;

//   digitalWrite(5, LOW);

//   uint8_t rx = spi.transfer(tx);

//   digitalWrite(5, HIGH);

//   Serial.printf(
//       "[SPI] TX: 0x%02X  RX: 0x%02X\r\n",
//       tx,
//       rx);
// }

// void setup()
// {
//   Serial.begin(115200);

//   delay(1000);

//   Serial.println();
//   Serial.println("================================");
//   Serial.println("ESP32 PlatformIO Test");
//   Serial.println("================================");

//   pinMode(LED_PIN, OUTPUT);

//   pinMode(5, OUTPUT);
//   digitalWrite(5, HIGH);

//   spi.begin(
//       18, // SCK
//       19, // MISO
//       23, // MOSI
//       5   // CS
//   );

//   Serial.println("[OK] UART Initialized");
//   Serial.println("[OK] SPI Initialized");
//   Serial.println("[OK] LED Initialized");
// }

// void loop()
// {
//   static uint32_t lastBlink = 0;
//   static uint32_t lastSPI = 0;
//   static bool ledState = false;

//   if (millis() - lastBlink >= 500)
//   {
//     lastBlink = millis();

//     ledState = !ledState;

//     digitalWrite(
//         LED_PIN,
//         ledState);

//     Serial.printf(
//         "[UART] LED %s\r\n",
//         ledState ? "ON" : "OFF");
//   }

//   if (millis() - lastSPI >= 1000)
//   {
//     lastSPI = millis();

//     testSPI();
//   }
// }