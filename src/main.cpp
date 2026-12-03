#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("boot ok");
  Serial.printf("PSRAM size: %d\n", ESP.getPsramSize());
}

void loop() {
  delay(1000);
}