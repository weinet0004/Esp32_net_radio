#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

class SpectrumVis {
public:
  static constexpr int FFT_SAMPLES = 256;
  static constexpr int BAR_COUNT   = 20;

  void begin();
  void pushStereoPcm(const int16_t* stereoSamples, size_t samplePairs);
  void updateAndDraw(U8G2& u8g2, const char* stationName, int volume);

private:
  // 環形緩衝區（大小為 2 的次方，方便做位元遮罩）
  static constexpr int RING_SIZE = 512;
  static constexpr int RING_MASK = RING_SIZE - 1;

  float _ringBuf[RING_SIZE];
  volatile int _writeIdx = 0;

  // FFT 工作陣列
  double _vReal[FFT_SAMPLES];
  double _vImag[FFT_SAMPLES];

  // 20 根柱子的目前高度與峰值平滑值
  float _barHeights[BAR_COUNT];
  float _peakHold[BAR_COUNT];

  void computeSpectrum(int volume);
};

// 全域單例供 audio_process_i2s 回呼存取
extern SpectrumVis gSpectrumVis;