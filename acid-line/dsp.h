#pragma once
/*
 *  Briques DSP pour Acid Line (sans libm : toutes les maths sont codées ici).
 */

#include <cstdint>

namespace dsp {

constexpr float kSampleRate = 48000.f;
constexpr float kInvSampleRate = 1.f / 48000.f;
constexpr float kPi = 3.14159265358979f;

// Partie entière inférieure (remplace floorf)
static inline int32_t floor_i(float x) {
  int32_t i = (int32_t)x;
  return (x < (float)i) ? i - 1 : i;
}

// 2^x (précision ~1e-7 relative), remplace exp2f / powf
static inline float exp2(float x) {
  if (x < -126.f) return 0.f;
  if (x > 126.f) x = 126.f;
  const int32_t i = floor_i(x);
  const float f = x - (float)i;
  const float p =
      1.f + f * (0.69315308f + f * (0.24015361f + f * (0.05582631f + f * (0.00898934f + f * 0.00187757f))));
  union {
    float f;
    uint32_t u;
  } v;
  v.u = (uint32_t)(i + 127) << 23;
  return p * v.f;
}

// Sinus sur une phase normalisée [0, 1) (approximation parabolique affinée)
static inline float sin_phase(float phase) {
  float x = phase * 2.f - 1.f;  // [-1, 1)
  float y = 4.f * x * (1.f - (x < 0.f ? -x : x));
  y = 0.225f * (y * (y < 0.f ? -y : y) - y) + y;
  return -y;
}

// Saturation douce type tanh
static inline float soft_clip(float x) {
  if (x > 3.f) return 1.f;
  if (x < -3.f) return -1.f;
  const float x2 = x * x;
  return x * (27.f + x2) / (27.f + 9.f * x2);
}

// tan(x) pour 0 <= x < ~1.3 (approximant de Padé)
static inline float tan_pade(float x) {
  const float x2 = x * x;
  return x * (15.f - x2) / (15.f - 6.f * x2);
}

static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

// Correction PolyBLEP pour les discontinuités de l'oscillateur
static inline float poly_blep(float t, float dt) {
  if (t < dt) {
    t /= dt;
    return t + t - t * t - 1.f;
  }
  if (t > 1.f - dt) {
    t = (t - 1.f) / dt;
    return t * t + t + t + 1.f;
  }
  return 0.f;
}

// Coefficient d'une décroissance exponentielle atteignant -60 dB en `seconds`
static inline float decay_coef(float seconds) {
  return exp2(-9.96578f / (seconds * kSampleRate));
}

// Coefficient de lissage one-pole avec constante de temps `seconds`
static inline float smooth_coef(float seconds) {
  return 1.f - exp2(-1.442695f / (seconds * kSampleRate));
}

// LFO à phase libre, 4 formes
struct Lfo {
  float phase = 0.f;
  float inc = 0.f;
  uint8_t shape = 0;

  inline void setRateHz(float hz) { inc = hz * kInvSampleRate; }

  inline float process() {
    float out;
    switch (shape) {
      case 0: out = sin_phase(phase); break;                                     // SIN
      case 1: out = phase < 0.5f ? 4.f * phase - 1.f : 3.f - 4.f * phase; break;  // TRI
      case 2: out = phase < 0.5f ? 1.f : -1.f; break;                            // SQR
      default: out = 1.f - 2.f * phase; break;                                   // SAW (descendante)
    }
    phase += inc;
    if (phase >= 1.f) phase -= 1.f;
    return out;
  }
};

// Filtre passe-bas 4 pôles type "ladder" (24 dB/oct), résolu sans délai (ZDF),
// avec une saturation dans la boucle de résonance : le son rond et criard de l'acid.
struct Ladder {
  float s[4] = {0.f, 0.f, 0.f, 0.f};

  inline void reset() { s[0] = s[1] = s[2] = s[3] = 0.f; }

  // res : 0..1 (proche de 1 = presque auto-oscillation)
  inline float process(float x, float cutoff_hz, float res) {
    cutoff_hz = clampf(cutoff_hz, 20.f, 18000.f);
    const float g = tan_pade(kPi * cutoff_hz * kInvSampleRate);
    const float G = g / (1.f + g);
    const float inv = 1.f / (1.f + g);
    const float k = res * 3.9f;

    // Prédiction de la sortie (contribution des états), puis bouclage de la résonance
    const float G2 = G * G;
    const float S = G2 * G * s[0] * inv + G2 * s[1] * inv + G * s[2] * inv + s[3] * inv;
    const float y4_est = (G2 * G2 * x + S) / (1.f + k * G2 * G2);
    float u = soft_clip(x - k * y4_est);

    // 4 étages passe-bas 1 pôle (TPT)
    for (int i = 0; i < 4; ++i) {
      const float v = (u - s[i]) * G;
      const float y = v + s[i];
      s[i] = y + v + 1e-20f;
      u = y;
    }
    // Compense la perte de basses quand la résonance monte
    return u * (1.f + 0.3f * k);
  }
};

// Reverb stéréo légère inspirée de Freeverb (4 combs + 2 allpass par canal)
class Reverb {
 public:
  static constexpr int kNumCombs = 4;
  static constexpr int kNumAllpass = 2;

  void reset() {
    for (int c = 0; c < 2; ++c) {
      for (int i = 0; i < kNumCombs; ++i) {
        for (int j = 0; j < kCombLen[c][i]; ++j) comb_buf_[c][i][j] = 0.f;
        comb_idx_[c][i] = 0;
        comb_lp_[c][i] = 0.f;
      }
      for (int i = 0; i < kNumAllpass; ++i) {
        for (int j = 0; j < kApLen[c][i]; ++j) ap_buf_[c][i][j] = 0.f;
        ap_idx_[c][i] = 0;
      }
    }
  }

  void setSize(float size01) { feedback_ = 0.70f + 0.27f * size01; }

  inline void process(float in, float & out_l, float & out_r) {
    const float input = in * 0.12f + 1e-18f;
    float outs[2];
    for (int c = 0; c < 2; ++c) {
      float acc = 0.f;
      for (int i = 0; i < kNumCombs; ++i) {
        float * buf = comb_buf_[c][i];
        int & idx = comb_idx_[c][i];
        const float y = buf[idx];
        comb_lp_[c][i] = y * (1.f - kDamp) + comb_lp_[c][i] * kDamp;
        buf[idx] = input + comb_lp_[c][i] * feedback_;
        if (++idx >= kCombLen[c][i]) idx = 0;
        acc += y;
      }
      for (int i = 0; i < kNumAllpass; ++i) {
        float * buf = ap_buf_[c][i];
        int & idx = ap_idx_[c][i];
        const float b = buf[idx];
        buf[idx] = acc + b * 0.5f;
        acc = b - acc;
        if (++idx >= kApLen[c][i]) idx = 0;
      }
      outs[c] = acc;
    }
    out_l = outs[0];
    out_r = outs[1];
  }

 private:
  static constexpr int kMaxComb = 1720;
  static constexpr int kMaxAp = 630;
  static constexpr float kDamp = 0.3f;
  static constexpr int kCombLen[2][kNumCombs] = {{1215, 1390, 1548, 1695}, {1240, 1415, 1573, 1720}};
  static constexpr int kApLen[2][kNumAllpass] = {{605, 480}, {630, 505}};

  float comb_buf_[2][kNumCombs][kMaxComb];
  float ap_buf_[2][kNumAllpass][kMaxAp];
  int comb_idx_[2][kNumCombs];
  int ap_idx_[2][kNumAllpass];
  float comb_lp_[2][kNumCombs];
  float feedback_ = 0.86f;
};

constexpr int Reverb::kCombLen[2][Reverb::kNumCombs];
constexpr int Reverb::kApLen[2][Reverb::kNumAllpass];

}  // namespace dsp
