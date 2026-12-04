#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

enum class CharsetGroup : uint8_t {
  LOWER = 0,
  UPPER,
  DIGITS,
  SYMBOLS,
  COUNT
};

struct ScanItem {
  String ssid;
  int32_t rssi;
  bool open;
  bool isRescan;
};

class WifiSetupUi {
public:
  bool loadSavedCredentials(String& outSsid, String& outPass);
  void saveCredentials(const String& ssid, const String& pass);
  void clearCredentials();

  void scanNetworks();
  int getScanCount() const;
  const ScanItem& getScanItem(int index) const;

  void startPasswordInput(const String& ssid);
  void cycleCharsetGroup();

  // 回傳值：0 = 仍在輸入中，1 = 確認完成（outPass 有效），-1 = 取消返回掃描列表
  int handlePasswordInput(int delta, bool click, bool longPress, String& outPass);

  void drawScanScreen(U8G2& u8g2, int cursorIndex, int scrollOffset) const;
  void drawPasswordScreen(U8G2& u8g2) const;

private:
  ScanItem _items[24];
  int _itemCount = 0;

  String _targetSsid;
  String _password;
  CharsetGroup _group = CharsetGroup::LOWER;
  int _tokenCursor = 0;

  const char* currentCharset() const;
  int tokenCount() const;
  void ensureCursorInRange();
};