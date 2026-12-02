#pragma once
#include <Arduino.h>

enum class ControlMode {
  VOLUME,
  STATION
};

class UiOled {
public:
  void begin();
  void renderTestScreen(ControlMode mode, int stationIdx, int totalStations,
                        const char* stationName, int volume, const char* statusText);
};