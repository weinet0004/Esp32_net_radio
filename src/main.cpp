#include <Arduino.h>
#include "pins.h"

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=== ESP32-S3 N16R8 WebRadio Step 1 ===");
  Serial.printf("Flash Size: %u bytes\n", ESP.getFlashChipSize());
  Serial.printf("PSRAM Found: %s\n", psramFound() ? "YES" : "NO");
  if (psramFound()) {
    Serial.printf("Free PSRAM: %u bytes\n", ESP.getFreePsram());
  }
}

void loop() {
  delay(5000);
  Serial.printf("Uptime: %lu s | Free Heap: %u\n", millis() / 1000, ESP.getFreeHeap());
}