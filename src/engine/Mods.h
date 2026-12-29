#pragma once
#include "Params.h"
#include <algorithm>
#include <cmath>
namespace okta {
struct Rng { uint32_t s = 0x9E3779B9u; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float uni() { return float(next() >> 8) / 16777216.f; } float bi() { return uni() * 2 - 1; } };
// c > 0: fast start (log attack / exp decay), c < 0: slow start, 0 linear
inline float shape(float x, float c) { if (std::abs(c) < .02f) return x; float k = c * 6.f; return (1 - std::exp(-k * x)) / (1 - std::exp(-k)); }
inline float quant(float v, int choice) { if (choice <= 0) return v; float n = float(33 - choice); return std::round(v * n) / n; }
struct EnvParams { float del, a, h, d, s, r; float ac, dc, rc; int quantize, loop, stage; bool legato, reset, freerun; float vel, vcurve; };
class Env {
public:
  enum Stage { Idle, Delay, Attack, Hold, Decay, Sustain, Release };
  Stage stage = Idle; float level = 0;
  void trigger(const EnvParams& p, bool gateOn) { loops = 0; gate = gateOn; start = p.reset ? 0.f : level; if (p.reset) level = 0; go(Delay); }
  void release(const EnvParams& p) { gate = false; if (stage == Idle || stage == Release) return; if (p.freerun && stage != Sustain) return; start = level; go(Release); }
  void kill() { stage = Idle; level = 0; }
  float tick(const EnvParams& p, float dt) {
    for (int guard = 0; guard < 8; ++guard) {
      float len = stage == Delay ? p.del : stage == Attack ? p.a : stage == Hold ? p.h : stage == Decay ? p.d : stage == Release ? p.r : 1e30f;
      if (stage == Idle) { level = 0; break; }
      if (stage == Sustain) { level = p.s; if (!gate) { start = level; go(Release); continue; } break; }
      if (t + dt < len) { t += dt; float x = t / len;
        if (stage == Attack) level = start + (1 - start) * shape(x, p.ac); else if (stage == Hold) level = 1;
        else if (stage == Decay) level = 1 + (p.s - 1) * shape(x, p.dc); else if (stage == Release) level = start * (1 - shape(x, p.rc));
        else level = start * (1 - x);
        break; }
      dt -= std::max(0.f, len - t);
      switch (stage) {
        case Delay: start = 0; go(Attack); break;
        case Attack: level = 1; if (loopEnd(p, 0)) go(Hold); break;
        case Hold: level = 1; if (loopEnd(p, 1)) go(Decay); break;
        case Decay: level = p.s; if (loopEnd(p, 2)) go(Sustain); break;
        case Release: level = 0; stage = Idle; break;
        default: break; }
      if (dt <= 0) break;
    }
    return quant(level, p.quantize);
  }
private:
  bool loopEnd(const EnvParams& p, int st) { if (p.loop <= 0 || p.stage != st || (!gate && !p.freerun)) return true; if (p.loop < 50 && ++loops > p.loop) return true; start = level; go(Delay); return false; } // choice 50 = infinite
  void go(Stage s) { stage = s; t = 0; }
  float t = 0, start = 0; int loops = 0; bool gate = false;
};
struct LfoState {
  double ph = 0; float age = 0, val = 0, held = 0, target = 0, smooth = 0; int step = 0; bool done = false, wrapped = false; Rng rng;
  void restart(bool stepMode, int steps, bool first) { age = 0; done = false; if (stepMode) { step = first ? 0 : (step + 1) % std::max(1, steps); } else { ph = 0; held = rng.bi(); target = rng.bi(); } }
};
}
