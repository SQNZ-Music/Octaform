#pragma once
#include "Mods.h"
#include <vector>
namespace okta {
struct OnePole { float z = 0; inline float lp(float x, float a) { z += a * (x - z); return z; } };
struct Line { std::vector<float> b; int w = 0, m = 0; void alloc(int n) { int s = 1; while (s < n + 4) s <<= 1; b.assign((size_t)s, 0.f); m = s - 1; w = 0; } void clear() { std::fill(b.begin(), b.end(), 0.f); }
  inline void put(float x) { w = (w + 1) & m; b[(size_t)w] = x; } inline float at(int d) const { return b[(size_t)((w - d) & m)]; }
  inline float get(float d) const { int i = int(d); float f = d - float(i); return at(i) + (at(i + 1) - at(i)) * f; } };
class MultiFx { public: void prepare(double sr); void reset(); void process(float* l, float* r, int n, int type, const float* p128, float wet, bool sidechain, double beatPos, double beatInc);
private: float sr = 48000; Line d[2]; double ph = 0, ph2 = 0; float ap[2][6] = {}, fb[2] = {}, hold[2] = {}, cnt = 0, env = 0; OnePole a[2], b[2], c[2], e[2]; float bq[2][2] = {}; int lastType = -1; };
class Delay { public: void prepare(double sr); void reset(); void process(float* l, float* r, int n, int type, float timeMs, float fb, float wetTone, float fbTone, float wet);
private: float sr = 48000, t = 0; Line d[2]; OnePole lp[2], tl[2], th[2]; int rev = 0; };
class Reverb { public: void prepare(double sr); void reset(); void process(float* l, float* r, int n, int type, float time, float preMs, float tone, float hi, float lo, float wet);
private: float sr = 48000; Line pre, ap[4], ln[8]; OnePole hd[8], ld[8], tn[2]; double ph = 0; float lens[8] = {}; };
}
