// VOR / localizer composite generator. Plain C++, no Arduino dependency, so it can be
// tested on a PC (see test/).
//
// Everything in the composite is a multiple of 30 Hz (9960 = 332 * 30), so at 48 kHz the
// whole signal repeats exactly every 1600 samples. The tables are computed once and the
// audio loop is integer-only, which keeps the FPU-less ESP32-C3 happy.
#pragma once
#include <math.h>
#include <stdint.h>

constexpr int   FS_HZ = 48000;
constexpr int   TAB_N = FS_HZ / 30;     // 1600 samples = one 30 Hz period
constexpr float KPI   = 3.14159265358979f;

// Levels from the KI 203 maintenance manual, section 5.3 / 5.4:
//   VOR composite 0.500 Vrms (30 Hz and 9960 Hz equally strong, 30 % modulation each)
//   LOC composite 0.333 Vrms (90 Hz and 150 Hz, 20 % modulation each when centered)
constexpr float VOR_TONE_PEAK_V = 0.500f;            // per tone
constexpr float LOC_TONE_PEAK_V = 0.333f;            // per tone at ddm = 0
constexpr float LOC_SUM_MOD     = 0.40f;             // m90 + m150
constexpr float LOC_DDM_PER_DOT = 0.091f / 3.0f;     // 0.091 ddm = 3 dots
constexpr float CAL_TONE_PEAK_V = 0.250f * 1.41421f; // 90 Hz, 0.250 Vrms

enum NavMode : uint8_t { MODE_VOR = 0, MODE_LOC = 1 };

struct NavSignal {
  NavMode mode    = MODE_VOR;
  float   radial  = 0;      // VOR: radial the aircraft is on, degrees FROM the station
  float   dots    = 0;      // LOC: needle deflection, + = right (90 Hz predominant)
  bool    toneA   = true;   // VOR: 30 Hz variable phase    LOC: 90 Hz
  bool    toneB   = true;   // VOR: 9960 Hz FM subcarrier   LOC: 150 Hz
  float   level   = 1.0f;   // 1.0 = nominal
  bool    calTone = false;  // plain 90 Hz at 0.250 Vrms for setting the gain
};

// Mixing coefficients, Q15, derived from NavSignal whenever a setting changes.
struct Mix {
  NavMode mode = MODE_VOR;
  int32_t sin30 = 0, cos30 = 0, sub = 0;   // VOR
  int32_t t90 = 0, t150 = 0;               // LOC
};

class CompositeGen {
 public:
  void begin() {
    for (int i = 0; i < TAB_N; i++) {
      const double wt = 2.0 * M_PI * i / TAB_N;
      sine_[i] = (int16_t)lround(32767 * sin(wt));
      // f(t) = 9960 + 480 * sin(wt)  ->  phase = 332 * wt - 16 * cos(wt)
      sub_[i] = (int16_t)lround(32767 * cos(332.0 * wt - 16.0 * cos(wt)));
    }
  }

  // fullScaleV: peak voltage of the output stage at digital full scale.
  static Mix makeMix(const NavSignal &s, float fullScaleV, float gain, float radialTrim) {
    Mix m;
    const float q = 32768.0f * gain / fullScaleV;
    if (s.calTone) {
      m.mode = MODE_LOC;
      m.t90 = lroundf(CAL_TONE_PEAK_V * q);
    } else if (s.mode == MODE_VOR) {
      // The variable phase lags the reference phase by the radial.
      const float r = (s.radial + radialTrim) * KPI / 180.0f;
      const float a = s.toneA ? VOR_TONE_PEAK_V * s.level * q : 0;
      m.mode  = MODE_VOR;
      m.sin30 = lroundf(a * cosf(r));
      m.cos30 = lroundf(-a * sinf(r));
      m.sub   = s.toneB ? lroundf(VOR_TONE_PEAK_V * s.level * q) : 0;
    } else {
      const float ddm = s.dots * LOC_DDM_PER_DOT;
      const float a = LOC_TONE_PEAK_V * s.level * q;
      m.mode = MODE_LOC;
      m.t90  = s.toneA ? lroundf(a * (1.0f + ddm / LOC_SUM_MOD)) : 0;
      m.t150 = s.toneB ? lroundf(a * (1.0f - ddm / LOC_SUM_MOD)) : 0;
    }
    return m;
  }

  // Writes n frames; every sample is repeated on `channels` interleaved channels.
  void render(const Mix &m, int16_t *out, int n, int channels) {
    for (int k = 0; k < n; k++) {
      const int i = pos_;
      int32_t v;
      if (m.mode == MODE_VOR) {
        v = (m.sin30 * sine_[i]) / 32768 +
            (m.cos30 * sine_[wrap(i + TAB_N / 4)]) / 32768 +
            (m.sub * sub_[i]) / 32768;
      } else {
        v = (m.t90 * sine_[(3 * i) % TAB_N]) / 32768 +
            (m.t150 * sine_[(5 * i) % TAB_N]) / 32768;
      }
      if (v > 32767) v = 32767;
      if (v < -32767) v = -32767;
      for (int c = 0; c < channels; c++) *out++ = (int16_t)v;
      pos_ = wrap(i + 1);
    }
  }

 private:
  static int wrap(int i) { return i >= TAB_N ? i - TAB_N : i; }
  int16_t sine_[TAB_N];
  int16_t sub_[TAB_N];
  int pos_ = 0;
};
