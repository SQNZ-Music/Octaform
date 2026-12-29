#include "Engine.h"
#include "Scales.h"
#include <cstring>
namespace okta {
static constexpr float PIf = 3.14159265f;
#define P(f) OKTA_IX(f)
void Engine::prepare(double s) {
  sr = s; os = s < 80000 ? 2 : 1; osr = sr * os; bufL.assign(size_t(kCtl * 2), 0); bufR = bufL; preFx.prepare(sr); postFx.prepare(sr); delay.prepare(sr); reverb.prepare(sr); Waves::get(); modDests(); modSources();
  fir.assign(47, 0); double sum = 0; for (int i = 0; i < 47; ++i) { double x = i - 23, w = .42 + .5 * std::cos(PIf * x / 24) + .08 * std::cos(2 * PIf * x / 24); double h = x == 0 ? .46 : std::sin(PIf * .46 * x) / (PIf * x); fir[size_t(i)] = float(h * w); sum += h * w; } for (auto& f : fir) f = float(f / sum);
  for (int i = 0; i < kNumParams; ++i) { auto* d = paramDef(i); mn[i] = d ? d->min : -1e9f; mx[i] = d ? d->max : 1e9f; }
  keys.reserve(128); arpNotes.reserve(128); arpOns.reserve(256); arpOffs.reserve(256); arpOrder.reserve(1024); routes.reserve(256); carrierT.reserve(64); modT.reserve(64);
  for (int i = 0; i < kVoices; ++i) voice[i].rng.s = 0x1234567u * uint32_t(i + 1) + 99; allNotesOff(true); snapshot();
}
void Engine::allNotesOff(bool hard) { keys.clear(); arpNotes.clear(); arpOns.clear(); arpOffs.clear(); arpHeld = 0; sus = 0; for (auto& v : voice) { v.sustained = v.sosten = false; if (hard) { v.on = v.gate = false; for (auto& e : v.env) e.kill(); } else if (v.on) { v.gate = false; for (int e = 0; e < 13; ++e) v.env[e].release(envParams(v.p, e)); } } if (hard) { delay.reset(); reverb.reset(); preFx.reset(); postFx.reset(); } }
void Engine::resolveAlgorithm(const float* p, float (*mod)[8], float* direct, float morph, int select) {
  std::memset(mod, 0, sizeof(float) * 64); std::memset(direct, 0, sizeof(float) * 8);
  auto addAlgo = [&](int a, float w) { auto& A = kAlgos[std::clamp(a, 0, kNumAlgos - 1)]; for (int t = 0; t < 8; ++t) { if (A.carriers >> t & 1) direct[t] += w; for (int s = 0; s < 8; ++s) if (A.mod[t] >> s & 1) mod[s][t] += w; } };
  int mode = int(p[P(AlgoMode)]);
  if (mode == 2) { for (int s = 0; s < 8; ++s) for (int t = 0; t < 8; ++t) if (s != t && p[P(AlgoUserData) + s * 8 + t] > .5f) mod[s][t] = 1; direct[0] = 1; for (int o = 1; o < 8; ++o) direct[o] = p[opP(o, OKTA_OP(DirectOut))] > .5f ? 1.f : 0.f; }
  else if (mode == 1) { int slots[8], n = 0; for (int i = 0; i < 8; ++i) { int s = int(p[P(AlgoListAlgo1) + i]); if (s > 0 || i == 0) slots[n++] = std::max(s, i == 0 ? 2 : 1); } float x = std::clamp(morph - 1, 0.f, float(n - 1)); int i = std::min(int(x), n - 1); float f = x - float(i); if (slots[i] >= 2) addAlgo(slots[i] - 2, 1 - f); if (f > 0 && i + 1 < n && slots[i + 1] >= 2) addAlgo(slots[i + 1] - 2, f); }
  else addAlgo(select, 1);
}
void Engine::snapshot() {
  for (int i = 0; i < kNumParams; ++i) base[i] = patch.get(i);
  auto& dests = modDests(); auto& defs = dests;
  float m[8]; for (int i = 0; i < 8; ++i) m[i] = std::clamp(base[P(HomeValue) + i] + macroMod[i], 0.f, 128.f);
  auto applyTo = [&](const ModDest& d, float delta) { if (d.targets.empty()) return; auto put = [&](int ix) { if (ix >= P(HomeValue) && ix < P(HomeValue) + 8) return; base[ix] = std::clamp(base[ix] + delta * d.range, mn[ix], mx[ix]); };
    if (d.targets[0] < 0) { float mod[8][8], dir[8]; resolveAlgorithm(base, mod, dir, base[P(AlgoMorph)], int(base[P(AlgoSelect)])); for (int o = 0; o < 8; ++o) if ((dir[o] > 0) == (d.targets[0] == -1)) put(opP(o, d.targets[1])); }
    else for (int ix : d.targets) put(ix); };
  for (int i = 0; i < 64; ++i) { int t = int(base[P(Macro_Target_Num) + i]); if (t <= 0) continue; int k = i / 8; bool btn = base[P(MacroBtnState) + k] > .5f; float a = btn ? base[P(Macro_Direct_Value) + i] / 128.f : m[k] / 128.f * base[P(Macro_Depth) + i] / 128.f; if (a != 0) applyTo(dests[size_t(t)], a); }
  routes.clear(); carrierT.clear(); modT.clear(); float mod[8][8], dir[8]; resolveAlgorithm(base, mod, dir, base[P(AlgoMorph)], int(base[P(AlgoSelect)]));
  // group destinations share two small target lists per field (init level / env level)
  static thread_local int grp[4][8]; int gn[4] = {}; for (int g = 0; g < 2; ++g) for (int f = 0; f < 2; ++f) for (int o = 0; o < 8; ++o) if ((dir[o] > 0) == (g == 0)) grp[g * 2 + f][gn[g * 2 + f]++] = opP(o, f ? OKTA_OP(EnvLevel) : OKTA_OP(initLvl));
  for (int i = 0; i < 32; ++i) { int s = int(base[P(Mod_Source_Num) + i]), t = int(base[P(Mod_Target_Num) + i]); if (s <= 0 || t <= 0) continue; auto& d = defs[size_t(t)]; if (d.targets.empty()) continue;
    if (d.targets[0] < 0) { int g = (d.targets[0] == -1 ? 0 : 2) + (d.targets[1] == OKTA_OP(EnvLevel) ? 1 : 0); routes.push_back({s, grp[g], gn[g], base[P(Mod_Depth) + i], d.range, i}); }
    else routes.push_back({s, d.targets.data(), int(d.targets.size()), base[P(Mod_Depth) + i], d.range, i}); }
}
int Engine::quantNote(int n) const { unsigned m = kScales[std::clamp(int(base[P(Scale)]), 0, kNumScales - 1)].mask; if (m == 0xFFF) return n; int k = int(base[P(ScaleKey)]); for (int d = 0; d < 12; ++d) { if (m >> (((n - d - k) % 12 + 12) % 12) & 1) return n - d; } return n; }
float Engine::panOf(int pos) const {
  static const int8_t T[7][16] = {{9,7,11,5,13,3,15,1,16,2,14,4,12,6,10,8},{15,13,11,9,7,5,3,1,2,4,6,8,10,12,14,16},{2,4,6,8,10,12,14,16,15,13,11,9,7,5,3,1},{1,16,2,15,3,14,4,13,5,12,6,11,7,10,8,9},{9,10,11,12,13,14,15,16,1,2,3,4,5,6,7,8},{8,7,6,5,4,3,2,1,9,10,11,12,13,14,15,16},{9,10,11,12,13,14,15,16,8,7,6,5,4,3,2,1}};
  int m = int(base[P(StMode)]); float w = base[P(StWidth)] / 127.f; if (m == 15) return 0; if (m == 14) return const_cast<Engine*>(this)->rng.bi() * w;
  for (int i = 0; i < 16; ++i) if (T[m / 2][i] == (pos & 15) + 1) { float x = (float(i) - 7.5f) / 7.5f; return (m & 1 ? -x : x) * w; } return 0;
}
EnvParams Engine::envParams(const float* p, int e) const { // 0..4 main, 5..12 oscillators
  EnvParams r; bool osc = e >= 5; int o = e - 5; auto g = [&](int fe, int fo) { return p[osc ? opP(o, fo) : envP(e, fe)]; };
  bool slow = g(OKTA_EN(EnvSpdmode), OKTA_OP(EnvSpdMode)) > .5f, bpm = g(OKTA_EN(EnvBpmSync), OKTA_OP(EnvBpm)) > .5f; float spb = 60.f / tempo();
  auto tm = [&](int fe, int fo, int be, int bo, double mxv, float sl) { return bpm ? float(syncBeats(int(g(be, bo) + .5f))) * spb : float(envTimeMs(g(fe, fo), mxv)) * .001f * (slow ? sl : 1); };
  r.del = tm(OKTA_EN(EnvDelay), OKTA_OP(EnvDelay), OKTA_EN(EnvDelay_B), OKTA_OP(EnvDelay_B), 32000, 1.875f); r.a = tm(OKTA_EN(EnvAttack), OKTA_OP(EnvAttack), OKTA_EN(EnvAttack_B), OKTA_OP(EnvAttack_B), 36000, 16.667f); r.h = tm(OKTA_EN(EnvHold), OKTA_OP(EnvHold), OKTA_EN(EnvHold_B), OKTA_OP(EnvHold_B), 36000, 16.667f);
  r.d = tm(OKTA_EN(EnvDecay), OKTA_OP(EnvDecay), OKTA_EN(EnvDecay_B), OKTA_OP(EnvDecay_B), 60000, 15); r.r = tm(OKTA_EN(EnvRelease), OKTA_OP(EnvRelease), OKTA_EN(EnvRelease_B), OKTA_OP(EnvRelease_B), 60000, 15); r.s = g(OKTA_EN(EnvSustain), OKTA_OP(EnvSustain)) / 128.f;
  r.ac = g(OKTA_EN(EnvAttCrv), OKTA_OP(EnvAtCrv)) / 64; r.dc = g(OKTA_EN(EnvDecayCrv), OKTA_OP(EnvDcCrv)) / 64; r.rc = g(OKTA_EN(EnvRlsCrv), OKTA_OP(EnvRlCrv)) / 64; r.quantize = int(g(OKTA_EN(EnvQuantize), OKTA_OP(EnvQuan))); r.loop = int(g(OKTA_EN(EnvRepeat), OKTA_OP(EnvLoop))); r.stage = int(g(OKTA_EN(EnvStageloop), OKTA_OP(StageLoop)));
  r.legato = g(OKTA_EN(EnvLegato), OKTA_OP(Legato)) > .5f; r.reset = g(OKTA_EN(EnvReset), OKTA_OP(Reset)) > .5f; r.freerun = g(OKTA_EN(EnvFreeRun), OKTA_OP(Freerun)) > .5f; r.vel = g(OKTA_EN(EnvVeloAmt), OKTA_OP(VeloAmt)) / 64; r.vcurve = g(OKTA_EN(EnvVeloCurve), OKTA_OP(VeloCurve)) / 64; return r;
}
void Engine::trigEnvs(Voice& v, int src) { for (int e = 0; e < 13; ++e) for (int t = 0; t < 4; ++t) if (int(base[e >= 5 ? opP(e - 5, OKTA_OP(Trigger1) + t) : envP(e, OKTA_EN(EnvTrigSrc1) + t)]) == src) { v.env[e].trigger(envParams(v.p, e), v.gate); break; } }
int Engine::pick(int key) {
  int mode = int(base[P(Polymode)]); int lim = std::min(int(base[P(VoiceLimit)]), base[P(OscStereo)] > .5f ? 8 : 16); if (mode >= 8) lim = base[P(OscStereo)] > .5f ? 8 : 16;
  if (mode == 1) for (int i = 0; i < lim; ++i) if (voice[i].on && !voice[i].gate && voice[i].key == key) return i;
  int st = mode == 1 ? 0 : rotate; for (int k = 0; k < lim; ++k) { int i = (st + k) % lim; if (!voice[i].on || (mode == 1 && !voice[i].gate && !voice[i].sustained)) return i; }
  int best = -1; uint32_t a = ~0u; for (int pass = 0; pass < 2 && best < 0; ++pass) for (int i = 0; i < lim; ++i) if (!voice[i].sosten && (pass || (!voice[i].gate && !voice[i].sustained)) && voice[i].age < a) { a = voice[i].age; best = i; } return best;
}
void Engine::startVoice(Voice& v, int idx, int key, int note, int ch, float vel, float det, bool legato) {
  bool wasOn = v.on; int gl = int(base[P(Glide)]); float from = wasOn ? v.pitch : lastPitch; bool glide = gl > 0 && from > 0 && (base[P(GlideLegato)] < .5f || legato || (wasOn && v.gate));
  v.key = key; v.note = note; v.ch = ch; v.vel = vel; v.detune = det; v.age = ++counter; v.glideFrom = glide ? from : float(note); v.glideT = glide ? 0.f : 1.f; v.sustained = false; v.gate = true; v.poly = 0; lastPitch = float(note);
  if (!wasOn) { for (auto& c : v.core) c.reset(); std::memset(v.lin, 0, sizeof v.lin); std::memset(v.sq, 0, sizeof v.sq); v.vcaLast = 0; v.fresh = true; std::memset(v.src, 0, sizeof v.src); for (auto& e : v.env) e.kill(); }
  std::memcpy(v.p, base, sizeof v.p); if (!wasOn || !legato) { bool rnd = base[P(RandomPhase)] > .5f; if (!wasOn || int(base[P(Polymode)]) < 2) for (int c = 0; c < 2; ++c) for (int o = 0; o < 8; ++o) { float ph = rnd ? v.rng.uni() : base[opP(o, OKTA_OP(Phase))] / 360.f; v.core[c].ph[o] = ph - std::floor(ph); if (rnd && c) v.core[1].ph[o] = v.core[0].ph[o]; } }
  if (base[P(PannerMode)] > .5f) { bool any = false; for (int i = 0; i < kVoices; ++i) if (i != idx && voice[i].on) any = true; if (!any && !wasOn) panPos = 0; } v.pan = panOf(panPos++); v.on = true;
  for (int l = 0; l < 5; ++l) if (int(base[lfoP(l, OKTA_LF(LfoTrigSync))]) == 0) { bool step = int(base[lfoP(l, OKTA_LF(LfoOneShot))]) == 2; v.lfo[l].restart(step, int(base[lfoP(l, OKTA_LF(LfoSteps))]), !v.everLfo); } v.everLfo = true;
  for (int e = 0; e < 13; ++e) { auto ep = envParams(v.p, e); if (ep.legato && legato && v.env[e].stage != Env::Idle) continue; for (int t = 0; t < 4; ++t) if (int(base[e >= 5 ? opP(e - 5, OKTA_OP(Trigger1) + t) : envP(e, OKTA_EN(EnvTrigSrc1) + t)]) == 1) { v.env[e].trigger(ep, true); break; } }
}
void Engine::start(int note, int key, int ch, float vel) {
  int mode = int(base[P(Polymode)]), dens = std::clamp(int(base[P(Density)]), 1, base[P(OscStereo)] > .5f ? 8 : 16); bool legato = keys.size() > 1;
  for (int l = 0; l < 5; ++l) if (int(base[lfoP(l, OKTA_LF(LfoTrigSync))]) == 1) glfo[l].restart(int(base[lfoP(l, OKTA_LF(LfoOneShot))]) == 2, int(base[lfoP(l, OKTA_LF(LfoSteps))]), glfo[l].age <= 0);
  auto det = [&](int i, int n) { return n < 2 ? 0.f : (2.f * float(i) / float(n - 1) - 1) * base[P(Detune)] / 127.f * .5f; };
  if (mode < 2) { int i = pick(key); if (i >= 0) { startVoice(voice[i], i, key, note, ch, vel, 0, legato); rotate = i + 1; } }
  else if (mode < 8) { int n = mode < 5 ? 1 : dens; for (int i = 0; i < n; ++i) startVoice(voice[i], i, key, note, ch, vel, det(i, n), legato); for (int i = n; i < kVoices; ++i) if (voice[i].gate) { voice[i].gate = false; for (int e = 0; e < 13; ++e) voice[i].env[e].release(envParams(voice[i].p, e)); } }
  else { int held = std::max(1, int(keys.size())), n = std::max(1, dens / held); for (int i = 0; i < n; ++i) { int k = pick(key); if (k < 0) break; startVoice(voice[k], k, key, note, ch, vel, det(i, n), legato); rotate = k + 1; } }
}
void Engine::stop(int key, float vel) { for (auto& v : voice) if (v.on && v.gate && v.key == key) { v.velOff = vel; int ped = int(base[P(SusPedal)]); if ((ped == 0 && sus > .5f) || v.sosten) { v.sustained = true; v.gate = false; } else { v.gate = false; for (int e = 0; e < 13; ++e) v.env[e].release(envParams(v.p, e)); } } }
void Engine::playOn(int ch, int note, float vel) {
  int mode = int(base[P(Polymode)]); keys.erase(std::remove_if(keys.begin(), keys.end(), [&](const Held& h) { return h.note == note && h.ch == ch; }), keys.end());
  if (mode >= 2 && mode < 8 && !keys.empty()) { int cur = voice[0].key; int pr = mode < 5 ? mode - 2 : mode - 5; if (voice[0].gate && ((pr == 1 && note > cur) || (pr == 2 && note < cur))) { keys.insert(keys.begin(), {note, ch, vel}); return; } }
  keys.push_back({note, ch, vel}); start(quantNote(note), note, ch, vel);
}
void Engine::playOff(int ch, int note, float vel) {
  int mode = int(base[P(Polymode)]); keys.erase(std::remove_if(keys.begin(), keys.end(), [&](const Held& h) { return h.note == note && h.ch == ch; }), keys.end());
  if (mode >= 2 && mode < 8 && !keys.empty()) { if (voice[0].key == note && voice[0].gate) { int pr = mode < 5 ? mode - 2 : mode - 5; Held h = keys.back(); for (auto& k : keys) if ((pr == 1 && k.note < h.note) || (pr == 2 && k.note > h.note)) h = k; keys.push_back(h); start(quantNote(h.note), h.note, h.ch, h.vel); keys.pop_back(); } return; }
  stop(note, vel);
}
void Engine::noteOn(int ch, int note, float vel) {
  if (vel <= 0) { noteOff(ch, note, 0); return; }
  snapshot(); // a preset may have been loaded since the last block
  if (base[kArpOn] > .5f || arpRunning) { bool latch = base[P(ArpLatchToggle)] > .5f; if (latch && arpHeld == 0) arpNotes.clear(); ++arpHeld; bool first = arpNotes.empty(); arpNotes.push_back({note, ch, vel}); arpNoteChange(); if (first) { arpStep = int(base[P(ArpStpOffst)]); arpNext = beat; arpRunning = true; } return; }
  playOn(ch, note, vel);
}
void Engine::noteOff(int ch, int note, float vel) {
  if (arpHeld > 0) { bool latch = base[P(ArpLatchToggle)] > .5f; --arpHeld; if (!latch) { auto it = std::find_if(arpNotes.begin(), arpNotes.end(), [&](const Held& h) { return h.note == note; }); if (it != arpNotes.end()) { arpNotes.erase(it); arpNoteChange(); } } return; }
  playOff(ch, note, vel);
}
void Engine::controller(int, int n, float v) {
  if (n < 0 || n > 127) return; cc[n] = v; if (n == 1) wheel = v; else if (n == 74) for (auto& y : mpeY) y = v;
  else if (n == 64) { bool was = sus > .5f; sus = v; bool now = v > .5f; int ped = int(base[P(SusPedal)]);
    if (now && !was) { for (auto& x : voice) if (x.on) { if (ped == 1 && x.gate) x.sosten = true; trigEnvs(x, 9); } }
    if (!now && was) for (auto& x : voice) { x.sosten = false; if (x.sustained) { x.sustained = false; for (int e = 0; e < 13; ++e) x.env[e].release(envParams(x.p, e)); } } }
  else if (n == 120) allNotesOff(true); else if (n == 123) allNotesOff(false);
}
void Engine::pitchBend(int ch, float v) { bend[ch & 15] = v; } void Engine::channelPressure(int ch, float v) { press[ch & 15] = v; }
void Engine::polyPressure(int note, float v) { for (auto& x : voice) if (x.on && x.key == note) x.poly = v; }
float Engine::lfoTick(LfoState& s, const float* p, int l, float dt, float off, bool adv) {
  auto g = [&](int f) { return p[lfoP(l, f)]; }; int w = int(g(OKTA_LF(LfoWave))), steps = std::clamp(int(g(OKTA_LF(LfoSteps))), 2, 64), one = int(g(OKTA_LF(LfoOneShot))); bool fast = g(OKTA_LF(LfoSpdmode)) > .5f, bpm = g(OKTA_LF(LfoBPMSync)) > .5f; float spb = 60.f / tempo();
  float r = g(OKTA_LF(LfoRate)); double hz = bpm ? 1.0 / std::max(1e-4, syncBeats(std::max(1, int(g(OKTA_LF(LfoRate_B))))) * spb) : fast ? 5 * std::pow(30.f, r / 128) : r <= 0 ? 0 : .02f * std::pow(1250.f, r / 128);
  float del = bpm ? float(syncBeats(int(g(OKTA_LF(LfoDelay_B))))) * spb : float(envTimeMs(g(OKTA_LF(LfoDelay)), 32000)) * .001f, fade = bpm ? float(syncBeats(int(g(OKTA_LF(LfoFadeIn_B))))) * spb : float(envTimeMs(g(OKTA_LF(LfoFadeIn)), 36000)) * .001f;
  s.wrapped = false; if (adv) { s.age += dt; if (s.age > del && !s.done && one != 2) { double before = s.ph; s.ph += hz * dt; int seg = w == 10 ? steps : 1; if (w >= 7 && w <= 9) { seg = 1; } (void)seg; (void)before; if (s.ph >= 1) { s.wrapped = true; if (one == 1) { s.ph = .999999; s.done = true; } else s.ph -= std::floor(s.ph); s.held = s.target; s.target = s.rng.bi(); } } }
  if (s.age <= del && one != 2) return 0;
  double ph = one == 2 ? double(s.step) / steps : s.ph; ph += g(OKTA_LF(LfoPhase)) / 360.f + off; ph -= std::floor(ph); float x = float(ph), y = 0;
  switch (w) { case 0: y = std::sin(2 * PIf * x); break; case 1: y = x < .25f ? 4 * x : x < .75f ? 2 - 4 * x : 4 * x - 4; break; case 2: y = 2 * x - 1; break; case 3: y = 1 - 2 * x; break; case 4: y = x < .5f ? 1 : -1; break; case 5: y = x < .27f ? 1 : -1; break; case 6: y = x < .13f ? 1 : -1; break; case 7: y = s.held; break; case 8: y = s.rng.bi(); break; case 9: y = s.held + (s.target - s.held) * float(s.ph); break; default: y = g(OKTA_LF(LfoStep) + std::min(63, int(x * float(steps)))) / 64.f; }
  float sm = g(OKTA_LF(LfoSmooth)); if (sm > 0 && one != 2) { float tc = .0005f + sm / 127.f * float(.3 / std::max(.05, hz)); s.smooth += (y - s.smooth) * (1 - std::exp(-dt / tc)); y = s.smooth; } else s.smooth = y;
  y = quant(y, int(g(OKTA_LF(LfoQuan)))); if (fade > 0) y *= std::clamp((s.age - del) / fade, 0.f, 1.f); return y * g(OKTA_LF(LfoLevel)) / 128.f;
}
void Engine::ctlVoice(Voice& v, int idx, float dt) {
  std::memcpy(v.p, base, sizeof v.p); std::memset(v.vp, 0, sizeof v.vp); float* s = v.src; int ch = v.ch & 15;
  s[S_Key] = float(v.note - 60) / 60.f; s[S_PolyAT] = std::max(v.poly, press[ch]); s[S_MonoAT] = press[ch]; s[S_VelOn] = v.vel; s[S_VelOff] = v.velOff; float vm = base[P(VoiceMod) + idx] / 128.f; s[S_VoiceMod] = vm; s[S_VoiceModP] = .5f * (vm + 1); s[S_Wheel] = wheel; s[S_Bend] = bend[ch]; s[S_MpeX] = bend[ch]; s[S_MpeYa] = mpeY[ch]; s[S_MpeYr] = mpeY[ch]; s[S_Exp] = cc[11]; s[S_Sus] = sus;
  if (!routes.empty()) { float dep[32]; for (auto& r : routes) dep[r.slot] = r.amt; auto val = [&](int k) { return k >= S_CC0 ? cc[k - S_CC0] : s[k]; };
    for (auto& r : routes) if (r.t[0] >= P(Mod_Depth) && r.t[0] < P(Mod_Depth) + 32) { int k = r.t[0] - P(Mod_Depth); dep[k] = std::clamp(dep[k] + val(r.src) * dep[r.slot], -128.f, 128.f); }
    for (auto& r : routes) { float d = val(r.src) * dep[r.slot] / 128.f * r.range; for (int i = 0; i < r.nt; ++i) { int t = r.t[i]; if (t < kVoiceParams) v.p[t] = std::clamp(v.p[t] + d, mn[t], mx[t]); else if (t >= kModPitch && t <= kModPan) v.vp[t - kModPitch] += d; } } }
  for (int l = 0; l < 5; ++l) { int tr = int(base[lfoP(l, OKTA_LF(LfoTrigSync))]); LfoState& st = tr == 0 ? v.lfo[l] : glfo[l]; float y = lfoTick(st, v.p, l, dt, tr == 2 ? base[lfoP(l, OKTA_LF(LfoPhaseStagger))] / 360.f * float(idx) : 0, tr == 0); if (tr == 0 && st.wrapped) trigEnvs(v, 2 + l); s[S_Lfo1 + l] = y; s[S_LfoP1 + l] = .5f * (y + base[lfoP(l, OKTA_LF(LfoLevel))] / 128.f); }
  for (int e = 0; e < 13; ++e) { auto ep = envParams(v.p, e); float x = v.env[e].tick(ep, dt); if (ep.vel != 0) { float vv = shape(v.vel, -ep.vcurve); x *= ep.vel > 0 ? 1 - ep.vel * (1 - vv) : 1 + ep.vel * vv; } if (e < 5) s[S_Env1 + e] = x * v.p[envP(e, OKTA_EN(EnvLevel))] / 128.f; else s[S_OscEnv1 + e - 5] = x; }
}
void Engine::renderVoice(Voice& v, int idx, float* L, float* R, int n, float dt) {
  ctlVoice(v, idx, dt); const float* p = v.p; const float* s = v.src; float mod[8][8], dir[8]; resolveAlgorithm(p, mod, dir, p[P(AlgoMorph)], int(p[P(AlgoSelect)] + .5f));
  bool stereo = p[P(OscStereo)] > .5f; int st = int(p[P(OscStereoType)]);
  // glide, drift, common pitch
  if (v.glideT < 1) { float t = .001f * std::pow(5000.f, p[P(GlideTime)] / 127.f); v.glideT = std::min(1.f, v.glideT + dt / t); } float gp = v.glideFrom + (float(v.note) - v.glideFrom) * shape(v.glideT, p[P(GlideCurv)] / 64.f); if (int(p[P(Glide)]) == 2 && v.glideT < 1) gp = float(quantNote(int(std::round(gp)))); v.pitch = gp;
  if ((v.driftT -= dt) <= 0) { v.driftT = .15f + v.rng.uni() * .3f; v.drift += (v.rng.bi() - v.drift) * .4f; } float feel = p[P(AnalogFeel)] / 127.f, drift = (v.drift * .6f + .4f * std::sin(float(idx) * 2.4f)) * feel;
  float vib = 0; { float am = p[P(VibAmt)] * wheel; if (am > 0) { float x = vibPh; int w = int(p[P(VibWave)]); vib = am * (w == 0 ? std::sin(2 * PIf * x) : w == 1 ? 1 - 4 * std::abs(x - .5f) : w == 2 ? (x < .5f ? 1 : -1) : w == 3 ? vibHold : v.rng.bi()); } }
  float common = v.detune + bend[v.ch & 15] * p[P(Pitchbend)] + vib + drift * .25f;
  bool anySolo = false; for (int o = 0; o < 8; ++o) anySolo |= p[opP(o, OKTA_OP(Solo))] > .5f; if (anySolo) for (int o = 0; o < 8; ++o) dir[o] = p[opP(o, OKTA_OP(Solo))] > .5f ? 1.f : 0.f;
  float inc[8], fb[8], lin[8]; int mode[8], wave[8]; float inv[8]; for (int o = 0; o < 8; ++o) { const float* q = p + opP(o, 0); int pm = int(q[OKTA_OP(Pitch)]); float key = q[OKTA_OP(Keytrack)] / 100.f, st0 = 60 + (gp - 60) * key + common + v.vp[o]; float hz;
    if (pm == 0) hz = 440.f * std::pow(2.f, (st0 - 69 + q[OKTA_OP(Semi)] + q[OKTA_OP(Cent)] / 100.f) / 12); else if (pm == 1) hz = 440.f * std::pow(2.f, (st0 - 69) / 12) * q[OKTA_OP(Ratio)] * (1 + q[OKTA_OP(Fine)] / 100.f); else hz = (q[OKTA_OP(Freq)] + q[OKTA_OP(FreqFine)] / 100.f) * std::pow(2.f, v.vp[o] / 12);
    inc[o] = std::min(hz / float(osr), .45f); mode[o] = int(q[OKTA_OP(Mode)]); wave[o] = std::clamp(int(q[OKTA_OP(Waveform)] + .5f), 0, Waves::kCount - 1); inv[o] = q[OKTA_OP(WaveformInvert)] > .5f ? -1.f : 1.f; fb[o] = q[OKTA_OP(Feedback)] / 100.f * cal::kFeedbackCycles * .5f; if (mode[o] > 1 && dir[o] <= 0) fb[o] = 0;
    int es = int(q[OKTA_OP(EnvSrc)]); float ev = es == 0 ? s[S_OscEnv1 + o] : s[S_Env1 + es - 1]; float va = base[kOscVel + o] / 64.f, vf = va >= 0 ? 1 - va * (1 - v.vel) : 1 + va * v.vel; float l = q[OKTA_OP(initLvl)] * vf + q[OKTA_OP(EnvLevel)] * ev + q[OKTA_OP(PolyAtAmt)] * 2 * s[S_PolyAT];
    float bp = q[OKTA_OP(Breakpoint)], sc = 1; if (float(v.note) < bp && q[OKTA_OP(LowerScale)] < 100) sc = 1 - (1 - q[OKTA_OP(LowerScale)] / 100.f) * shape(std::min(1.f, (bp - float(v.note)) / 48.f), q[OKTA_OP(LowerCurve)] / 64); if (float(v.note) > bp && q[OKTA_OP(UpperScale)] < 100) sc = 1 - (1 - q[OKTA_OP(UpperScale)] / 100.f) * shape(std::min(1.f, (float(v.note) - bp) / 48.f), q[OKTA_OP(UpperCurve)] / 64);
    lin[o] = q[OKTA_OP(Mute)] > .5f ? 0 : std::clamp(l / 128.f, 0.f, 1.f) * sc; }
  struct Edge { int8_t s; int8_t m; float w, r; }; Edge ed[8][8]; int ne[8] = {}; for (int t = 0; t < 8; ++t) for (int k = 7; k >= 0; --k) if (mod[k][t] > 0 && (lin[k] > 0 || v.lin[k] > 0)) ed[t][ne[t]++] = {int8_t(k), int8_t(mode[k]), mod[k][t], std::min(8.f, inc[t] / std::max(inc[k], 1e-7f))};
  // reachable oscillators only
  bool need[8] = {}; for (int o = 0; o < 8; ++o) need[o] = dir[o] > 0 && (lin[o] > 0 || v.lin[o] > 0); for (int pass = 0; pass < 8; ++pass) for (int t = 0; t < 8; ++t) if (need[t]) for (int e = 0; e < ne[t]; ++e) need[ed[t][e].s] = true;
  float sq0[8], dl[8], ds[8], l0[8]; float inN = 1.f / float(n); for (int o = 0; o < 8; ++o) { float q = std::pow(lin[o], cal::kLevelPower); if (v.fresh) { v.lin[o] = lin[o]; v.sq[o] = q; } l0[o] = v.lin[o]; sq0[o] = v.sq[o]; dl[o] = (lin[o] - l0[o]) * inN; ds[o] = (q - sq0[o]) * inN; v.lin[o] = lin[o]; v.sq[o] = q; }
  auto& W = Waves::get(); const float* tab[2][8]; int level[8]; for (int o = 0; o < 8; ++o) { float eff = inc[o]; for (int e = 0; e < ne[o]; ++e) { float a = lin[ed[o][e].s] * ed[o][e].w; int m = ed[o][e].m; if (m == 3) eff *= 1 + a * cal::kSyncRange; else if (m == 2) eff *= 1 / std::max(.06f, 1 - a); else if (m > 3) eff *= 1 + a; else eff += std::min(inc[ed[o][e].s], .1f) * a * a * 1.5f; } level[o] = Waves::levelFor(std::min(eff, .45f)); tab[0][o] = tab[1][o] = W.table(wave[o], level[o]); }
  bool vintage = p[P(VintageMode)] > .5f; int bits = int(p[P(BitDepth)]); float bq = 0; if (bits) { static const float B[] = {0, 16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4}; bq = std::pow(2.f, B[bits] - 1); }
  float kt = (gp - 36) * 12.8f / 12; auto velAmt = [&](float a) { a /= 64; return a >= 0 ? 1 - a * (1 - v.vel) : 1 + a * v.vel; };
  float dc = p[P(Flt1Cutoff)] + 2 * p[P(Flt1Env1Amt)] * s[S_Env1] * velAmt(p[P(Flt1Velocity)]) + p[P(Flt1LFO1Amt)] * s[S_Lfo1] + 2 * p[P(Flt1PolyAt)] * s[S_PolyAT] + kt * p[P(Flt1KeyTrk)] / 100 + drift * 3;
  float ac = p[P(Flt2Cutoff)] + 2 * p[P(Flt2Env2Amt)] * s[S_Env1 + 1] * velAmt(p[P(Flt2Velocity)]) + p[P(Flt2LFO2Amt)] * s[S_Lfo1 + 1] + 2 * p[P(Flt2PolyAt)] * s[S_PolyAT] + kt * p[P(Flt2KeyTrk)] / 100 + drift * 4;
  auto DC = DigitalFilter::make(int(p[P(Flt1Type)]), dc, p[P(Flt1Res)], p[P(Flt1Morph)], p[P(Flt1Drive)], p[P(Flt1DrivePos)] > .5f, int(p[P(Flt1VowelOrder)]), float(osr));
  float ahz = std::min(cal::kCutoffBaseHz * std::pow(2.f, std::clamp(ac, 0.f, 140.f) / cal::kCutoffUnitsPerOct), float(osr) * .42f), ag = std::tan(PIf * ahz / float(osr)); if (v.fresh) v.afG = ag; float agd = (ag - v.afG) * inN, agc = v.afG; v.afG = ag; float ak = 4 * p[P(Flt2Res)] / cal::kAnalogSelfOsc; float pd = p[P(Flt2Drive)] / 128.f, pre = 1 + (cal::kPreDriveMax - 1) * pd * pd, prc = 1 / (1 + (pre - 1) * .55f);
  float lf3 = p[P(VCA_Lfo3Amt)] / 64, am = 1 - std::abs(lf3) * .5f * (1 - (lf3 >= 0 ? 1 : -1) * s[S_Lfo1 + 2]); float e3 = s[S_Env1 + 2]; float vg = p[P(VCA_Level)] / 128.f * std::clamp(e3 * velAmt(p[P(VCA_Velocity)]) + p[P(VCA_PolyAt)] / 64 * s[S_PolyAT] * (e3 > 0 ? 1.f : 0.f), 0.f, 1.f) * am + p[P(VCA_InitLevel)] / 128.f; vg *= vg * 1.0f; if (p[P(Snap)] < .5f && vg > v.vcaLast) vg = v.vcaLast + (vg - v.vcaLast) * std::min(1.f, dt / .0012f);
  float g0 = v.vcaLast, gd = (vg - g0) * inN; v.vcaLast = vg; float og = p[P(VCA_OscLevel)] / 128.f * cal::kVoiceGain, fl = p[P(Flt1OutputLvl)] / 64.f; float pan = std::clamp(v.pan + v.vp[kModPan - kModPitch], -1.f, 1.f); float pl = std::cos((pan + 1) * PIf / 4) * 1.4142f, pr = std::sin((pan + 1) * PIf / 4) * 1.4142f;
  int chs = stereo ? 2 : 1; for (int c = 0; c < chs; ++c) { Core& k = v.core[c]; float li[8], sq[8], ic[8], cg[8], mg[8]; for (int o = 0; o < 8; ++o) { li[o] = l0[o]; sq[o] = sq0[o]; ic[o] = inc[o]; float pn = p[opP(o, OKTA_OP(Pan))] / 64, side = stereo ? std::clamp(1 + (c ? pn : -pn), 0.f, 1.f) : 1; cg[o] = dir[o] * (stereo && st != 1 ? side : 1); mg[o] = stereo && st != 0 ? side : 1; if (stereo && dir[o] > 0) ic[o] *= std::pow(2.f, (c ? .5f : -.5f) * p[P(LRDetune)] / 1200.f); }
    float g = agc, vca = g0, outG = fl; bool fbOn[8]; for (int o = 0; o < 8; ++o) fbOn[o] = fb[o] > 0;
    for (int i = 0; i < n; ++i) { float sum = 0; for (int o = 7; o >= 0; --o) { if (!need[o]) { k.ph[o] += ic[o]; if (k.ph[o] >= 1) k.ph[o] -= 1; continue; }
        float ph = k.ph[o], fm = 0; for (int e = 0; e < ne[o]; ++e) { const Edge& E = ed[o][e]; int m = E.s; float w = E.w * mg[m];
            switch (E.m) { case 0: ph += k.out[m] * sq[m] * w * cal::kPmCycles; break; case 1: fm += k.out[m] * sq[m] * w * cal::kPmCycles * 6.2831853f * ic[m]; break;
              default: { float a = std::min(li[m] * w, .995f), x = k.ph[m], y; // phase processes, driven by the modulator's own cycle
                if (E.m == 2) y = std::min(x / (1 - a), .9999f); else if (E.m == 3) { y = x * (1 + a * cal::kSyncRange); y -= float(int(y)); } else if (E.m == 4) { float kn = .5f + a * .49f; y = x < .5f ? 2 * x * kn : kn + (2 * x - 1) * (1 - kn); } else if (E.m == 5) y = x + a * (x - x * x); else { if (x < .5f) { float q = 2 * x; y = .5f * (q + a * (q - q * q)); } else { float q = 2 * x - 1, kn = .5f + a * .49f; y = .5f + .5f * (q < .5f ? 2 * q * kn : kn + (2 * q - 1) * (1 - kn)); } }
                ph += (y - x) * E.r; } } }
        if (fbOn[o]) { float f = fb[o] * (k.out[o] + k.prev[o]); if (mode[o] == 1) fm += f * 2.5f * ic[o]; else ph += f; }
        ph -= float(int(ph)); if (ph < 0) ph += 1; float x = ph * Waves::kSize; int ix = int(x); if (ix >= Waves::kSize) ix = Waves::kSize - 1; float y; const float* T = tab[0][o]; if (vintage) y = std::round(T[ix & ~1] * 2048.f) / 2048.f; else { float f = x - float(ix); y = T[ix] + (T[ix + 1] - T[ix]) * f; }
        k.prev[o] = k.out[o]; k.out[o] = y * inv[o]; if (cg[o] > 0) sum += k.out[o] * sq[o] * cg[o]; float np = k.ph[o] + ic[o] + std::clamp(fm, -.5f, .5f); np -= float(int(np)); if (np < 0) np += 1; k.ph[o] = np; li[o] += dl[o]; sq[o] += ds[o]; }
      float d = sum - k.dcx + .9995f * k.dcy; k.dcx = sum; k.dcy = d; float x = d * og; if (bq > 0) x = std::round(x * bq * 2) / (bq * 2);
      x = k.df.run(x, DC) * outG; x = sat(x * pre) * prc; g += agd; x = k.af.run(x, g, ak, cal::kAnalogComp, 4); vca += gd; x *= vca; if (stereo) { (c ? R : L)[i] += x * (c ? pr : pl); } else { L[i] += x * pl; R[i] += x * pr; } }
    if (!std::isfinite(k.dcy)) k.reset(); }
  v.fresh = false; if (v.env[2].stage == Env::Idle && vg < 1e-5f && p[P(VCA_InitLevel)] <= 0) { v.on = false; v.gate = v.sustained = v.sosten = false; }
}
void Engine::arpNoteChange() {
  int m = int(base[P(ArpMode)]), oc = int(base[P(ArpRange)]), om = int(base[P(ArpOctMode)]); arpOrder.clear(); if (arpNotes.empty()) return; std::vector<int> n; for (auto& h : arpNotes) n.push_back(h.note); if (m != 4) std::sort(n.begin(), n.end()); n.erase(std::unique(n.begin(), n.end()), n.end());
  if (m == 7) { for (int o = 0; o < oc; ++o) arpOrder.push_back(o * (om == 1 ? -12 : 12)); return; }
  std::vector<int> pat = n; if (m == 1) std::reverse(pat.begin(), pat.end()); if (m == 2) pat.insert(pat.end(), n.rbegin(), n.rend()); if (m == 3 && n.size() > 1) for (int i = int(n.size()) - 2; i > 0; --i) pat.push_back(n[size_t(i)]);
  std::vector<int> ocs; for (int o = 0; o < oc; ++o) ocs.push_back(o); if (om == 2) for (int o = oc - 2; o > 0; --o) ocs.push_back(o); for (int o : ocs) for (int x : pat) arpOrder.push_back(x + (om == 1 ? -12 * o : 12 * o));
  if (om == 3 || om == 4) { auto f = arpOrder; if (om == 4 && f.size() > 2) f.assign(arpOrder.begin() + 1, arpOrder.end() - 1); arpOrder.insert(arpOrder.end(), f.rbegin(), f.rend()); }
  if (m == 5) for (size_t i = arpOrder.size(); i > 1; --i) std::swap(arpOrder[i - 1], arpOrder[rng.next() % i]);
}
void Engine::arpTick(double beats) {
  double end = beat + beats; bool on = base[kArpOn] > .5f; if (on != arpWas) { if (!on) { for (auto& o : arpOffs) playOff(0, o.note, 0); arpOffs.clear(); arpOns.clear(); arpNotes.clear(); arpRunning = false; } arpWas = on; }
  if (arpNotes.empty()) arpRunning = false;
  if (arpRunning && !arpOrder.empty()) while (arpNext < end) { double div = arpBeats(int(base[P(ArpRate)])); int len = int(base[P(ArpLength)]); int size = len > 0 ? len : int(arpOrder.size()); int st = ((arpStep % size) + size) % size; float sw = base[P(ArpSwing)] / 100; bool odd = arpStep & 1; double dur = div * 2 * (odd ? 1 - sw : sw), gate = dur * base[P(ArpGate)] / 100; int m = int(base[P(ArpMode)]);
      int rat = 1; if (rng.uni() * 100 < base[P(ArpChance)]) { float r = base[P(ArpRatchet)], u = rng.uni(); if (r > 0) { float c2 = std::min(.5f, r / 64.f), c4 = r > 32 ? std::min(.33f, (r - 32) / 64.f) : 0, c8 = r > 64 ? (r - 64) / 63.f * .33f : 0; if (u < c8) rat = 8; else if (u < c8 + c4) rat = 4; else if (u < c8 + c4 + c2) rat = 2; } }
      float vel = arpNotes.back().vel; auto emit = [&](int note, float ve) { if (note < 0 || note > 127) return; for (int r = 0; r < rat; ++r) { double a = arpNext + dur * r / rat; arpOns.push_back({note, ve, a, a + gate / rat}); } };
      if (m == 7) { int o = arpOrder[size_t(st) % arpOrder.size()]; for (auto& h : arpNotes) emit(h.note + o, h.vel); } else { int note = m == 6 || int(base[P(ArpOctMode)]) == 5 ? arpOrder[rng.next() % arpOrder.size()] : arpOrder[size_t(st) % arpOrder.size()]; for (auto& h : arpNotes) if ((note - h.note) % 12 == 0) vel = h.vel; emit(note, vel); }
      ++arpStep; arpNext += dur; }
  for (size_t i = 0; i < arpOffs.size();) if (arpOffs[i].at <= beat + 1e-9) { playOff(0, arpOffs[i].note, 0); arpOffs.erase(arpOffs.begin() + long(i)); } else ++i;
  for (size_t i = 0; i < arpOns.size();) if (arpOns[i].at < end) { auto o = arpOns[i]; arpOns.erase(arpOns.begin() + long(i)); for (size_t j = 0; j < arpOffs.size();) if (arpOffs[j].note == o.note) { playOff(0, o.note, 0); arpOffs.erase(arpOffs.begin() + long(j)); } else ++j; playOn(0, o.note, o.vel); arpOffs.push_back({o.note, o.off}); } else ++i;
}
void Engine::process(float* outL, float* outR, int n, const Transport& t) {
  tp = t; if (t.playing) beat = t.beat; snapshot(); int done = 0; uint32_t mask = 0; float pkL = 0, pkR = 0;
  while (done < n) { int m = std::min(kCtl, n - done), om = m * os; float dt = float(m / sr); double beats = dt * tempo() / 60.0; std::fill(bufL.begin(), bufL.end(), 0.f); std::fill(bufR.begin(), bufR.end(), 0.f);
    arpTick(beats); vibPh += dt * (base[P(VibBpm)] > .5f ? float(tempo() / 60 / std::max(.01, syncBeats(int(base[P(VibRate_B)])))) : base[P(VibRate)]); if (vibPh >= 1) { vibPh -= float(int(vibPh)); vibHold = rng.bi(); }
    for (int l = 0; l < 5; ++l) if (int(base[lfoP(l, OKTA_LF(LfoTrigSync))]) != 0) { lfoTick(glfo[l], base, l, dt, 0, true); if (glfo[l].wrapped) for (auto& v : voice) if (v.on) trigEnvs(v, 2 + l); }
    int act = 0; mask = 0; Voice* last = nullptr; for (int i = 0; i < kVoices; ++i) if (voice[i].on) { renderVoice(voice[i], i, bufL.data(), bufR.data(), om, dt); ++act; mask |= 1u << i; if (!last || voice[i].age > last->age) last = &voice[i]; } activeVoices.store(act, std::memory_order_relaxed);
    float mm[8] = {}; if (last) for (auto& r : routes) if (r.t[0] >= P(HomeValue) && r.t[0] < P(HomeValue) + 8) mm[r.t[0] - P(HomeValue)] += (r.src >= S_CC0 ? cc[r.src - S_CC0] : last->src[r.src]) * r.amt; bool mc = false; for (int i = 0; i < 8; ++i) if (std::abs(mm[i] - macroMod[i]) > .01f) { macroMod[i] = mm[i]; mc = true; } if (mc) snapshot();
    const float* p = last ? last->p : base; float* L = outL + done; float* R = outR + done;
    if (os == 1) for (int i = 0; i < m; ++i) { L[i] = bufL[size_t(i)]; R[i] = bufR[size_t(i)]; } else for (int i = 0; i < m; ++i) { for (int k = 0; k < 2; ++k) { hp = (hp + 1) & 63; hL[size_t(hp)] = bufL[size_t(2 * i + k)]; hR[size_t(hp)] = bufR[size_t(2 * i + k)]; } float a = 0, b = 0; for (int k = 0; k < 47; ++k) { a += fir[size_t(k)] * hL[size_t((hp - k) & 63)]; b += fir[size_t(k)] * hR[size_t((hp - k) & 63)]; } L[i] = a; R[i] = b; }
    double bi = beats / m; preFx.process(L, R, m, int(base[P(PrFx1Typ)]), p + P(PrFx1Param1), p[P(PrFx1DW)] / 100, base[P(PrFxSideChain)] > .5f, beat, bi);
    float dly = base[P(DlyBPMSync)] > .5f ? std::min(3000.f, float(syncBeats(int(base[P(DlyTime_B)])) * 60000 / tempo())) : p[P(DlyTime)]; delay.process(L, R, m, int(base[P(DlyType)]), dly, p[P(DlyFeedBack)], p[P(DlyLoDmp)], p[P(DlyHiDmp)], p[P(DlyDW)] / 100);
    reverb.process(L, R, m, int(base[P(RvbType)]), p[P(RvbTime)], base[P(RvbPreDly)], p[P(RvbTone)], p[P(RvbHiDmp)], p[P(RvbLoDmp)], p[P(RvbDW)] / 100);
    postFx.process(L, R, m, int(base[P(PostFxTyp)]), p + P(PostFxParam1), p[P(PostFxDw)] / 100, base[P(PostFxSideChain)] > .5f, beat, bi);
    float pg = base[P(VCA_PatchLevel)] / 64.f * base[kMaster] / 100.f; bool lim = base[kLimiter] > .5f; float rel = 1 - std::exp(-1.f / (.12f * float(sr)));
    for (int i = 0; i < m; ++i) { float a = L[i] * pg, b = R[i] * pg; if (lim) { float q = std::max(std::abs(a), std::abs(b)) / .97f; if (q > limEnv) limEnv = q; else limEnv += (q - limEnv) * rel; if (limEnv > 1) { a /= limEnv; b /= limEnv; } } if (!std::isfinite(a) || !std::isfinite(b)) { a = b = 0; limEnv = 0; allNotesOff(true); } L[i] = a; R[i] = b; pkL = std::max(pkL, std::abs(a)); pkR = std::max(pkR, std::abs(b));
      float mono = .5f * (a + b); if (!scopeRun && scopeLast <= 0 && mono > 0) { scopeRun = true; scopeIx = 0; } if (!scopeRun && ++scopeSkip > int(sr / 15)) { scopeRun = true; scopeIx = 0; } if (scopeRun) { scopeSkip = 0; if ((i + done) % 2 == 0) { scope[size_t(scopeIx)].store(mono, std::memory_order_relaxed); if (++scopeIx >= 512) { scopeRun = false; } } } scopeLast = mono; }
    beat += beats; done += m; }
  { Voice* nv = nullptr; for (auto& v : voice) if (v.on && (!nv || v.age > nv->age)) nv = &v;
    for (int o = 0; o < 8; ++o) oscLevel[size_t(o)].store(nv ? nv->sq[o] * std::min(1.f, 4 * nv->vcaLast) : 0.f, std::memory_order_relaxed);
    for (int i = 0; i < 5; ++i) { envLevel[size_t(i)].store(nv ? nv->src[S_Env1 + i] : 0.f, std::memory_order_relaxed); lfoValue[size_t(i)].store(nv ? nv->src[S_Lfo1 + i] : 0.f, std::memory_order_relaxed); } }
  voiceMask.store(mask); auto up = [](std::atomic<float>& a, float x) { a.store(std::max(x, a.load() * .85f)); }; up(peakL, pkL); up(peakR, pkR);
}
}
