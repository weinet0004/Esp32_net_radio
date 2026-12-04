#include "wifi_ui.h"
#include <WiFi.h>
#include <Preferences.h>
#include "config.h"

static const char* CHARS_LOWER   = "abcdefghijklmnopqrstuvwxyz";
static const char* CHARS_UPPER   = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char* CHARS_DIGITS  = "0123456789";
static const char* CHARS_SYMBOLS = "!@#$%^&*()-_=+[]{};:,.?/";

// 方式 A 尾端功能指令索引
static constexpr int CMD_ABC    = 0;
static constexpr int CMD_UPPER  = 1;
static constexpr int CMD_123    = 2;
static constexpr int CMD_SYM    = 3;
static constexpr int CMD_DEL    = 4;
static constexpr int CMD_OK     = 5;
static constexpr int CMD_ESC    = 6;
static constexpr int CMD_COUNT  = 7;

static const char* CMD_LABELS[CMD_COUNT] = {
  "abc", "ABC", "123", "!@#", "DEL", "OK", "ESC"
};

bool WifiSetupUi::loadSavedCredentials(String& outSsid, String& outPass) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    return false;
  }
  outSsid = prefs.getString(NVS_KEY_SSID, "");
  outPass = prefs.getString(NVS_KEY_PASS, "");
  prefs.end();
  return outSsid.length() > 0;
}

void WifiSetupUi::saveCredentials(const String& ssid, const String& pass) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return;
  }
  prefs.putString(NVS_KEY_SSID, ssid);
  prefs.putString(NVS_KEY_PASS, pass);
  prefs.end();
}

void WifiSetupUi::clearCredentials() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return;
  }
  prefs.remove(NVS_KEY_SSID);
  prefs.remove(NVS_KEY_PASS);
  prefs.end();
}

void WifiSetupUi::scanNetworks() {
  _itemCount = 0;

  // 第 0 筆固定為重新掃描
  _items[_itemCount++] = {"< Rescan >", 0, true, true};

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int n = WiFi.scanNetworks(false, false);
  for (int i = 0; i < n && _itemCount < 24; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) {
      continue;
    }
    int32_t rssi = WiFi.RSSI(i);
    bool open = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);

    // 相同 SSID 僅保留訊號最強者
    int dupIdx = -1;
    for (int j = 1; j < _itemCount; j++) {
      if (_items[j].ssid == ssid) {
        dupIdx = j;
        break;
      }
    }
    if (dupIdx >= 0) {
      if (rssi > _items[dupIdx].rssi) {
        _items[dupIdx].rssi = rssi;
        _items[dupIdx].open = open;
      }
    } else {
      _items[_itemCount++] = {ssid, rssi, open, false};
    }
  }
  WiFi.scanDelete();

  // 依 RSSI 由強到弱排序（保留 index 0 為 < Rescan >）
  for (int i = 1; i < _itemCount - 1; i++) {
    for (int j = i + 1; j < _itemCount; j++) {
      if (_items[j].rssi > _items[i].rssi) {
        ScanItem tmp = _items[i];
        _items[i] = _items[j];
        _items[j] = tmp;
      }
    }
  }
}

int WifiSetupUi::getScanCount() const {
  return _itemCount;
}

const ScanItem& WifiSetupUi::getScanItem(int index) const {
  return _items[index];
}

const char* WifiSetupUi::currentCharset() const {
  switch (_group) {
    case CharsetGroup::UPPER:   return CHARS_UPPER;
    case CharsetGroup::DIGITS:  return CHARS_DIGITS;
    case CharsetGroup::SYMBOLS: return CHARS_SYMBOLS;
    case CharsetGroup::LOWER:
    default:                    return CHARS_LOWER;
  }
}

int WifiSetupUi::tokenCount() const {
  return static_cast<int>(strlen(currentCharset())) + CMD_COUNT;
}

void WifiSetupUi::ensureCursorInRange() {
  int total = tokenCount();
  if (total <= 0) {
    _tokenCursor = 0;
    return;
  }
  _tokenCursor = ((_tokenCursor % total) + total) % total;
}

void WifiSetupUi::startPasswordInput(const String& ssid) {
  _targetSsid = ssid;
  _password = "";
  _group = CharsetGroup::LOWER;
  _tokenCursor = 0;
}

void WifiSetupUi::cycleCharsetGroup() {
  uint8_t next = (static_cast<uint8_t>(_group) + 1) % static_cast<uint8_t>(CharsetGroup::COUNT);
  _group = static_cast<CharsetGroup>(next);
  ensureCursorInRange();
}

int WifiSetupUi::handlePasswordInput(int delta, bool click, bool longPress, String& outPass) {
  // 方式 B：長按直接切換字元群組
  if (longPress) {
    cycleCharsetGroup();
    return 0;
  }

  if (delta != 0) {
    _tokenCursor += delta;
    ensureCursorInRange();
  }

  if (click) {
    const char* cs = currentCharset();
    int charLen = static_cast<int>(strlen(cs));

    if (_tokenCursor < charLen) {
      if (_password.length() < 64) {
        _password += cs[_tokenCursor];
      }
    } else {
      int cmd = _tokenCursor - charLen;
      switch (cmd) {
        case CMD_ABC:
          _group = CharsetGroup::LOWER;
          _tokenCursor = 0;
          break;
        case CMD_UPPER:
          _group = CharsetGroup::UPPER;
          _tokenCursor = 0;
          break;
        case CMD_123:
          _group = CharsetGroup::DIGITS;
          _tokenCursor = 0;
          break;
        case CMD_SYM:
          _group = CharsetGroup::SYMBOLS;
          _tokenCursor = 0;
          break;
        case CMD_DEL:
          if (_password.length() > 0) {
            _password.remove(_password.length() - 1);
          }
          break;
        case CMD_OK:
          outPass = _password;
          return 1;
        case CMD_ESC:
          return -1;
        default:
          break;
      }
    }
  }

  return 0;
}

void WifiSetupUi::drawScanScreen(U8G2& u8g2, int cursorIndex, int scrollOffset) const {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);

  u8g2.drawStr(0, 10, "Wi-Fi Scan (Click:Sel)");
  u8g2.drawHLine(0, 13, 128);

  constexpr int visibleRows = 4;
  for (int row = 0; row < visibleRows; row++) {
    int idx = scrollOffset + row;
    if (idx >= _itemCount) {
      break;
    }

    int yTop = 16 + row * 12;
    bool selected = (idx == cursorIndex);

    if (selected) {
      u8g2.setDrawColor(1);
      u8g2.drawBox(0, yTop - 1, 128, 12);
      u8g2.setDrawColor(0);
    } else {
      u8g2.setDrawColor(1);
    }

    if (_items[idx].isRescan) {
      u8g2.drawStr(2, yTop + 8, "< Rescan >");
    } else {
      char line[24];
      String shortSsid = _items[idx].ssid;
      if (shortSsid.length() > 14) {
        shortSsid = shortSsid.substring(0, 14);
      }
      snprintf(line, sizeof(line), "%s%s %lddB",
               shortSsid.c_str(),
               _items[idx].open ? "*" : "",
               static_cast<long>(_items[idx].rssi));
      u8g2.drawStr(2, yTop + 8, line);
    }
  }

  u8g2.setDrawColor(1);
  u8g2.sendBuffer();
}

void WifiSetupUi::drawPasswordScreen(U8G2& u8g2) const {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);

  // 第 1 列：SSID 與目前群組提示
  const char* grpTag = "abc";
  if (_group == CharsetGroup::UPPER)   grpTag = "ABC";
  if (_group == CharsetGroup::DIGITS)  grpTag = "123";
  if (_group == CharsetGroup::SYMBOLS) grpTag = "!@#";

  char hdr[28];
  String ssidShow = _targetSsid;
  if (ssidShow.length() > 14) {
    ssidShow = ssidShow.substring(0, 14);
  }
  snprintf(hdr, sizeof(hdr), "%s [%s]", ssidShow.c_str(), grpTag);
  u8g2.drawStr(0, 9, hdr);

  // 第 2 列：密碼明碼顯示框（超過 18 字元顯示尾端）
  u8g2.drawFrame(0, 12, 128, 15);
  String passShow = _password;
  if (passShow.length() > 19) {
    passShow = passShow.substring(passShow.length() - 19);
  }
  u8g2.drawStr(3, 23, passShow.c_str());

  // 第 3 列：快速提示列
  u8g2.drawStr(0, 38, "Clk:Inp/Act LP:Grp");

  // 第 4 列：單排捲動字元帶 + 方式 A 功能鍵
  const char* cs = currentCharset();
  int charLen = static_cast<int>(strlen(cs));
  int total = charLen + CMD_COUNT;

  auto tokenText = [&](int idx, char* buf, size_t len) {
    idx = ((idx % total) + total) % total;
    if (idx < charLen) {
      snprintf(buf, len, "%c", cs[idx]);
    } else {
      snprintf(buf, len, "%s", CMD_LABELS[idx - charLen]);
    }
  };

  char left2[8], left1[8], center[8], right1[8], right2[8];
  tokenText(_tokenCursor - 2, left2, sizeof(left2));
  tokenText(_tokenCursor - 1, left1, sizeof(left1));
  tokenText(_tokenCursor,     center, sizeof(center));
  tokenText(_tokenCursor + 1, right1, sizeof(right1));
  tokenText(_tokenCursor + 2, right2, sizeof(right2));

  u8g2.drawStr(2,  58, left2);
  u8g2.drawStr(22, 58, left1);
  u8g2.drawStr(88, 58, right1);
  u8g2.drawStr(108, 58, right2);

  // 游標置中反白框（支援單字元或 3 字元指令寬度）
  int boxW = (strlen(center) > 1) ? 26 : 14;
  int boxX = 64 - (boxW / 2);
  u8g2.setDrawColor(1);
  u8g2.drawBox(boxX, 46, boxW, 16);
  u8g2.setDrawColor(0);
  int textX = boxX + (boxW - static_cast<int>(strlen(center)) * 6) / 2;
  u8g2.drawStr(textX, 58, center);
  u8g2.setDrawColor(1);

  u8g2.sendBuffer();
}