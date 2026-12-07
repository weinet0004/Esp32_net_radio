#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Audio.h>
#include <Preferences.h>
#include <math.h>
#include "pins.h"
#include "config.h"
#include "rotary_input.h"
#include "wifi_ui.h"

enum class AppState : uint8_t {
  WIFI_SCAN,
  WIFI_PASS,
  WIFI_CONNECTING,
  RADIO_MAIN,
  VISUALIZER
};

enum class ToolItem : uint8_t {
  CH = 0,
  VOL,
  SET,
  FAV,
  COUNT
};

enum class AdjustTarget : uint8_t {
  NONE = 0,
  CH,
  VOL,
  SET_MENU,
  FAV
};

static const char* TOOL_LABELS[static_cast<int>(ToolItem::COUNT)] = {
  "CH", "VOL", "SET", "FAV"
};

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);
RotaryInput encoder;
WifiSetupUi wifiUi;
Audio audio;

AppState appState = AppState::WIFI_SCAN;

// Wi-Fi 掃描與密碼狀態
int scanCursor = 0;
int scanScroll = 0;
String pendingSsid;
String pendingPass;
bool pendingOpen = false;
unsigned long wifiConnectStartMs = 0;

// 方案 C 主畫面與電台狀態
ToolItem activeTool = ToolItem::CH;
AdjustTarget adjustTarget = AdjustTarget::NONE;
int currentStation = 0;
int currentVolume  = VOLUME_DEFAULT;
bool onlyFavList   = false;
int setCursor      = 0;
bool needRedraw    = true;

// 閒置計時與視覺化器刷新計時
unsigned long lastInputMs = 0;
unsigned long lastVisDrawMs = 0;

int loadLastStationIndex() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    return 0;
  }
  int idx = prefs.getInt(NVS_KEY_STATION, 0);
  prefs.end();
  if (idx < 0 || idx >= DEFAULT_STATION_COUNT) {
    return 0;
  }
  return idx;
}

void saveLastStationIndex(int idx) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return;
  }
  prefs.putInt(NVS_KEY_STATION, idx);
  prefs.end();
}

int nextStationIndex(int fromIdx, int step, bool favOnly) {
  int count = DEFAULT_STATION_COUNT;
  if (count <= 0) return 0;

  int idx = fromIdx;
  int attempts = 0;
  while (attempts < count * 2) {
    idx = ((idx + step) % count + count) % count;
    if (!favOnly || DEFAULT_STATIONS[idx].favorite) {
      return idx;
    }
    attempts++;
  }
  return fromIdx;
}

void startPlayCurrentStation() {
  saveLastStationIndex(currentStation);
  if (WiFi.status() == WL_CONNECTED) {
    audio.connecttohost(DEFAULT_STATIONS[currentStation].url);
  }
}

void beginWiFiConnect(const String& ssid, const String& pass) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  wifiConnectStartMs = millis();
  appState = AppState::WIFI_CONNECTING;
  needRedraw = true;
}

void drawConnectingScreen() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(0, 14, "Connecting Wi-Fi...");
  String s = pendingSsid;
  if (s.length() > 20) s = s.substring(0, 20);
  u8g2.drawStr(0, 32, s.c_str());
  u8g2.drawStr(0, 52, "Please wait...");
  u8g2.sendBuffer();
}

void drawRadioMainScreen() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);

  // 頂部 Tool Bar：CH | VOL | SET | FAV
  for (int i = 0; i < static_cast<int>(ToolItem::COUNT); i++) {
    int x = i * 32;
    bool isSelected = (static_cast<int>(activeTool) == i);
    bool isEditing  = isSelected && (adjustTarget != AdjustTarget::NONE);

    if (isSelected) {
      u8g2.setDrawColor(1);
      u8g2.drawBox(x, 0, 30, 13);
      u8g2.setDrawColor(0);
    } else {
      u8g2.setDrawColor(1);
      u8g2.drawFrame(x, 0, 30, 13);
    }

    int labelLen = static_cast<int>(strlen(TOOL_LABELS[i])) * 6;
    int textX = x + (30 - labelLen) / 2;
    u8g2.drawStr(textX, 10, TOOL_LABELS[i]);
    u8g2.setDrawColor(1);

    if (isEditing) {
      u8g2.drawPixel(x + 15, 14);
    }
  }

  u8g2.drawHLine(0, 16, 128);

  if (adjustTarget == AdjustTarget::SET_MENU) {
    u8g2.drawStr(0, 30, setCursor == 0 ? "> Wi-Fi Setup" : "  Wi-Fi Setup");
    u8g2.drawStr(0, 44, setCursor == 1 ? "> Clear Wi-Fi" : "  Clear Wi-Fi");
    u8g2.drawStr(0, 60, "Click:Run  Long:Back");
  } else {
    char chLine[28];
    snprintf(chLine, sizeof(chLine), "#%d %s %s",
             currentStation + 1,
             DEFAULT_STATIONS[currentStation].name,
             DEFAULT_STATIONS[currentStation].favorite ? "[*]" : "");
    u8g2.drawStr(0, 31, chLine);

    const char* modeHint = "Rot:Tool Clk:Edit";
    if (adjustTarget == AdjustTarget::CH)  modeHint = "Rot:Station Clk:OK";
    if (adjustTarget == AdjustTarget::VOL) modeHint = "Rot:Volume  Clk:OK";
    if (adjustTarget == AdjustTarget::FAV) modeHint = onlyFavList ? "Filter: FAV ONLY" : "Filter: ALL CH";
    u8g2.drawStr(0, 44, modeHint);

    u8g2.drawStr(0, 60, "V");
    u8g2.drawFrame(12, 51, 86, 9);
    int fillW = map(currentVolume, VOLUME_MIN, VOLUME_MAX, 0, 82);
    if (fillW > 0) {
      u8g2.drawBox(14, 53, fillW, 5);
    }
    char vBuf[8];
    snprintf(vBuf, sizeof(vBuf), "%2d", currentVolume);
    u8g2.drawStr(104, 60, vBuf);
  }

  u8g2.sendBuffer();
}

void drawVisualizerScreen(unsigned long nowMs) {
  u8g2.clearBuffer();

  // 頂部顯示目前電台與音量
  u8g2.setFont(u8g2_font_6x10_tr);
  char topBuf[28];
  snprintf(topBuf, sizeof(topBuf), "%s  V:%d",
           DEFAULT_STATIONS[currentStation].name, currentVolume);
  u8g2.drawStr(0, 9, topBuf);
  u8g2.drawHLine(0, 12, 128);

  // 中央 20 根隨時間與音量起伏的垂直柱狀視覺化器
  constexpr int barCount = 20;
  constexpr int barW = 4;
  constexpr int gapW = 2;
  constexpr int totalW = barCount * (barW + gapW) - gapW;
  constexpr int startX = (128 - totalW) / 2;
  constexpr int baseY = 52;
  constexpr int maxBarH = 36;

  float t = nowMs * 0.0065f;
  float volScale = (currentVolume > 0) ? (0.25f + 0.75f * (currentVolume / 21.0f)) : 0.05f;

  for (int i = 0; i < barCount; i++) {
    float wave1 = 0.5f + 0.5f * sinf(t * 1.9f + i * 0.55f);
    float wave2 = 0.5f + 0.5f * sinf(t * 3.1f - i * 0.85f);
    float env   = 0.35f + 0.65f * sinf(t * 0.8f + i * 0.22f);
    float level = ((wave1 * 0.6f + wave2 * 0.4f) * env) * volScale;

    int h = static_cast<int>(level * maxBarH);
    if (h < 2) h = 2;
    if (h > maxBarH) h = maxBarH;

    int x = startX + i * (barW + gapW);
    int y = baseY - h;
    u8g2.drawBox(x, y, barW, h);
  }

  u8g2.drawStr(0, 63, "Turn/Click to wake");
  u8g2.sendBuffer();
}

void enterRadioMainImmediately() {
  currentStation = loadLastStationIndex();
  appState = AppState::RADIO_MAIN;
  lastInputMs = millis();
  drawRadioMainScreen();
  needRedraw = false;
  startPlayCurrentStation();
}

void setup() {
  Serial.begin(115200);
  delay(400);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  u8g2.begin();
  u8g2.enableUTF8Print();

  encoder.begin(PIN_ENC_CLK, PIN_ENC_DT, PIN_ENC_SW);

  audio.setPinout(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DIN);
  audio.setVolume(currentVolume);

  lastInputMs = millis();

  String savedSsid, savedPass;
  if (wifiUi.loadSavedCredentials(savedSsid, savedPass)) {
    pendingSsid = savedSsid;
    pendingPass = savedPass;
    beginWiFiConnect(savedSsid, savedPass);
  } else {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(0, 28, "No Wi-Fi saved.");
    u8g2.drawStr(0, 44, "Scanning...");
    u8g2.sendBuffer();

    wifiUi.scanNetworks();
    scanCursor = 0;
    scanScroll = 0;
    appState = AppState::WIFI_SCAN;
    needRedraw = true;
  }
}

void loop() {
  unsigned long nowMs = millis();

  if ((appState == AppState::RADIO_MAIN || appState == AppState::VISUALIZER) &&
      WiFi.status() == WL_CONNECTED) {
    audio.loop();
  }

  encoder.update();
  int delta = encoder.consumeDelta();
  bool click = encoder.consumeClick();
  bool longPress = encoder.consumeLongPress();

  bool hasInput = (delta != 0) || click || longPress;
  if (hasInput) {
    lastInputMs = nowMs;
  }

  if (appState == AppState::WIFI_SCAN) {
    int count = wifiUi.getScanCount();
    if (delta != 0 && count > 0) {
      scanCursor = ((scanCursor + delta) % count + count) % count;
      if (scanCursor < scanScroll) {
        scanScroll = scanCursor;
      } else if (scanCursor >= scanScroll + 4) {
        scanScroll = scanCursor - 3;
      }
      needRedraw = true;
    }

    if (click && count > 0) {
      const ScanItem& item = wifiUi.getScanItem(scanCursor);
      if (item.isRescan) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(0, 34, "Rescanning Wi-Fi...");
        u8g2.sendBuffer();
        wifiUi.scanNetworks();
        scanCursor = 0;
        scanScroll = 0;
        needRedraw = true;
      } else {
        pendingSsid = item.ssid;
        pendingOpen = item.open;
        if (pendingOpen) {
          pendingPass = "";
          wifiUi.saveCredentials(pendingSsid, pendingPass);
          beginWiFiConnect(pendingSsid, pendingPass);
        } else {
          wifiUi.startPasswordInput(pendingSsid);
          appState = AppState::WIFI_PASS;
          needRedraw = true;
        }
      }
    }

    if (needRedraw) {
      wifiUi.drawScanScreen(u8g2, scanCursor, scanScroll);
      needRedraw = false;
    }
    return;
  }

  if (appState == AppState::WIFI_PASS) {
    if (hasInput) {
      String entered;
      int res = wifiUi.handlePasswordInput(delta, click, longPress, entered);
      if (res == 1) {
        pendingPass = entered;
        wifiUi.saveCredentials(pendingSsid, pendingPass);
        beginWiFiConnect(pendingSsid, pendingPass);
      } else if (res == -1) {
        appState = AppState::WIFI_SCAN;
        needRedraw = true;
      } else {
        needRedraw = true;
      }
    }

    if (needRedraw) {
      wifiUi.drawPasswordScreen(u8g2);
      needRedraw = false;
    }
    return;
  }

  if (appState == AppState::WIFI_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      enterRadioMainImmediately();
      return;
    }

    if (nowMs - wifiConnectStartMs > 15000) {
      wifiUi.scanNetworks();
      scanCursor = 0;
      scanScroll = 0;
      appState = AppState::WIFI_SCAN;
      needRedraw = true;
    }

    if (needRedraw) {
      drawConnectingScreen();
      needRedraw = false;
    }
    return;
  }

  // 在視覺化器畫面時，只要有旋鈕轉動、短按或長按就立刻回到主畫面
  if (appState == AppState::VISUALIZER) {
    if (hasInput) {
      appState = AppState::RADIO_MAIN;
      needRedraw = true;
    } else if (nowMs - lastVisDrawMs >= 80) {
      lastVisDrawMs = nowMs;
      drawVisualizerScreen(nowMs);
    }
    return;
  }

  // AppState::RADIO_MAIN：超過 10 秒無操作自動切換到音頻視覺化器
  if (nowMs - lastInputMs >= IDLE_VISUALIZER_MS) {
    appState = AppState::VISUALIZER;
    lastVisDrawMs = 0;
    return;
  }

  if (longPress && adjustTarget != AdjustTarget::NONE) {
    adjustTarget = AdjustTarget::NONE;
    needRedraw = true;
  }

  if (adjustTarget == AdjustTarget::NONE) {
    if (delta != 0) {
      int totalTools = static_cast<int>(ToolItem::COUNT);
      int nextIdx = ((static_cast<int>(activeTool) + delta) % totalTools + totalTools) % totalTools;
      activeTool = static_cast<ToolItem>(nextIdx);
      needRedraw = true;
    }
    if (click) {
      switch (activeTool) {
        case ToolItem::CH:
          adjustTarget = AdjustTarget::CH;
          break;
        case ToolItem::VOL:
          adjustTarget = AdjustTarget::VOL;
          break;
        case ToolItem::SET:
          adjustTarget = AdjustTarget::SET_MENU;
          setCursor = 0;
          break;
        case ToolItem::FAV:
          onlyFavList = !onlyFavList;
          if (onlyFavList && !DEFAULT_STATIONS[currentStation].favorite) {
            currentStation = nextStationIndex(currentStation, 1, true);
            startPlayCurrentStation();
          }
          adjustTarget = AdjustTarget::FAV;
          break;
        default:
          break;
      }
      needRedraw = true;
    }
  } else if (adjustTarget == AdjustTarget::CH) {
    if (delta != 0) {
      currentStation = nextStationIndex(currentStation, delta, onlyFavList);
      startPlayCurrentStation();
      needRedraw = true;
    }
    if (click) {
      adjustTarget = AdjustTarget::NONE;
      needRedraw = true;
    }
  } else if (adjustTarget == AdjustTarget::VOL) {
    if (delta != 0) {
      currentVolume = constrain(currentVolume + delta, VOLUME_MIN, VOLUME_MAX);
      audio.setVolume(currentVolume);
      needRedraw = true;
    }
    if (click) {
      adjustTarget = AdjustTarget::NONE;
      needRedraw = true;
    }
  } else if (adjustTarget == AdjustTarget::FAV) {
    if (delta != 0) {
      currentStation = nextStationIndex(currentStation, delta, true);
      onlyFavList = true;
      startPlayCurrentStation();
      needRedraw = true;
    }
    if (click) {
      adjustTarget = AdjustTarget::NONE;
      needRedraw = true;
    }
  } else if (adjustTarget == AdjustTarget::SET_MENU) {
    if (delta != 0) {
      setCursor = (setCursor + (delta > 0 ? 1 : -1) + 2) % 2;
      needRedraw = true;
    }
    if (click) {
      if (setCursor == 0) {
        adjustTarget = AdjustTarget::NONE;
        wifiUi.scanNetworks();
        scanCursor = 0;
        scanScroll = 0;
        appState = AppState::WIFI_SCAN;
      } else {
        wifiUi.clearCredentials();
        adjustTarget = AdjustTarget::NONE;
        wifiUi.scanNetworks();
        scanCursor = 0;
        scanScroll = 0;
        appState = AppState::WIFI_SCAN;
      }
      needRedraw = true;
    }
  }

  if (needRedraw) {
    drawRadioMainScreen();
    needRedraw = false;
  }
}