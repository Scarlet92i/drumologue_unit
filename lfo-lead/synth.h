#pragma once
/*
 *  LFO Lead - synthé lead monophonique pour le drumlogue
 *
 *  Chaîne du signal :
 *    oscillateur (SAW/SQR/TRI/SIN, anti-aliasé)  <- LFO 1 (vibrato)
 *      -> filtre passe-bas résonant              <- LFO 2
 *      -> drive (saturation douce)
 *      -> enveloppe d'amplitude (DECAY)
 *      -> reverb stéréo intégrée
 *
 *  Toutes les fonctions mathématiques sont codées ici (pas de libm), pour que
 *  l'unité ne dépende d'aucune version particulière de la bibliothèque C du
 *  drumlogue.
 */

#include <cstddef>
#include <cstdint>

#include "unit.h"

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

// Filtre d'état (SVF) topologie TPT, sortie passe-bas
struct Svf {
  float ic1 = 0.f, ic2 = 0.f;

  inline void reset() { ic1 = ic2 = 0.f; }

  inline float process(float x, float cutoff_hz, float res) {
    cutoff_hz = clampf(cutoff_hz, 20.f, 18000.f);
    const float g = tan_pade(kPi * cutoff_hz * kInvSampleRate);
    const float k = 2.f - 1.95f * res;  // res 0..1 -> amortissement 2..0.05
    const float a1 = 1.f / (1.f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;
    const float v3 = x - ic2;
    const float v1 = a1 * ic1 + a2 * v3;
    const float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.f * v1 - ic1 + 1e-20f;
    ic2 = 2.f * v2 - ic2 + 1e-20f;
    return v2;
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

class Synth {
 public:
  enum ParamId {
    kPitch = 0,
    kDecay,
    kDrive,
    kReverb,
    kWave,
    kCutoff,
    kReso,
    kGlide,
    kVibRate,
    kVibDepth,
    kFltRate,
    kFltDepth,
    kVibWave,
    kFltWave,
    kRevSize,
    kVolume,
    kNumParams
  };

  Synth() {}

  inline int8_t Init(const unit_runtime_desc_t * desc) {
    if (desc->samplerate != 48000)
      return k_unit_err_samplerate;
    if (desc->output_channels != 2)
      return k_unit_err_geometry;

    LoadPreset(0);
    Reset();
    return k_unit_err_none;
  }

  inline void Reset() {
    gate_ = false;
    env_ = 0.f;
    env_stage_ = kIdle;
    osc_phase_ = 0.f;
    filter_.reset();
    reverb_.reset();
    cutoff_smooth_ = cutoff_target_;
  }

  /*==========================================================================*/
  /* Rendu audio                                                              */
  /*==========================================================================*/

  inline void Render(float * out, size_t frames) {
    const float attack_inc = 1.f / (0.003f * dsp::kSampleRate);  // attaque 3 ms
    const float cutoff_k = dsp::smooth_coef(0.01f);

    for (size_t n = 0; n < frames; ++n) {
      // --- Glide (portamento) ---
      cur_note_ += (target_note_ - cur_note_) * glide_coef_;

      // --- LFO 1 : vibrato (jusqu'à ±1 octave) ---
      const float vib = vib_lfo_.process() * vib_depth_;  // LFO 1 : vibrato
      const float note = cur_note_ + pitch_offset_ + bend_ + vib;
      float dt = 440.f * dsp::exp2((note - 69.f) * (1.f / 12.f)) * dsp::kInvSampleRate;
      dt = dsp::clampf(dt, 0.f, 0.45f);

      // --- Oscillateur ---
      float t = osc_phase_;
      float osc;
      switch (wave_) {
        case 0:  // SAW
          osc = 2.f * t - 1.f - dsp::poly_blep(t, dt);
          break;
        case 1: {  // SQR
          float t2 = t + 0.5f;
          if (t2 >= 1.f) t2 -= 1.f;
          osc = (t < 0.5f ? 1.f : -1.f) + dsp::poly_blep(t, dt) - dsp::poly_blep(t2, dt);
          osc *= 0.8f;
        } break;
        case 2:  // TRI
          osc = t < 0.5f ? 4.f * t - 1.f : 3.f - 4.f * t;
          break;
        default:  // SIN
          osc = dsp::sin_phase(t);
          break;
      }
      osc_phase_ += dt;
      if (osc_phase_ >= 1.f) osc_phase_ -= 1.f;

      // --- LFO 2 : modulation du filtre (jusqu'à ±4 octaves) ---
      cutoff_smooth_ += (cutoff_target_ - cutoff_smooth_) * cutoff_k;
      const float flt_mod = flt_lfo_.process() * flt_depth_;
      const float cutoff_hz = 20.f * dsp::exp2(cutoff_smooth_ + flt_mod);
      float x = filter_.process(osc, cutoff_hz, reso_);

      // --- Drive ---
      x = dsp::soft_clip(x * drive_gain_) * drive_comp_;

      // --- Enveloppe d'amplitude ---
      switch (env_stage_) {
        case kAttack:
          env_ += attack_inc;
          if (env_ >= 1.f) {
            env_ = 1.f;
            env_stage_ = kDecayStage;
          }
          break;
        case kDecayStage:
          env_ *= decay_coef_;  // decay_coef_ == 1 => tenue infinie
          break;
        case kRelease:
          env_ *= release_coef_;
          if (env_ < 1e-5f) {
            env_ = 0.f;
            env_stage_ = kIdle;
          }
          break;
        default:
          break;
      }
      x *= env_ * velocity_;

      // --- Reverb ---
      float rl, rr;
      reverb_.process(x, rl, rr);
      const float l = x * dry_ + rl * wet_;
      const float r = x * dry_ + rr * wet_;

      out[2 * n] = dsp::clampf(l * volume_, -1.f, 1.f);
      out[2 * n + 1] = dsp::clampf(r * volume_, -1.f, 1.f);
    }
  }

  /*==========================================================================*/
  /* Paramètres                                                               */
  /*==========================================================================*/

  inline void setParameter(uint8_t index, int32_t value) {
    if (index >= kNumParams) return;
    if (index == kPitch) {
      value = value < -24 ? -24 : (value > 24 ? 24 : value);
    } else if (index == kWave || index == kVibWave || index == kFltWave) {
      value = value < 0 ? 0 : (value > 3 ? 3 : value);
    } else {
      value = value < 0 ? 0 : (value > 100 ? 100 : value);
    }
    params_[index] = value;
    const float v = value * 0.01f;  // 0..1 pour les pourcentages

    switch (index) {
      case kPitch:
        pitch_offset_ = (float)value;
        break;
      case kDecay:
        // 0..99 : 10 ms -> ~4,5 s ; 100 : son tenu tant que la note est maintenue
        decay_coef_ = value >= 100 ? 1.f : dsp::decay_coef(0.01f * dsp::exp2(value * 0.0887f));
        break;
      case kDrive:
        drive_gain_ = 1.f + 15.f * v * v;
        drive_comp_ = 1.f - 0.45f * v;
        break;
      case kReverb:
        wet_ = v * 1.4f;
        dry_ = 1.f - 0.5f * v;
        break;
      case kWave:
        wave_ = (uint8_t)value;
        break;
      case kCutoff:
        // 20 Hz * 2^(0..~9,8) -> 20 Hz .. ~18 kHz (valeur stockée en octaves)
        cutoff_target_ = v * 9.8f;
        break;
      case kReso:
        reso_ = v * 0.98f;
        break;
      case kGlide:
        glide_coef_ = value == 0 ? 1.f : dsp::smooth_coef(0.5f * v * v + 0.001f);
        break;
      case kVibRate:
        vib_lfo_.setRateHz(lfo_rate_hz(value));
        break;
      case kVibDepth:
        vib_depth_ = v * v;
        vib_depth_ *= v * 12.f;  // v³ * 12 : courbe douce : 30 % ~ ±0,3 demi-ton, 100 % = ±1 octave
        break;
      case kFltRate:
        flt_lfo_.setRateHz(lfo_rate_hz(value));
        break;
      case kFltDepth:
        flt_depth_ = v * 4.f;  // jusqu'à ±4 octaves
        break;
      case kVibWave:
        vib_lfo_.shape = (uint8_t)value;
        break;
      case kFltWave:
        flt_lfo_.shape = (uint8_t)value;
        break;
      case kRevSize:
        reverb_.setSize(v);
        break;
      case kVolume:
        volume_ = v * v * 1.6f;
        break;
      default:
        break;
    }
  }

  inline int32_t getParameterValue(uint8_t index) const {
    return index < kNumParams ? params_[index] : 0;
  }

  static inline const char * getParameterStrValue(uint8_t index, int32_t value) {
    static const char * const kOscNames[4] = {"SAW", "SQR", "TRI", "SIN"};
    static const char * const kLfoNames[4] = {"SIN", "TRI", "SQR", "SAW"};
    if (value < 0 || value > 3) return nullptr;
    switch (index) {
      case kWave: return kOscNames[value];
      case kVibWave:
      case kFltWave: return kLfoNames[value];
      default: return nullptr;
    }
  }

  /*==========================================================================*/
  /* Notes                                                                    */
  /*==========================================================================*/

  inline void NoteOn(uint8_t note, uint8_t velocity) {
    // 0xFF = pas du séquenceur interne sans note : on joue C4
    const float n = (note == 0xFF) ? 60.f : (float)note;
    if (!gate_ && env_stage_ == kIdle) cur_note_ = n;  // pas de glide depuis le silence
    if (glide_coef_ >= 1.f) cur_note_ = n;
    target_note_ = n;
    cur_midi_note_ = note;
    velocity_ = 0.25f + 0.75f * (velocity & 0x7F) * (1.f / 127.f);
    gate_ = true;
    env_stage_ = kAttack;
  }

  inline void NoteOff(uint8_t note) {
    if (note != cur_midi_note_ && note != 0xFF) return;  // une autre note a pris la main
    gate_ = false;
    if (env_stage_ != kIdle) env_stage_ = kRelease;
  }

  inline void AllNoteOff() {
    gate_ = false;
    if (env_stage_ != kIdle) env_stage_ = kRelease;
  }

  inline void PitchBend(uint16_t bend) {
    // 0..16383, centre 8192 -> ±2 demi-tons
    bend_ = ((int32_t)bend - 8192) * (2.f / 8192.f);
  }

  /*==========================================================================*/
  /* Presets                                                                  */
  /*==========================================================================*/

  static constexpr int kNumPresets = 13;

  inline void LoadPreset(uint8_t idx) {
    if (idx >= kNumPresets) return;
    for (int i = 0; i < kNumParams; ++i) setParameter(i, kPresets[idx].values[i]);
    preset_idx_ = idx;
  }

  inline uint8_t getPresetIndex() const { return preset_idx_; }

  static inline const char * getPresetName(uint8_t idx) {
    return idx < kNumPresets ? kPresets[idx].name : nullptr;
  }

 private:
  struct Preset {
    const char * name;
    int32_t values[kNumParams];
  };

  // Ordre des valeurs :
  //   PITCH, DECAY, DRIVE, REVERB,  WAVE, CUTOFF, RESO, GLIDE,
  //   VIB RATE, VIB DEPTH, FLT RATE, FLT DEPTH,  VIB WAVE, FLT WAVE, REV SIZE, VOLUME
  // WAVE : 0 SAW, 1 SQR, 2 TRI, 3 SIN  |  formes LFO : 0 SIN, 1 TRI, 2 SQR, 3 SAW
  static constexpr Preset kPresets[kNumPresets] = {
      {"INIT", {0, 40, 20, 25, 0, 70, 20, 0, 55, 30, 30, 0, 0, 1, 60, 85}},
      {"CLEAN LEAD", {0, 100, 10, 20, 0, 75, 15, 5, 60, 30, 30, 0, 0, 1, 55, 70}},
      {"ACID", {0, 25, 50, 15, 0, 35, 85, 15, 50, 0, 40, 0, 0, 1, 50, 88}},
      {"WOBBLE", {-12, 100, 40, 15, 0, 40, 70, 0, 50, 0, 70, 80, 0, 0, 50, 72}},
      {"SOFT FLUTE", {12, 100, 0, 45, 3, 80, 0, 10, 58, 35, 30, 0, 0, 1, 70, 60}},
      {"DIRTY SQR", {0, 60, 100, 10, 1, 65, 30, 0, 55, 25, 30, 0, 0, 1, 50, 99}},
      {"SPACE", {0, 100, 15, 80, 0, 55, 40, 20, 30, 30, 15, 40, 0, 0, 95, 45}},
      {"BLIP", {24, 10, 10, 30, 3, 100, 0, 0, 50, 0, 30, 0, 0, 1, 60, 89}},
      {"SIREN", {12, 100, 30, 30, 1, 70, 20, 0, 25, 100, 30, 0, 0, 1, 60, 55}},
      // Classiques de la MAO
      {"PLUCK", {0, 20, 15, 35, 0, 60, 35, 0, 55, 0, 30, 0, 0, 1, 65, 94}},
      {"G-FUNK", {12, 100, 10, 25, 3, 80, 0, 45, 62, 35, 30, 0, 0, 1, 55, 64}},
      {"CHIPTUNE", {12, 100, 0, 10, 1, 100, 0, 0, 75, 44, 30, 0, 2, 1, 40, 65}},
      {"DUB SIREN", {0, 100, 40, 70, 1, 70, 40, 0, 45, 90, 30, 0, 3, 1, 85, 40}},
  };

  uint8_t preset_idx_ = 0;

  enum EnvStage { kIdle = 0, kAttack, kDecayStage, kRelease };

  static inline float lfo_rate_hz(int32_t value) {
    // 0..100 -> 0,05 Hz .. 20 Hz (courbe exponentielle)
    return 0.05f * dsp::exp2(value * 0.0864f);
  }

  int32_t params_[kNumParams] = {};

  // Voix
  float osc_phase_ = 0.f;
  float cur_note_ = 60.f;
  float target_note_ = 60.f;
  uint8_t cur_midi_note_ = 0xFF;
  float velocity_ = 1.f;
  float bend_ = 0.f;
  bool gate_ = false;

  // Enveloppe
  EnvStage env_stage_ = kIdle;
  float env_ = 0.f;
  float decay_coef_ = 1.f;
  const float release_coef_ = dsp::decay_coef(0.15f);

  // Valeurs dérivées des paramètres
  float pitch_offset_ = 0.f;
  uint8_t wave_ = 0;
  float cutoff_target_ = 7.f;
  float cutoff_smooth_ = 7.f;
  float reso_ = 0.2f;
  float glide_coef_ = 1.f;
  float vib_depth_ = 0.f;
  float flt_depth_ = 0.f;
  float drive_gain_ = 1.f;
  float drive_comp_ = 1.f;
  float wet_ = 0.f;
  float dry_ = 1.f;
  float volume_ = 0.8f;

  dsp::Lfo vib_lfo_;
  dsp::Lfo flt_lfo_;
  dsp::Svf filter_;
  dsp::Reverb reverb_;
};

// Définition requise en C++14 pour le tableau constexpr
constexpr Synth::Preset Synth::kPresets[Synth::kNumPresets];
