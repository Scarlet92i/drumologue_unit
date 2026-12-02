// Test hors drumlogue : joue une mélodie sur chaque preset et écrit demo.wav
//   g++ -O2 -std=gnu++14 -I.. -I<logue-sdk>/platform/drumlogue/common render_test.cc -o render_test
#include <cmath>
#include <cstdio>
#include <vector>
#include "../synth.h"

static Synth synth;
static std::vector<float> wav;
static float peak = 0.f;
static bool bad = false;
static double sumsq = 0.0;
static long count = 0;

static void render(int frames) {
  float block[64 * 2];
  while (frames > 0) {
    const int n = frames > 64 ? 64 : frames;
    synth.Render(block, n);
    for (int i = 0; i < n * 2; ++i) {
      if (!std::isfinite(block[i])) bad = true;
      peak = std::fmax(peak, std::fabs(block[i]));
      sumsq += block[i] * block[i];
      ++count;
      wav.push_back(block[i]);
    }
    frames -= n;
  }
}

static void write_wav(const char * path) {
  FILE * f = fopen(path, "wb");
  uint32_t datasz = wav.size() * 2, riff = 36 + datasz, sr = 48000, br = sr * 4, fmtsz = 16;
  uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
  fwrite(&fmtsz, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
  fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
  fwrite("data", 1, 4, f); fwrite(&datasz, 4, 1, f);
  for (float s : wav) { int16_t v = (int16_t)(s * 32767.f); fwrite(&v, 2, 1, f); }
  fclose(f);
}

int main() {
  unit_runtime_desc_t desc{};
  desc.samplerate = 48000;
  desc.output_channels = 2;
  if (synth.Init(&desc) != k_unit_err_none) return 1;

  const int notes[8] = {60, 63, 67, 70, 72, 70, 67, 63};
  const int note_len = (int)(48000 * 60.0 / 120.0 / 2.0);  // croche à 120 BPM

  for (int p = 0; p < Synth::kNumPresets; ++p) {
    synth.LoadPreset(p);
    const float before = peak; peak = 0.f; sumsq = 0.0; count = 0;
    for (int i = 0; i < 8; ++i) {
      synth.NoteOn(notes[i], 100);
      render(note_len * 3 / 4);
      synth.NoteOff(notes[i]);
      render(note_len / 4);
    }
    render(note_len * 2);
    printf("%-13s crête=%.2f  RMS=%.3f\n", Synth::getPresetName(p), peak, std::sqrt(sumsq / count));
    peak = std::fmax(before, peak);
  }
  render(48000);  // queue de reverb
  write_wav("demo.wav");
  printf("NaN : %s | durée : %.1f s\n", bad ? "OUI" : "non", wav.size() / 2 / 48000.0);
  return bad ? 1 : 0;
}
