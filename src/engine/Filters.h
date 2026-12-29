#pragma once
#include <algorithm>
#include <cmath>
namespace okta {
inline float sat(float x) { x = std::clamp(x, -3.f, 3.f); return x * (27 + x * x) / (27 + 9 * x * x); } // tanh approximation
struct Svf { float a = 0, b = 0; void reset() { a = b = 0; }
  inline void run(float x, float g, float k, float& lp, float& bp, float& hp) { hp = (x - (k + g) * a - b) / (1 + g * (g + k)); float v = g * hp; bp = v + a; a = bp + v; v = g * bp; lp = v + b; b = lp + v; }
  template <class N> inline void runN(float x, float g, float k, N nl, float& lp, float& bp, float& hp) { float fb = nl(a) * (k + g); hp = (x - fb - b) / (1 + g * (g + k)); float v = g * hp; bp = v + a; a = bp + v; a = std::clamp(a, -8.f, 8.f); v = g * bp; lp = v + b; b = std::clamp(lp + v, -8.f, 8.f); } };
struct Ladder { float s[4] = {}; float o[4] = {};
  void reset() { for (auto& x : s) x = 0; }
  // k: feedback (4 = self oscillation), comp: 0..1 bass compensation
  inline float run(float x, float g, float k, float comp, int poles) {
    float G = g / (1 + g), h = 1 / (1 + g); float S = h * (G * G * G * s[0] + G * G * s[1] + G * s[2] + s[3]); float G4 = G * G * G * G;
    float in = x * (1 + comp * k); float y4 = (G4 * in + S) / (1 + k * G4); float u = sat(in - k * y4);
    for (int i = 0; i < 4; ++i) { float v = (u - s[i]) * G; float y = v + s[i]; s[i] = y + v; o[i] = y; u = y; }
    return poles == 2 ? o[1] : o[3]; } };
struct DigitalFilter {
  Svf v[4]; Ladder l; float one = 0; void reset() { for (auto& x : v) x.reset(); l.reset(); one = 0; }
  struct Coef { int type; float g, k, morph, drive, lad, amp; bool post; float fg[3], fa[3], fk; } ;
  static Coef make(int type, float cut, float res, float morph, float drive, bool post, int order, float sr) {
    Coef c{}; c.type = type; float hz = 20.f * std::pow(2.f, std::clamp(cut, 0.f, 140.f) / 12.8f); hz = std::min(hz, sr * .45f); c.g = std::tan(3.14159265f * hz / sr); float r = std::clamp(res / 128.f, 0.f, 1.f);
    bool selfOsc = !(type == 1 || type == 6 || type == 11 || type == 15 || type == 16 || type == 17);
    c.k = selfOsc ? 2 * (1 - r) * (1 - r * .15f) - (r > .92f ? (r - .92f) * .6f : 0) : 2 - 1.9f * r; c.lad = 4.4f * r; c.morph = morph / 128.f; c.drive = 1 + 9 * (drive / 128.f) * (drive / 128.f); c.post = post; c.amp = std::clamp(cut / 100.f, 0.f, 1.f); c.amp *= c.amp;
    if (type == 17) { static const float F[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}}; static const char* O[8] = {"AEIOU", "AIUEO", "AUIOE", "AOUIE", "IOUAE", "UEOAI", "IOEAU", "UIEAO"}; static const char* V = "AEIOU";
      float x = std::clamp(cut / 128.f, 0.f, 1.f) * 3.999f; int i = int(x); float t = x - float(i); auto id = [&](int n) { char ch = O[order & 7][n]; for (int q = 0; q < 5; ++q) if (V[q] == ch) return q; return 0; }; int a = id(i), b = id(i + 1); float sh = std::pow(2.f, (c.morph - .5f) * 1.5f);
      for (int f = 0; f < 3; ++f) { float h = std::min(F[a][f] * std::pow(F[b][f] / F[a][f], t) * sh, sr * .45f); c.fg[f] = std::tan(3.14159265f * h / sr); c.fa[f] = f == 0 ? 1.f : f == 1 ? .7f : .4f; } c.fk = .35f - .28f * r; }
    return c; }
  inline float run(float x, const Coef& c) {
    bool dr = c.type > 1 && c.type != 17 && c.drive > 1.0001f; if (dr && !c.post) x = sat(x * c.drive) / std::sqrt(c.drive);
    float lp, bp, hp, y = 0; auto id = [](float z) { return z; }; auto soft = [](float z) { return sat(z); };
    switch (c.type) {
      case 0: v[0].runN(x, c.g, c.k, soft, lp, bp, hp); y = c.morph < .5f ? lp + (bp * 1.4f - lp) * c.morph * 2 : bp * 1.4f + (hp - bp * 1.4f) * (c.morph * 2 - 1); break;
      case 1: v[0].runN(x, c.g, c.k, id, lp, bp, hp); y = lp * std::min(1.f, 2 - 2 * c.morph) + hp * std::min(1.f, 2 * c.morph); break;
      case 2: v[0].runN(x, c.g, c.k, [](float z) { return sat(z * 1.8f) * .56f; }, lp, bp, hp); y = sat(hp * 1.2f); break;
      case 3: v[0].runN(x, c.g, c.k * .8f, [](float z) { return z + .2f * z * std::abs(z); }, lp, bp, hp); y = hp; break;
      case 4: v[0].runN(x, c.g, c.k, soft, lp, bp, hp); y = hp; break;
      case 5: v[0].runN(x, c.g, c.k * .8f, [](float z) { return z + .2f * z * std::abs(z); }, lp, bp, hp); y = bp * 1.6f; break;
      case 6: v[0].runN(x, c.g, c.k, soft, lp, bp, hp); y = bp * 1.3f; break;
      case 7: y = l.run(x, c.g, c.lad * 2.2f, 0, 2); break; case 8: y = l.run(x, c.g, c.lad, 0, 4); break;
      case 9: y = l.run(x, c.g, c.lad * 2.2f, .5f, 2); break; case 10: y = l.run(x, c.g, c.lad, .9f, 4); break;
      case 11: v[0].runN(x, c.g, c.k, soft, lp, bp, hp); y = lp * c.amp; break;
      case 12: v[0].runN(x, c.g, c.k, [](float z) { return sat(z * 1.8f) * .56f; }, lp, bp, hp); y = sat(lp * 1.2f); break;
      case 13: v[0].runN(x, c.g, c.k * .8f, [](float z) { return z + .2f * z * std::abs(z); }, lp, bp, hp); { float l2, b2, h2; v[1].run(lp, c.g, 1.4f, l2, b2, h2); y = l2; } break;
      case 14: v[0].runN(x, c.g, c.k, soft, lp, bp, hp); y = lp; break;
      case 15: { float G = c.g / (1 + c.g), q = (x - one) * G; y = q + one; one = y + q; } break;
      case 16: { static const float K[4] = {1.96f, 1.66f, 1.11f, .39f}; y = x; for (int i = 0; i < 4; ++i) { v[i].run(y, c.g, i == 3 ? std::min(K[3], c.k * .2f + .05f) : K[i], lp, bp, hp); y = lp; } } break;
      default: y = 0; for (int i = 0; i < 3; ++i) { v[i].run(x, c.fg[i], c.fk, lp, bp, hp); y += bp * c.fa[i] * .8f; } break;
    }
    if (!(std::abs(y) < 32.f)) { reset(); y = 0; }
    if (dr && c.post) y = sat(y * c.drive) / std::sqrt(c.drive);
    return y; } };
}
