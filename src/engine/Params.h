#pragma once
// The parameter space mirrors the int16 fields of the patch dump structure:
// parameter index == int16 index inside VoiceDump. Values are kept in display units.
#include "SysexFormat.h"
#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
namespace okta {
#define OKTA_IX(f) int(offsetof(okta::VoiceDump, f) / 2)
#define OKTA_OP(f) int(offsetof(okta::OscDump, f) / 2)
#define OKTA_EN(f) int(offsetof(okta::EnvDump, f) / 2)
#define OKTA_LF(f) int(offsetof(okta::LfoDump, f) / 2)
constexpr int kOpBase = OKTA_IX(Op), kOpSize = 56, kEnvBase = OKTA_IX(Env), kEnvSize = 29,
              kLfoBase = OKTA_IX(Lfo), kLfoSize = 82, kStructParams = 2560;
inline constexpr int opP(int o, int f) { return kOpBase + o * kOpSize + f; }
inline constexpr int envP(int e, int f) { return kEnvBase + e * kEnvSize + f; }
inline constexpr int lfoP(int l, int f) { return kLfoBase + l * kLfoSize + f; }
// Extra slots without a (confirmed) place in the dump struct
constexpr int kOscVel = 2560;     // [8] velocity > initial level (page 5)
constexpr int kMaster = 2568, kLimiter = 2569, kArpOn = 2570;
constexpr int kModPitch = 2572;   // [8] virtual: pitch modulation in semitones
constexpr int kModPan = 2580;     // virtual: voice pan
constexpr int kNumParams = 2584;
constexpr int kVoiceParams = OKTA_IX(ArpTempo); // contiguous range copied into every voice

enum class Unit { U128, Bi64, Bi128, Int, Pct, BiPct, Choice, Toggle, EnvTime, Ratio, Hz, Cent, Deg, LfoRate, Generic };
struct ParamDef {
  int index = -1;
  std::string id, name;
  Unit unit = Unit::Int;
  float min = 0, max = 1, def = 0;
  const std::vector<std::string>* choices = nullptr;
  bool automatable = false;
  float rawMul = 0;   // 0 = level-type field, multiplied by the detected file scale
};
const std::vector<ParamDef>& paramDefs();
const ParamDef* paramDef(int index);           // nullptr when the slot is unused
const ParamDef* paramById(const std::string&);
std::string formatValue(int index, float v, const float* allValues = nullptr);

// Choice lists
const std::vector<std::string>& waveNames();
const std::vector<std::string>& listOf(const char* key);
int syncLength16ths(int); // unused helper kept for UI
double syncBeats(int divisionIndex);           // length in quarter notes
double arpBeats(int divisionIndex);

// Envelope time law reconstructed from example values
double envTimeMs(double u, double maxMs);

// Modulation
struct ModDest { std::string name, group; std::vector<int> targets; float range; };
const std::vector<std::string>& modSources();
const std::vector<ModDest>& modDests();
int modSourceByName(const std::string&); int modDestByName(const std::string&);
enum Src { S_None, S_Env1, S_Lfo1 = 6, S_LfoP1 = 11, S_OscEnv1 = 16, S_Key = 24, S_PolyAT, S_MonoAT, S_VelOn, S_VelOff,
  S_VoiceMod, S_VoiceModP, S_Wheel, S_Bend, S_RbnAbs, S_RbnAbsP, S_RbnRel, S_MpeX, S_MpeYr, S_MpeYa, S_Exp, S_Sus, S_CV1, S_CV2, S_CC0, S_Count = S_CC0 + 128 };

// FX slot descriptions (type dependent meaning of Param1..5, stored 0..128)
struct FxParam { const char* name; float min, max, def; const char* unit; };
const FxParam& fxParam(int type, int i);       // type 1..9
inline float fxReal(int type, int i, float v128) { auto& p = fxParam(type, i); return p.min + (p.max - p.min) * v128 / 128.f; }
inline float fxStore(int type, int i, float real) { auto& p = fxParam(type, i); return (real - p.min) / (p.max - p.min) * 128.f; }

struct Patch {
  std::array<std::atomic<float>, kNumParams> v;
  std::string name = "Init", author = "", category = "";
  std::string macroName[8];
  std::vector<uint8_t> raw;                    // original 5120 byte dump, when imported
  std::vector<uint8_t> rawSeq;                 // opaque sequence block
  std::vector<float> rawValues;                // values right after import (to find edits)
  float rawScale = 0;
  Patch() { init(); }
  void init();
  float get(int i) const { return v[(size_t)i].load(std::memory_order_relaxed); }
  void set(int i, float x);
  void copyFrom(const Patch&);
  std::string toText() const;
  bool fromText(const std::string&);
};
// Factory (own) presets
int numPresets(); const char* presetName(int); const char* presetCategory(int); void loadPreset(Patch&, int);
}
