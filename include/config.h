#pragma once

// OLED 設定 (SSD1306 128x64 I2C)
constexpr int OLED_WIDTH  = 128;
constexpr int OLED_HEIGHT = 64;

// 音量範圍設定 (ESP32-audioI2S 支援 0 ~ 21)
constexpr int VOLUME_MIN     = 0;
constexpr int VOLUME_MAX     = 21;
constexpr int VOLUME_DEFAULT = 10;

// KY-040 按鍵防抖與長按時間 (ms)
constexpr unsigned long BTN_DEBOUNCE_MS   = 40;
constexpr unsigned long BTN_LONG_PRESS_MS = 600;

// 無操作自動進入視覺化器的時間 (10 秒)
constexpr unsigned long IDLE_VISUALIZER_MS = 10000;

// NVS 儲存設定
constexpr const char* NVS_NAMESPACE   = "webradio";
constexpr const char* NVS_KEY_SSID    = "wifi_ssid";
constexpr const char* NVS_KEY_PASS    = "wifi_pass";
constexpr const char* NVS_KEY_STATION = "last_ch";

struct RadioStation {
  const char* name;
  const char* url;
  bool favorite;
};

// 第 0 筆為預設首台：ICRT
static const RadioStation DEFAULT_STATIONS[] = {
  {"ICRT",           "https://stream.rcs.revma.com/nkdfurztxp3vv",               true},
  {"KPR Jabberwocky", "http://kidspublicradio.got.net:8000/jabberwocky",               false},
  {"KPR Pipsqueaks",  "https://ice1.somafm.com/groovesalad-128-mp3",            false},
  {"KPR Lullaby ",  "http://kidspublicradio2.got.net:8000/lullaby",            false},  
  {"Disney Park Radio",   "https://cheetah.streemlion.com/dparkradiobackground",              true}
};
constexpr int DEFAULT_STATION_COUNT = sizeof(DEFAULT_STATIONS) / sizeof(DEFAULT_STATIONS[0]);