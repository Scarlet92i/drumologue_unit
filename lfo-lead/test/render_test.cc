// Test hors drumlogue : joue une petite mélodie et écrit test/demo.wav
#include <cstdio>
#include <cmath>
#include <vector>
#include "../synth.h"

static Synth synth;

int main() {
  unit_runtime_desc_t desc{};
  desc.samplerate = 48000;
  desc.output_channels = 2;
  if (synth.Init(&desc) != k_unit_err_none) { printf("init fail\n"); return 1; }
  synth.setParameter(Synth::kVibDepth, 30);
  synth.setParameter(Synth::kFltDepth, 30);
  synth.setParameter(Synth::kDrive, 50);
  synth.setParameter(Synth::kReso, 50);
  synth.setParameter(Synth::kGlide, 30);

  const int notes[] = {60, 63, 67, 70, 72, 70, 67, 63};
  std::vector<float> buf;
  float block[64 * 2];
  float peak = 0; bool bad = false;
  for (int w = 0; w < 4; ++w) {
    synth.setParameter(Synth::kWave, w);
    for (int i = 0; i < 8; ++i) {
      synth.NoteOn(notes[i], 100);
      for (int b = 0; b < 300; ++b) {  // 0,4 s par note
        if (b == 220) synth.NoteOff(notes[i]);
        synth.Render(block, 64);
        for (float s : block) { if (!std::isfinite(s)) bad = true; peak = std::fmax(peak, std::fabs(s)); buf.push_back(s); }
      }
    }
  }
  for (int b = 0; b < 1500; ++b) { synth.Render(block, 64); for (float s : block) buf.push_back(s); }  // queue de reverb
  printf("peak=%.3f nan=%d seconds=%.1f\n", peak, bad, buf.size() / 2 / 48000.0);

  FILE* f = fopen("demo.wav", "wb");
  uint32_t n = buf.size(), datasz = n * 2, riff = 36 + datasz, sr = 48000, br = sr * 4, fmtsz = 16;
  uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
  fwrite(&fmtsz, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
  fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&datasz, 4, 1, f);
  for (float s : buf) { int16_t v = (int16_t)(s * 32767); fwrite(&v, 2, 1, f); }
  fclose(f);
  return bad;
}
