#pragma once
/*
 *  Acid Line - synthé basse acid façon "303" pour le drumlogue
 *
 *  Chaîne du signal :
 *    oscillateur (SAW/SQR, anti-aliasé)  <- SLIDE (glissé entre notes liées)
 *      -> filtre 4 pôles résonant         <- enveloppe de filtre (ENV MOD/DECAY)
 *                                         <- ACCENT, LFO
 *      -> drive
 *      -> VCA (enveloppe d'amplitude, boostée par l'accent)
 *      -> reverb stéréo
 *
 *  Accent : une note de vélocité >= 100 est "accentuée" (plus forte, filtre
 *  plus ouvert, decay de filtre raccourci). Des accents rapprochés s'additionnent,
 *  comme sur la machine d'origine.
 *  Slide : une nouvelle note jouée alors que la précédente est encore tenue
 *  glisse vers la nouvelle hauteur sans redéclencher les enveloppes.
 */

#include <cstddef>
#include <cstdint>

#include "unit.h"
#include "dsp.h"

class Synth {
 public:
  enum ParamId {
    kCutoff = 0,
    kReso,
    kEnvMod,
    kDecay,
    kPitch,
    kWave,
    kAccent,
    kDrive,
    kSlide,
    kReverb,
    kLfoRate,
    kLfoDepth,
    kLfoWave,
    kRevSize,
    kVolume,
    kNumParams
  };

  static constexpr int kNumPresets = 12;
  static constexpr uint8_t kAccentVelocity = 100;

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
    amp_env_ = 0.f;
    amp_stage_ = kIdle;
    flt_env_ = 0.f;
    acc_pulse_ = 0.f;
    acc_cap_ = 0.f;
    osc_phase_ = 0.f;
    filter_.reset();
    reverb_.reset();
    cutoff_smooth_ = cutoff_target_;
  }

  /*==========================================================================*/
  /* Rendu audio                                                              */
  /*==========================================================================*/

  inline void Render(float * out, size_t frames) {
    const float attack_inc = 1.f / (0.001f * dsp::kSampleRate);  // attaque 1 ms
    const float cutoff_k = dsp::smooth_coef(0.01f);
    const float acc_cap_k = dsp::smooth_coef(0.03f);              // charge du "condensateur" d'accent
    const float acc_pulse_coef = dsp::decay_coef(0.25f);

    for (size_t n = 0; n < frames; ++n) {
      // --- Slide ---
      cur_note_ += (target_note_ - cur_note_) * slide_coef_;
      const float note = cur_note_ + pitch_offset_ + bend_;
      float dt = 440.f * dsp::exp2((note - 69.f) * (1.f / 12.f)) * dsp::kInvSampleRate;
      dt = dsp::clampf(dt, 0.f, 0.45f);

      // --- Oscillateur ---
      const float t = osc_phase_;
      float osc;
      if (wave_ == 0) {  // SAW
        osc = 2.f * t - 1.f - dsp::poly_blep(t, dt);
      } else {  // SQR
        float t2 = t + 0.5f;
        if (t2 >= 1.f) t2 -= 1.f;
        osc = ((t < 0.5f ? 1.f : -1.f) + dsp::poly_blep(t, dt) - dsp::poly_blep(t2, dt)) * 0.8f;
      }
      osc_phase_ += dt;
      if (osc_phase_ >= 1.f) osc_phase_ -= 1.f;

      // --- Enveloppes de filtre et d'accent ---
      flt_env_ *= flt_env_coef_;
      acc_pulse_ *= acc_pulse_coef;
      acc_cap_ += (acc_pulse_ - acc_cap_) * acc_cap_k;

      // --- Filtre ---
      cutoff_smooth_ += (cutoff_target_ - cutoff_smooth_) * cutoff_k;
      const float lfo = lfo_.process() * lfo_depth_;
      const float cutoff_oct = cutoff_smooth_ + env_mod_ * flt_env_ + accent_ * acc_cap_ * 3.f + lfo;
      const float cutoff_hz = 20.f * dsp::exp2(cutoff_oct);
      float x = filter_.process(osc * 0.7f, cutoff_hz, reso_);

      // --- Drive ---
      x = dsp::soft_clip(x * drive_gain_) * drive_comp_;

      // --- VCA ---
      switch (amp_stage_) {
        case kAttack:
          amp_env_ += attack_inc;
          if (amp_env_ >= 1.f) {
            amp_env_ = 1.f;
            amp_stage_ = kHold;
          }
          break;
        case kHold:
          amp_env_ *= amp_hold_coef_;  // lente décroissance tant que la note est tenue
          break;
        case kRelease:
          amp_env_ *= amp_release_coef_;
          if (amp_env_ < 1e-5f) {
            amp_env_ = 0.f;
            amp_stage_ = kIdle;
          }
          break;
        default:
          break;
      }
      x *= amp_env_ * note_gain_;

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
    int32_t lo = 0, hi = 100;
    if (index == kPitch) {
      lo = -24;
      hi = 24;
    } else if (index == kWave) {
      hi = 1;
    } else if (index == kLfoWave) {
      hi = 3;
    }
    value = value < lo ? lo : (value > hi ? hi : value);
    params_[index] = value;
    const float v = value * 0.01f;

    switch (index) {
      case kCutoff:
        // 20 Hz * 2^(2,5..9,5) -> ~110 Hz .. ~14,5 kHz (stocké en octaves)
        cutoff_target_ = 2.5f + v * 7.f;
        break;
      case kReso:
        reso_ = v * 0.97f;
        break;
      case kEnvMod:
        env_mod_ = v * 6.f;  // jusqu'à +6 octaves au sommet de l'enveloppe
        break;
      case kDecay:
        // 80 ms .. 2,5 s
        flt_decay_time_ = 0.08f * dsp::exp2(v * 4.97f);
        break;
      case kPitch:
        pitch_offset_ = (float)value;
        break;
      case kWave:
        wave_ = (uint8_t)value;
        break;
      case kAccent:
        accent_ = v;
        break;
      case kDrive:
        drive_gain_ = 1.f + 15.f * v * v;
        drive_comp_ = 1.f - 0.45f * v;
        break;
      case kSlide:
        // 0 = slide désactivé, sinon 10 ms .. 300 ms
        slide_time_ = value == 0 ? 0.f : 0.01f + 0.29f * v;
        break;
      case kReverb:
        wet_ = v * 1.4f;
        dry_ = 1.f - 0.5f * v;
        break;
      case kLfoRate:
        lfo_.setRateHz(0.05f * dsp::exp2(value * 0.0864f));  // 0,05 .. 20 Hz
        break;
      case kLfoDepth:
        lfo_depth_ = v * 3.f;  // jusqu'à ±3 octaves sur le filtre
        break;
      case kLfoWave:
        lfo_.shape = (uint8_t)value;
        break;
      case kRevSize:
        reverb_.setSize(v);
        break;
      case kVolume:
        volume_ = v * v * 1.2f;
        break;
      default:
        break;
    }
  }

  inline int32_t getParameterValue(uint8_t index) const {
    return index < kNumParams ? params_[index] : 0;
  }

  static inline const char * getParameterStrValue(uint8_t index, int32_t value) {
    static const char * const kOscNames[2] = {"SAW", "SQR"};
    static const char * const kLfoNames[4] = {"SIN", "TRI", "SQR", "SAW"};
    if (index == kWave && value >= 0 && value < 2) return kOscNames[value];
    if (index == kLfoWave && value >= 0 && value < 4) return kLfoNames[value];
    return nullptr;
  }

  /*==========================================================================*/
  /* Notes                                                                    */
  /*==========================================================================*/

  inline void NoteOn(uint8_t note, uint8_t velocity) {
    // 0xFF = pas du séquenceur interne sans note : on joue C2 (registre basse)
    const float n = (note == 0xFF) ? 36.f : (float)note;
    const bool legato = gate_ && slide_time_ > 0.f;
    target_note_ = n;
    cur_midi_note_ = note;
    gate_ = true;

    if (legato) {
      // Slide : glissé de hauteur, enveloppes non redéclenchées
      slide_coef_ = dsp::smooth_coef(slide_time_ * 0.33f);
      return;
    }

    cur_note_ = n;
    slide_coef_ = 1.f;

    const bool accented = velocity >= kAccentVelocity && accent_ > 0.f;
    if (accented) {
      acc_pulse_ = 1.f;
      note_gain_ = 1.f + 0.8f * accent_;
      // Sur une note accentuée, le decay du filtre est raccourci
      const float t = flt_decay_time_ < 0.2f ? flt_decay_time_ : 0.2f;
      flt_env_coef_ = dsp::exp2(-6.64f / (t * dsp::kSampleRate));
    } else {
      note_gain_ = 1.f;
      flt_env_coef_ = dsp::exp2(-6.64f / (flt_decay_time_ * dsp::kSampleRate));
    }
    flt_env_ = 1.f;
    amp_stage_ = kAttack;
  }

  inline void NoteOff(uint8_t note) {
    if (note != cur_midi_note_ && note != 0xFF) return;
    gate_ = false;
    if (amp_stage_ != kIdle) amp_stage_ = kRelease;
  }

  inline void AllNoteOff() {
    gate_ = false;
    if (amp_stage_ != kIdle) amp_stage_ = kRelease;
  }

  inline void PitchBend(uint16_t bend) {
    bend_ = ((int32_t)bend - 8192) * (2.f / 8192.f);
  }

  /*==========================================================================*/
  /* Presets                                                                  */
  /*==========================================================================*/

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
  enum AmpStage { kIdle = 0, kAttack, kHold, kRelease };

  struct Preset {
    const char * name;
    int32_t values[kNumParams];
  };

  // Ordre des valeurs :
  //   CUTOFF, RESO, ENV MOD, DECAY,  PITCH, WAVE, ACCENT, DRIVE,
  //   SLIDE, REVERB, LFO RATE, LFO DEPTH,  LFO WAVE, REV SIZE, VOLUME
  // WAVE : 0 SAW, 1 SQR  |  LFO WAVE : 0 SIN, 1 TRI, 2 SQR, 3 SAW
  static constexpr Preset kPresets[kNumPresets] = {
      {"INIT", {35, 70, 60, 40, 0, 0, 60, 30, 40, 10, 40, 0, 1, 50, 80}},
      {"CLASSIC", {30, 75, 65, 35, 0, 0, 70, 20, 40, 8, 40, 0, 1, 50, 80}},
      {"SQUELCH", {20, 90, 85, 30, 0, 0, 80, 40, 45, 10, 40, 0, 1, 50, 75}},
      {"DEEP ACID", {15, 60, 40, 60, 0, 1, 50, 25, 50, 15, 30, 0, 0, 60, 85}},
      {"RUBBER BASS", {25, 50, 50, 20, 0, 1, 40, 15, 30, 0, 40, 0, 1, 50, 85}},
      {"SCREAM", {45, 95, 80, 50, 12, 0, 90, 85, 35, 20, 40, 0, 1, 55, 65}},
      {"DUB ACID", {30, 75, 60, 55, 0, 0, 60, 25, 40, 55, 30, 0, 0, 85, 65}},
      {"WOBBLE ACID", {25, 80, 30, 45, 0, 0, 50, 35, 40, 12, 68, 60, 0, 50, 80}},
      // Classiques de la MAO
      {"ACID TECHNO", {25, 85, 70, 25, 0, 0, 85, 70, 30, 10, 40, 0, 1, 45, 75}},
      {"MINIMAL BLIP", {40, 40, 50, 8, 12, 1, 40, 10, 0, 25, 40, 0, 1, 60, 85}},
      {"GOA SQUELCH", {20, 88, 90, 45, 12, 0, 70, 50, 50, 20, 55, 25, 0, 60, 75}},
      {"LO-FI BASS", {18, 30, 35, 30, 0, 1, 30, 60, 20, 0, 40, 0, 1, 50, 70}},
  };

  int32_t params_[kNumParams] = {};
  uint8_t preset_idx_ = 0;

  // Voix
  float osc_phase_ = 0.f;
  float cur_note_ = 36.f;
  float target_note_ = 36.f;
  uint8_t cur_midi_note_ = 0xFF;
  float bend_ = 0.f;
  bool gate_ = false;
  float slide_coef_ = 1.f;
  float note_gain_ = 1.f;

  // Enveloppes
  AmpStage amp_stage_ = kIdle;
  float amp_env_ = 0.f;
  const float amp_hold_coef_ = dsp::decay_coef(4.f);
  const float amp_release_coef_ = dsp::decay_coef(0.02f);
  float flt_env_ = 0.f;
  float flt_env_coef_ = 0.f;
  float acc_pulse_ = 0.f;
  float acc_cap_ = 0.f;

  // Valeurs dérivées des paramètres
  float cutoff_target_ = 5.f;
  float cutoff_smooth_ = 5.f;
  float reso_ = 0.7f;
  float env_mod_ = 3.f;
  float flt_decay_time_ = 0.3f;
  float pitch_offset_ = 0.f;
  uint8_t wave_ = 0;
  float accent_ = 0.6f;
  float drive_gain_ = 1.f;
  float drive_comp_ = 1.f;
  float slide_time_ = 0.f;
  float wet_ = 0.f;
  float dry_ = 1.f;
  float lfo_depth_ = 0.f;
  float volume_ = 0.8f;

  dsp::Lfo lfo_;
  dsp::Ladder filter_;
  dsp::Reverb reverb_;
};

// Définition requise en C++14 pour le tableau constexpr
constexpr Synth::Preset Synth::kPresets[Synth::kNumPresets];
