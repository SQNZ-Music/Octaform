#include "Waves.h"
#include <cmath>
#include <complex>
#include <functional>
#include <random>
namespace okta {
using C = std::complex<double>;
static const double PI = 3.14159265358979323846;
static void fft(std::vector<C>& a, bool inv) {
  size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
  for (size_t len = 2; len <= n; len <<= 1) { double an = 2 * PI / double(len) * (inv ? 1 : -1); std::vector<C> w(len / 2); for (size_t k = 0; k < len / 2; ++k) w[k] = std::polar(1.0, an * double(k));
    for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { C u = a[i + k], v = a[i + k + len / 2] * w[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; } }
  if (inv) for (auto& x : a) x /= double(n);
}
const Waves& Waves::get() { static const Waves w; return w; }
// The five classic shapes are exact. The remaining slots are our own
// spectra; they are not samples of any instrument.
Waves::Waves() : data(size_t(kCount) * kLevels * (kSize + 1)) {
  using F = std::function<double(double)>;
  auto fr = [](double x) { return x - std::floor(x); };
  auto sn = [](double p) { return std::sin(2 * PI * p); };
  auto tri = [fr](double p) { p = fr(p + .25); return p < .5 ? 4 * p - 1 : 3 - 4 * p; };
  auto saw = [fr](double p) { return 2 * fr(p + .5) - 1; };
  auto pul = [fr](double p, double w) { return fr(p) < w ? 1. : -1.; };
  auto skew = [fr](double p, double w) { p = fr(p); return p < w ? 2 * p / w - 1 : 1 - 2 * (p - w) / (1 - w); };
  int idx = 0;
  auto store = [&](std::vector<C>& sp) {
    sp[0] = 0; double peak = 0;
    for (int l = 0; l < kLevels; ++l) { std::vector<C> t(kSize); int h = std::max(1, 1024 >> l) - (l == 0);
      for (int k = 1; k <= h; ++k) { double g = 1; if (k > h * 3 / 4 && h > 4) g = std::cos((k - h * .75) / (h * .25) * PI / 2 * .8); t[size_t(k)] = sp[size_t(k)] * g; t[size_t(kSize - k)] = std::conj(t[size_t(k)]); }
      fft(t, true); if (l == 0) { for (auto& x : t) peak = std::max(peak, std::abs(x.real())); if (peak < 1e-9) peak = 1; }
      float* o = data.data() + (size_t(idx) * kLevels + size_t(l)) * (kSize + 1); for (int i = 0; i < kSize; ++i) o[i] = float(t[size_t(i)].real() / peak); o[kSize] = o[0]; }
    ++idx; };
  auto time = [&](const F& f) { std::vector<C> t(kSize); for (int i = 0; i < kSize; ++i) { double s = 0; for (int k = 0; k < 4; ++k) s += f((i + k * .25 + .125 - .5) / kSize); t[size_t(i)] = s / 4; } fft(t, false); store(t); };
  // amplitude per harmonic; phases sine-aligned or pseudo-random
  auto spec = [&](const std::function<double(int)>& a, unsigned seed = 0) { std::vector<C> t(kSize); std::mt19937 r(seed); for (int k = 1; k < 1024; ++k) { double ph = seed ? double(r() % 10000) / 10000 * 2 * PI : -PI / 2; t[size_t(k)] = std::polar(a(k) * kSize / 2, ph); } store(t); };
  auto each = [&](int n, const std::function<void(int, double)>& f) { for (int i = 0; i < n; ++i) f(i, n > 1 ? double(i) / (n - 1) : 0); };
  auto bump = [](double k, double c, double w) { double x = (k - c) / w; return std::exp(-x * x); };
  time([&](double p) { return sn(p); }); time(tri); time([&](double p) { return .5 * tri(p) + .5 * saw(p); }); time(saw); time([&](double p) { return pul(p, .5); });
  each(4, [&](int i, double) { time([&, i](double p) { double q[4] = {.6 * sn(p) + .4 * saw(p), .6 * sn(p) + .4 * pul(p, .5), .5 * tri(p) + .5 * pul(p, .3), .5 * saw(p) + .5 * pul(p, .5)}; return q[i]; }); });      // blended
  each(11, [&](int, double x) { time([&, x](double p) { p = fr(p); double w = .46 - .43 * x; return sn(p < w ? p / w * .5 : .5 + (p - w) / (1 - w) * .5); }); });      // bent sine
  each(7, [&](int, double x) { time([&, x](double p) { return skew(p + .25, .45 - .42 * x); }); });
  each(3, [&](int i, double) { spec([i](int k) { double c[3] = {4, 9, 20}; return 1. / k / std::sqrt(1 + std::pow(k / c[i], 6)) * (1 + 2 * std::exp(-std::pow((k - c[i]) / (c[i] * .2), 2))); }); });
  each(6, [&](int, double x) { time([&, x](double p) { double t = tri(p); return std::tanh(t * (1 + 5 * x)) + .3 * x * tri(2 * p); }); });
  each(5, [&](int, double x) { time([&, x](double p) { p = fr(p); double w = 1 - .75 * x; return p < w ? tri(p / w) : 0; }); });
  each(5, [&](int i, double x) { time([&, i, x](double p) { return (.7 - .3 * x) * saw(p) + (.3 + .3 * x) * pul(p, .5 - .08 * i) + .2 * tri(p); }); });
  each(4, [&](int i, double) { time([&, i](double p) { return .5 * saw(p) + .3 * saw(2 * p + .1 * i) + .3 * pul(p, .25 + .05 * i); }); });
  each(6, [&](int, double x) { time([&, x](double p) { return (1 - x) * tri(p) + x * saw(p) + .15 * saw(3 * p) * x; }); });
  each(3, [&](int i, double) { time([&, i](double p) { double q = fr(p + .5); return 2 * std::pow(q, 1.5 + i) - 1; }); });
  each(7, [&](int, double x) { time([&, x](double p) { return skew(p, .5 + .48 * x); }); });
  each(8, [&](int i, double x) { spec([i, x](int k) { return 1. / k * (1 + .8 * std::cos(k * (.15 + .22 * i))) / std::sqrt(1 + std::pow(k / (160 - 120 * x), 2)); }); });
  each(4, [&](int i, double) { spec([i](int k) { return std::pow(k, -1. - .18 * i); }); });
  each(3, [&](int i, double) { spec([i](int k) { return k % 2 ? std::pow(k, -.8 - .3 * i) : .05 * i / k; }); });
  each(11, [&](int, double x) { double w = .5 - .45 * x; spec([w](int k) { return std::abs(std::sin(PI * k * w)) / k / std::sqrt(1 + std::pow(k / 14., 2)); }); });
  each(21, [&](int, double x) { double w = .5 - .48 * x; time([&, w](double p) { return std::tanh(6 * (sn(p) - std::cos(PI * (1 - w)) * -1)) ; }); });
  each(19, [&](int, double x) { double w = .5 - .47 * x; time([&, w](double p) { return pul(p, w); }); });
  each(6, [&](int i, double) { double w[6] = {.4, .3, .25, .15, .1, .05}; time([&, i, w](double p) { return pul(p, w[i]); }); });
  // spectral families: seed-stable own designs
  unsigned seed = 101;
  auto fam = [&](int n, int kind) { each(n, [&](int i, double x) { unsigned s = seed++; std::mt19937 r(s); auto u = [&r] { return double(r() % 10000) / 10000; };
    double a = u(), b = u(), c = u(); std::vector<double> h(1024, 0.);
    for (int k = 1; k < 1024; ++k) { double v = 0;
      switch (kind) {
        case 0: v = std::pow(k, -1.1) * (.3 + 2 * bump(k, 3 + 14 * x, 1.5 + 2 * a)); break;                          // resonant sweep
        case 1: { double m = 2 + i * .5; v = 1. / k * std::abs(std::sin(PI * k / m)) + .8 * bump(k, m, .8); } break;  // sync/clav
        case 2: v = (k == 1 || k == 2 || k == 3 || k == 4 || k == 6 || k == 8 || k == 10 || k == 12 || k == 16) ? .25 + .75 * std::fmod(a * k * 7.31 + b * i, 1.) : 0; break; // drawbars
        case 3: v = std::pow(k, -.9) * (std::fmod(std::sin(k * 12.9898 + s) * 43758.5453, 1.)); v = std::abs(v); break; // rough digital
        case 4: { static const double f[5][3] = {{7, 11, 25}, {4, 19, 25}, {3, 22, 30}, {5, 8, 24}, {3, 7, 22}}; auto* q = f[(i) % 5]; v = std::pow(k, -1.) * .3 + bump(k, q[0] * (.9 + .2 * a), 1.2) + .6 * bump(k, q[1], 1.8) + .35 * bump(k, q[2], 2.5); } break; // vocal
        case 5: v = 1.2 * bump(k, 1, .3) + (k % (2 + i % 5) == 1 ? std::pow(k, -.75 - .4 * c) : 0); break;            // hollow / bell steps
        case 6: v = std::exp(-k * (.05 + .25 * (1 - x))) * (1 + std::cos(k * (1 + 2 * b))); break;                   // additive glass
        case 7: v = 1. / k * (k % 2 ? 1 : .2 + .8 * x) / std::sqrt(1 + std::pow(k / (6 + 60 * a), 4)); break;          // square family
        default: v = bump(k, 2 + 5 * a, 1) + .8 * bump(k, 9 + 12 * b, 1.5) + .6 * bump(k, 24 + 24 * c, 3) + .3 * bump(k, 1, .4); // clusters
      } h[size_t(k)] = v; }
    bool aligned = kind == 1 || kind == 2 || kind == 7; spec([&h](int k) { return h[size_t(k)]; }, aligned ? 0 : s); }); };
  fam(8, 0); fam(5, 1); fam(4, 7); fam(6, 6); fam(7, 3); fam(7, 8); fam(5, 5); fam(3, 0); fam(9, 3); fam(5, 5); fam(8, 8); fam(7, 6); fam(2, 7); fam(3, 0); fam(3, 6); fam(3, 3); fam(6, 4); fam(5, 0); fam(8, 7);
  fam(6, 1); fam(6, 5); fam(4, 0); fam(7, 2); fam(8, 8); fam(5, 3); fam(8, 2); fam(7, 6); fam(7, 1); fam(4, 0); fam(4, 4); fam(15, 7);
}
}
