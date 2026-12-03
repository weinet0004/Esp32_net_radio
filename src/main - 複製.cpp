#include <Arduino.h>
#include "pins.h"
#include "config.h"
#include "rotary_input.h"
#include "ui_oled.h"

RotaryInput encoder;
UiOled oled;

// 測試用假電台清單（步驟三會換成真實串流 URL）
const char* TEST_STATIONS[] = {
  "ICRT FM 100.7",
  "Jazz24 Live",
  "Classical FM",
  "LoFi Chill Radio"
};
constexpr int TOTAL_STATIONS = sizeof(TEST_STATIONS) / sizeof(TEST_STATIONS[0]);

ControlMode currentMode = ControlMode::VOLUME;
int currentStation = 0;
int currentVolume  = VOLUME_DEFAULT;
bool needRedraw    = true;

void setup() {
  Serial.begin(115200);
  delay(500);

  encoder.begin(PIN_ENC_CLK, PIN_ENC_DT, PIN_ENC_SW);
  oled.begin();

  Serial.println("Step 2 Ready: OLED + KY-040 Test");
}

void loop() {
  encoder.update();

  if (encoder.consumeClick()) {
    currentMode = (currentMode == ControlMode::VOLUME)
                    ? ControlMode::STATION
                    : ControlMode::VOLUME;
    needRedraw = true;
    Serial.printf("Mode switched to: %s\n",
                  currentMode == ControlMode::VOLUME ? "VOLUME" : "STATION");
  }

  int delta = encoder.consumeDelta();
  if (delta != 0) {
    if (currentMode == ControlMode::VOLUME) {
      currentVolume = constrain(currentVolume + delta, VOLUME_MIN, VOLUME_MAX);
      Serial.printf("Volume: %d\n", currentVolume);
    } else {
      currentStation = (currentStation + delta + TOTAL_STATIONS) % TOTAL_STATIONS;
      Serial.printf("Station [%d]: %s\n", currentStation + 1, TEST_STATIONS[currentStation]);
    }
    needRedraw = true;
  }

  if (needRedraw) {
    oled.renderTestScreen(
      currentMode,
      currentStation,
      TOTAL_STATIONS,
      TEST_STATIONS[currentStation],
      currentVolume,
      "Step 2: UI & Knob OK"
    );
    needRedraw = false;
  }
}