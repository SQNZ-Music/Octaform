#pragma once
#include <cstdint>
#include <vector>
namespace okta {
// Band-limited single cycle tables, one mip level per octave.
class Waves {
public:
  static constexpr int kSize = 2048, kLevels = 10, kCount = 323;
  static const Waves& get();
  const float* table(int wave, int level) const { return data.data() + (size_t(wave) * kLevels + size_t(level)) * (kSize + 1); }
  static int levelFor(float inc) { int l = 0; float h = inc * 1024.f; while (h > .5f && l < kLevels - 1) { h *= .5f; ++l; } return l; } // 1024>>l harmonics below nyquist
private:
  Waves(); std::vector<float> data;
};
}
