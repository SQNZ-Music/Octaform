#include "Fx.h"
#include "Filters.h"
#include "Params.h"
namespace okta {
static constexpr float TAU = 6.2831853f;
static inline float coef(float hz, float sr) { return 1 - std::exp(-TAU * std::min(hz, sr * .45f) / sr); }
static inline float db(float x) { return std::pow(10.f, x / 20.f); }
static inline float toneCut(float v) { return v < 0 ? 200.f * std::pow(100.f, 1 + v / 64.f) : 20.f * std::pow(200.f, v / 64.f); }
void MultiFx::prepare(double s) { sr = float(s); for (auto& x : d) x.alloc(int(sr * .06f)); reset(); }
void MultiFx::reset() { for (auto& x : d) x.clear(); for (int c = 0; c < 2; ++c) { for (auto& z : ap[c]) z = 0; fb[c] = hold[c] = 0; a[c].z = b[c].z = this->c[c].z = e[c].z = 0; bq[c][0] = bq[c][1] = 0; } env = cnt = 0; }
void MultiFx::process(float* L, float* R, int n, int type, const float* q, float wet, bool side, double beat, double beatInc) {
  if (type != lastType) { reset(); lastType = type; } if (type <= 0) return;
  float v[5]; for (int i = 0; i < 5; ++i) v[i] = fxReal(type, i, q[i]); float dry = 1 - wet; float* io[2] = {L, R};
  for (int i = 0; i < n; ++i) { float x[2] = {L[i], R[i]}, y[2] = {x[0], x[1]};
    switch (type) {
      case 1: case 2: { ph += v[0] / sr; if (ph >= 1) ph -= 1; float off = v[2] / 360.f, dep = v[1] / 128.f; bool st = v[4] > .5f;
        for (int c = 0; c < 2; ++c) { float lf = .5f + .5f * std::sin(TAU * (float(ph) + (c ? off : 0))); float ms = type == 1 ? 7 + 11 * dep * lf : .4f + 7 * dep * lf; d[c].put(x[c] + fb[c] * v[3] / 66.f); y[c] = d[c].get(ms * .001f * sr); fb[c] = y[c]; if (type == 2) y[c] = .7f * (x[c] + y[c]); }
        if (!st) y[0] = y[1] = .5f * (y[0] + y[1]); break; }
      case 3: { ph += v[0] / sr; ph2 += v[1] / sr; if (ph >= 1) ph -= 1; if (ph2 >= 1) ph2 -= 1; float m = .5f * (x[0] + x[1]); float lo = a[0].lp(b[0].lp(m, coef(800, sr)), coef(800, sr)), hi = m - lo; float bal = v[4] / 63.f; float gl = std::min(1.f, 1 - bal), gh = std::min(1.f, 1 + bal);
        float s1 = std::sin(TAU * float(ph)), s2 = std::sin(TAU * float(ph2)); d[0].put(lo); d[1].put(hi); float da = v[2] / 127.f, dh = v[3] / 127.f;
        for (int c = 0; c < 2; ++c) { float sg = c ? -1.f : 1.f; y[c] = gl * d[0].get((1.2f + .6f * da * s1 * sg) * .001f * sr) * (1 + .3f * da * s1 * sg) + gh * d[1].get((.9f + .5f * dh * s2 * sg) * .001f * sr) * (1 + .5f * dh * s2 * sg); } break; }
      case 4: { ph += v[0] / sr; if (ph >= 1) ph -= 1; for (int c = 0; c < 2; ++c) { float lf = .5f + .5f * std::sin(TAU * (float(ph) + (c ? v[4] / 360.f : 0))); float f = 120.f * std::pow(2.f, v[3] / 127.f * 4 + lf * v[2] / 127.f * 4); float t = std::tan(3.14159f * std::min(f, sr * .4f) / sr), k = (t - 1) / (t + 1); float z = x[c] + fb[c] * v[1] / 66.f; for (int s = 0; s < 6; ++s) { float o = k * z + ap[c][s]; ap[c][s] = z - k * o; z = o; } fb[c] = z; y[c] = .7f * (x[c] + z); } break; }
      case 5: { cnt += v[4] / sr; bool take = cnt >= 1; if (take) cnt -= std::floor(cnt); int ft = int(v[2] + .5f); float g = std::tan(3.14159f * std::min(v[0], sr * .45f) / sr), k = 1 / v[1] * 1.4f; float o = db(v[3]);
        for (int c = 0; c < 2; ++c) { if (take) hold[c] = x[c]; float z = hold[c]; if (ft) { float h = (z - (k + g) * bq[c][0] - bq[c][1]) / (1 + g * (g + k)); float w = g * h, bp = w + bq[c][0]; bq[c][0] = bp + w; w = g * bp; float lp = w + bq[c][1]; bq[c][1] = lp + w; z = ft == 1 ? lp + .5f * bp : ft == 2 ? bp * 1.5f : ft == 3 ? a[c].lp(h * 0 + bp, .4f) * 1.8f : lp; if (ft == 2 || ft == 3) z -= this->c[c].lp(z, coef(ft == 3 ? 350.f : 150.f, sr)); } y[c] = z * o; } break; }
      case 6: { ph += v[0] / sr; if (ph >= 1) ph -= 1; for (int c = 0; c < 2; ++c) { float p = float(ph) + (c ? v[3] / 360.f : 0); float s = std::sin(TAU * p); float w = v[2] > .5f ? b[c].lp(s > 0 ? 1.f : -1.f, .01f) : s; d[c].put(x[c]); y[c] = d[c].get((3 + 2.5f * v[4] / 127.f * s) * .001f * sr) * (1 - v[1] / 128.f * (.5f - .5f * w)); } break; }
      case 7: { float cl = coef(v[3], sr), ch = coef(std::max(v[4], v[3]), sr), gl = db(v[0]), gh = db(v[1]), gm = db(v[2]); for (int c = 0; c < 2; ++c) { float lo = b[c].lp(a[c].lp(x[c], cl), cl), lh = e[c].lp(this->c[c].lp(x[c], ch), ch); y[c] = lo * gl + (lh - lo) * gm + (x[c] - lh) * gh; } break; }
      case 8: { float det = side ? std::max(0.f, 1 - float(std::fmod(beat + i * beatInc, 1.0)) * 3) : std::max(std::abs(x[0]), std::abs(x[1])); env += (det - env) * (1 - std::exp(-1000.f / ((det > env ? v[2] : v[3]) * sr))); float lv = 20 * std::log10(env + 1e-6f) - v[1]; float g = db(lv > 0 ? -lv * (1 - 1 / v[0]) : 0) * v[4] / 128.f; y[0] = x[0] * g; y[1] = x[1] * g; break; }
      case 9: { float dr = db(v[0] / 128.f * 42), as = v[2] / 128.f * .6f, cv = v[3] / 128.f, o = db(v[4]) / std::sqrt(std::sqrt(dr)); for (int c = 0; c < 2; ++c) { float z = x[c] * dr + as; float s = sat(z), h = std::clamp(z * 1.5f, -1.f, 1.f); z = s + (h - s) * cv; z -= b[c].lp(z, coef(12, sr)); if (std::abs(v[1]) > .1f) { float f = coef(toneCut(v[1] * 64 / 63.f), sr), l = a[c].lp(z, f); z = v[1] < 0 ? l : z - l; } y[c] = z * o; } break; }
    }
    for (int c = 0; c < 2; ++c) io[c][i] = x[c] * dry + y[c] * wet; }
}
void Delay::prepare(double s) { sr = float(s); for (auto& x : d) x.alloc(int(sr * 6.2f)); reset(); }
void Delay::reset() { for (auto& x : d) x.clear(); t = 0; rev = 0; }
void Delay::process(float* L, float* R, int n, int type, float ms, float fb, float wt, float ft, float wet) {
  if (wet <= 0) { for (int i = 0; i < n; ++i) { d[0].put(0); d[1].put(0); } return; }
  float target = std::clamp(ms * .001f * sr, 16.f, sr * 3.f); if (t <= 0) t = target; float g = fb / 128.f * 1.02f, a = coef(300.f * std::pow(60.f, ft / 128.f), sr), tf = coef(toneCut(wt), sr);
  for (int i = 0; i < n; ++i) { t += (target - t) * .0004f; float l = L[i], r = R[i], yl, yr;
    if (type == 0) { l = r = .5f * (l + r); }
    if (type == 4) { int len = int(target); if (++rev >= len) rev = 0; int pos = 2 * rev + 1; float w = std::min({1.f, rev / 200.f, (len - rev) / 200.f}); yl = d[0].at(std::min(pos, d[0].m - 4)) * w; yr = d[1].at(std::min(pos, d[1].m - 4)) * w; d[0].put(l + sat(lp[0].lp(yl, a)) * g * .9f); d[1].put(r + sat(lp[1].lp(yr, a)) * g * .9f); }
    else if (type == 2) { yl = d[0].get(t); yr = d[1].get(t); d[0].put(.5f * (l + r) + sat(lp[0].lp(yr, a)) * g); d[1].put(lp[1].lp(yl, a)); }
    else if (type == 3) { float T = t; float A = d[0].get(T / 3), B = d[1].get(T * 2 / 3), CC = .5f * (d[0].get(T) + d[1].get(T)); yl = A + CC; yr = B + CC; d[0].put(l + sat(lp[0].lp(d[0].get(T), a)) * g); d[1].put(r + sat(lp[1].lp(d[1].get(T), a)) * g); }
    else { yl = d[0].get(t); yr = d[1].get(t); d[0].put(l + sat(lp[0].lp(yl, a)) * g); d[1].put(r + sat(lp[1].lp(yr, a)) * g); }
    if (std::abs(wt) > .05f) { float ql = tl[0].lp(yl, tf), qr = tl[1].lp(yr, tf); yl = wt < 0 ? ql : yl - ql; yr = wt < 0 ? qr : yr - qr; }
    L[i] = L[i] * (1 - wet) + yl * wet; R[i] = R[i] * (1 - wet) + yr * wet; }
}
void Reverb::prepare(double s) { sr = float(s); pre.alloc(int(sr * .3f)); for (int i = 0; i < 4; ++i) ap[i].alloc(int(sr * .03f)); for (auto& x : ln) x.alloc(int(sr * .2f)); reset(); }
void Reverb::reset() { pre.clear(); for (auto& x : ap) x.clear(); for (auto& x : ln) x.clear(); for (auto& x : hd) x.z = 0; for (auto& x : ld) x.z = 0; }
void Reverb::process(float* L, float* R, int n, int type, float time, float preMs, float tone, float hi, float lo, float wet) {
  if (wet <= 0) return;
  static const float base[8] = {31.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f}; static const float size[4] = {1, .62f, .38f, 1.7f}; static const float aps[4] = {4.77f, 3.59f, 12.7f, 9.31f}; static const float dif[4] = {.62f, .7f, .55f, .72f}; type &= 3;
  bool freeze = time >= 127.99f; float rt = .12f * std::pow(750.f, time / 127.f); float gain[8], len[8]; for (int k = 0; k < 8; ++k) { float s = base[k] * size[type]; len[k] = s * .001f * sr; gain[k] = freeze ? 1.f : std::pow(10.f, -3 * s * .001f / rt); }
  float ah = coef(18000.f * std::pow(.05f, hi / 128.f), sr), al = coef(20.f * std::pow(30.f, lo / 128.f), sr), tf = coef(toneCut(tone), sr); float md = type == 3 ? 14.f : type == 0 ? 7.f : 3.f;
  for (int i = 0; i < n; ++i) { pre.put(.5f * (L[i] + R[i])); float x = pre.get(std::clamp(preMs * .001f * sr, 1.f, sr * .28f)); ph += .37 / sr; if (ph >= 1) ph -= 1;
    for (int k = 0; k < 4; ++k) { float D = aps[k] * .001f * sr * (type == 2 ? .6f : 1), z = ap[k].get(D), u = x - dif[type] * z; ap[k].put(u); x = z + dif[type] * u; }
    float o[8], s = 0; for (int k = 0; k < 8; ++k) { float m = md * std::sin(TAU * (float(ph) * (1 + k * .13f) + k * .125f)); o[k] = ln[k].get(std::max(2.f, len[k] + m - md)); if (!(freeze && hi <= 0)) o[k] = hd[k].lp(o[k], ah); if (!(freeze && lo <= 0)) o[k] -= ld[k].lp(o[k], al) * (lo / 128.f); s += o[k]; }
    s *= .25f; for (int k = 0; k < 8; ++k) ln[k].put(std::clamp((o[k] - s) * gain[k] + x * .35f * (k & 1 ? -1.f : 1.f), -8.f, 8.f));
    float yl = (o[0] + o[2] - o[4] + o[6]) * .7f, yr = (o[1] - o[3] + o[5] + o[7]) * .7f; if (std::abs(tone) > .05f) { float ql = tn[0].lp(yl, tf), qr = tn[1].lp(yr, tf); yl = tone < 0 ? ql : yl - ql; yr = tone < 0 ? qr : yr - qr; }
    L[i] = L[i] * (1 - wet) + yl * wet; R[i] = R[i] * (1 - wet) + yr * wet; }
}
}
