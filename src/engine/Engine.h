#pragma once
#include "Algorithms.h"
#include "Calibration.h"
#include "Filters.h"
#include "Fx.h"
#include "Mods.h"
#include "Params.h"
#include "Waves.h"
#include <array>
#include <vector>
namespace okta {
struct Transport { double bpm = 0; double beat = 0; bool playing = false; };   // bpm 0 = use patch tempo
class Engine {
public:
  static constexpr int kVoices = 16, kCtl = 16;
  explicit Engine(Patch& p) : patch(p) {}
  void prepare(double sampleRate);
  void noteOn(int ch, int note, float vel); void noteOff(int ch, int note, float vel);
  void controller(int ch, int cc, float v); void pitchBend(int ch, float v); void channelPressure(int ch, float v); void polyPressure(int note, float v);
  void allNotesOff(bool hard);
  void process(float* L, float* R, int n, const Transport&);   // overwrites L/R
  // displays
  std::atomic<int> activeVoices{0}; std::atomic<uint32_t> voiceMask{0}; std::atomic<float> peakL{0}, peakR{0};
  std::array<std::atomic<float>, 8> oscLevel{}; std::array<std::atomic<float>, 5> envLevel{}, lfoValue{};   // newest voice
  std::array<std::atomic<float>, 512> scope{}; std::atomic<int> scopePos{0};
  static void resolveAlgorithm(const float* p, float (*mod)[8], float* direct, float morph, int select);
private:
  struct Core { float ph[8] = {}, out[8] = {}, prev[8] = {}; DigitalFilter df; Ladder af; float dcx = 0, dcy = 0; void reset() { for (int i = 0; i < 8; ++i) ph[i] = out[i] = prev[i] = 0; df.reset(); af.reset(); dcx = dcy = 0; } };
  struct Voice { bool on = false, gate = false, sustained = false, sosten = false, fresh = false; int note = 60, key = 60, ch = 0; float vel = 0, velOff = 0, poly = 0, pan = 0, pitch = 60, glideFrom = 60, glideT = 1, detune = 0, drift = 0, driftT = 0, vcaLast = 0; uint32_t age = 0;
    Env env[13]; LfoState lfo[5]; float src[S_CC0] = {}; float lin[8] = {}, sq[8] = {}; float p[kVoiceParams]; float vp[12]; Core core[2]; float afG = 0; bool everLfo = false; Rng rng; };
  Patch& patch; double sr = 48000, osr = 96000; int os = 2; float base[kNumParams]; float mn[kNumParams], mx[kNumParams];
  Voice voice[kVoices]; LfoState glfo[5]; float gsrc[5] = {}; uint32_t counter = 0; int rotate = 0, panPos = 0; float lastPitch = -1; Rng rng;
  float wheel = 0, bend[17] = {}, press[17] = {}, cc[128] = {}, sus = 0, mpeY[17] = {}; bool pedalMod = false;
  struct Held { int note, ch; float vel; }; std::vector<Held> keys; // physically held
  struct Route { int src; const int* t; int nt; float amt, range; int slot; }; std::vector<Route> routes; float macroMod[8] = {}; std::vector<int> carrierT, modT;
  float vibPh = 0, vibHold = 0; Transport tp; double beat = 0; float fxp[kNumParams > 0 ? 64 : 1] = {};
  // arp
  std::vector<Held> arpNotes; std::vector<int> arpOrder; struct Off { int note; double at; }; std::vector<Off> arpOffs; struct On { int note; float vel; double at, off; }; std::vector<On> arpOns; double arpNext = 0; int arpStep = 0; bool arpWas = false, arpRunning = false; int arpHeld = 0;
  MultiFx preFx, postFx; Delay delay; Reverb reverb; std::vector<float> bufL, bufR; std::array<float, 64> hL{}, hR{}; int hp = 0; std::vector<float> fir; float limEnv = 0, dcL = 0, dcR = 0; int scopeSkip = 0; float scopeLast = 0; bool scopeRun = false; int scopeIx = 0;
  float tempo() const { return tp.bpm > 1 ? float(tp.bpm) : base[OKTA_IX(ArpTempo)]; }
  void snapshot(); void start(int note, int key, int ch, float vel); void startVoice(Voice&, int idx, int key, int note, int ch, float vel, float det, bool legato); void stop(int key, float vel); int pick(int key); int quantNote(int n) const; float panOf(int position) const;
  void trigEnvs(Voice&, int source); EnvParams envParams(const float* p, int e) const; void ctlVoice(Voice&, int idx, float dt); float lfoTick(LfoState&, const float* p, int l, float dt, float stagger, bool advance);
  void renderVoice(Voice&, int idx, float* L, float* R, int n, float dt); void arpTick(double beats); void arpNoteChange();
  void playOn(int ch, int note, float vel); void playOff(int ch, int note, float vel);
};
}
