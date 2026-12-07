#include "spectrum_vis.h"
#include <arduinoFFT.h>
#include <math.h>

SpectrumVis gSpectrumVis;

static double sReal[SpectrumVis::FFT_SAMPLES];
static double sImag[SpectrumVis::FFT_SAMPLES];
static ArduinoFFT<double> sFft(sReal, sImag, SpectrumVis::FFT_SAMPLES, 44100.0);

void SpectrumVis::begin() {
  for (int i = 0; i < RING_SIZE; i++) {
    _ringBuf[i] = 0.0f;
  }
  for (int i = 0; i < BAR_COUNT; i++) {
    _barHeights[i] = 2.0f;
    _peakHold[i]   = 2.0f;
  }
  _writeIdx = 0;
}

void SpectrumVis::pushStereoPcm(const int16_t* stereoSamples, size_t samplePairs) {
  if (stereoSamples == nullptr || samplePairs == 0) {
    return;
  }

  int idx = _writeIdx;
  for (size_t i = 0; i < samplePairs; i++) {
    int32_t left  = stereoSamples[i * 2];
    int32_t right = stereoSamples[i * 2 + 1];
    float monoNorm = ((left + right) * 0.5f) / 32768.0f;
    _ringBuf[idx] = monoNorm;
    idx = (idx + 1) & RING_MASK;
  }
  _writeIdx = idx;
}

void SpectrumVis::computeSpectrum(int volume) {
  int startIdx = (_writeIdx - FFT_SAMPLES + RING_SIZE) & RING_MASK;
  for (int i = 0; i < FFT_SAMPLES; i++) {
    sReal[i] = static_cast<double>(_ringBuf[(startIdx + i) & RING_MASK]);
    sImag[i] = 0.0;
  }

  sFft.dcRemoval();
  sFft.windowing(FFTWindow::Hann, FFTDirection::Forward);
  sFft.compute(FFTDirection::Forward);
  sFft.complexToMagnitude();

  // 有效頻率 bin 範圍：bin 1 ~ (FFT_SAMPLES / 2 - 1)
  constexpr int maxBin = (FFT_SAMPLES / 2) - 1;
  constexpr float minBin = 1.0f;
  constexpr float maxBinF = static_cast<float>(maxBin);
  constexpr float maxBarH = 36.0f;

  // 音量為 0 時壓低柱高，有音量時保留動態感
  float volGain = (volume <= 0) ? 0.08f : (0.55f + 0.65f * (volume / 21.0f));

  for (int b = 0; b < BAR_COUNT; b++) {
    float t0 = static_cast<float>(b) / static_cast<float>(BAR_COUNT);
    float t1 = static_cast<float>(b + 1) / static_cast<float>(BAR_COUNT);

    // 對數映射讓低、中、高頻分布更均勻
    int binStart = static_cast<int>(minBin * powf(maxBinF / minBin, t0));
    int binEnd   = static_cast<int>(minBin * powf(maxBinF / minBin, t1));
    if (binStart < 1) binStart = 1;
    if (binEnd <= binStart) binEnd = binStart + 1;
    if (binEnd > maxBin) binEnd = maxBin;

    double peakMag = 0.0;
    for (int k = binStart; k <= binEnd; k++) {
      if (sReal[k] > peakMag) {
        peakMag = sReal[k];
      }
    }

    // 輕微高頻補償，讓高音柱子也有明顯起伏
    float trebleBoost = 1.0f + (static_cast<float>(b) / BAR_COUNT) * 1.35f;
    float normVal = static_cast<float>(peakMag / 24.0) * trebleBoost * volGain;
    float targetH = constrain(normVal * maxBarH, 2.0f, maxBarH);

    // 上升迅速、下降平滑
    if (targetH > _barHeights[b]) {
      _barHeights[b] = _barHeights[b] * 0.35f + targetH * 0.65f;
    } else {
      _barHeights[b] = _barHeights[b] * 0.78f + targetH * 0.22f;
    }

    if (_barHeights[b] > _peakHold[b]) {
      _peakHold[b] = _barHeights[b];
    } else {
      _peakHold[b] -= 0.9f;
      if (_peakHold[b] < _barHeights[b]) {
        _peakHold[b] = _barHeights[b];
      }
    }
  }
}

void SpectrumVis::updateAndDraw(U8G2& u8g2, const char* stationName, int volume) {
  computeSpectrum(volume);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);

  char topBuf[28];
  snprintf(topBuf, sizeof(topBuf), "%s  V:%d", stationName, volume);
  u8g2.drawStr(0, 9, topBuf);
  u8g2.drawHLine(0, 12, 128);

  constexpr int barW   = 4;
  constexpr int gapW   = 2;
  constexpr int totalW = BAR_COUNT * (barW + gapW) - gapW;
  constexpr int startX = (128 - totalW) / 2;
  constexpr int baseY  = 52;

  for (int i = 0; i < BAR_COUNT; i++) {
    int h = static_cast<int>(_barHeights[i]);
    if (h < 2) h = 2;
    int x = startX + i * (barW + gapW);
    int y = baseY - h;

    u8g2.drawBox(x, y, barW, h);

    // 峰值小點（Peak Dot）
    int py = baseY - static_cast<int>(_peakHold[i]) - 2;
    if (py >= 14 && py < y - 1) {
      u8g2.drawBox(x, py, barW, 1);
    }
  }

  u8g2.drawStr(0, 63, "Turn/Click to wake");
  u8g2.sendBuffer();
}

// 攔截 ESP32-audioI2S 送入 I2S 前的 PCM 樣本
// validSamples 為立體聲樣本對數（L/R 各算 1 個時，總 int16 數為 validSamples * 2）
void audio_process_i2s(int32_t* outBuff, int16_t validSamples, bool* continueI2S) {
  (void)continueI2S;
  if (outBuff != nullptr && validSamples > 0) {
    const int16_t* pcm16 = reinterpret_cast<const int16_t*>(outBuff);
    gSpectrumVis.pushStereoPcm(pcm16, static_cast<size_t>(validSamples));
  }
}