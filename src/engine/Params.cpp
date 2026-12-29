#include "Params.h"
#include "Algorithms.h"
#include "Scales.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
namespace okta {
using SV = std::vector<std::string>;
static const std::pair<const char*, int> kGroups[] = {{"Glimmer",4},{"Raspel",11},{"Linse",7},{"Kante",3},{"Faser",6},{"Block",5},{"Tropfen",5},{"Nadel",4},{"Bogen",6},{"Splitter",3},{"Rampe",7},{"Welle",8},{"Keil",4},{"Hohl",3},{"Schalter",11},{"Pulsbreite",21},{"Bewegung",19},{"Impuls",6},{"Weite",8},{"Saite",5},{"Kurve",4},{"Zacken",6},{"Spektrum",7},{"Teilton",7},{"Glocke",5},{"Spule",3},{"Stachel",9},{"Turm",5},{"Kuppel",8},{"Glas",7},{"Doppel",2},{"Rohr",3},{"Schilf",3},{"Korn",3},{"Stimme",6},{"Strom",5},{"Strahl",8},{"Ventil",6},{"Zweiklang",6},{"Blase",4},{"Lied",7},{"Haufen",8},{"Metall",5},{"Orgel",8},{"Nerv",7},{"Transfer",7},{"Resonanz",4},{"Ruhe",4},{"Wurzel",15}};
const SV& waveNames() {
  static const SV s = [] { SV r{"Sine","Triangle","TriSaw","Saw","Square"};
    for (auto& g : kGroups) for (int i = 1; i <= g.second; ++i) r.push_back(std::string(g.first) + " " + std::to_string(i));
    return r; }();
  return s;
}
const SV& listOf(const char* key) {
  static const std::map<std::string, SV> m = [] {
    std::map<std::string, SV> m;
    m["mode"] = {"Phase Mod","Freq Mod","PW Mod","Osc Sync","PD Square","PD Saw","PD Saw Pulse"};
    m["pitchmode"] = {"Semitone","Ratio","Frequency"};
    m["onoff"] = {"Off","On"};
    m["speed"] = {"Fast","Slow"};
    m["lfospeed"] = {"Slow","Fast"};
    m["trig"] = {"Off","Note On","LFO 1","LFO 2","LFO 3","LFO 4","LFO 5","Rbn On","Rbn Release","SusPed On","Mod In 1","Mod In 2"};
    m["stage"] = {"Delay > Attack","Delay > Hold","Delay > Decay"};
    m["envsrc"] = {"Self","Env 1","Env 2","Env 3"};
    m["lfowave"] = {"Sine","Triangle","Saw Up","Saw Down","Square","Pulse 27%","Pulse 13%","S&H","Noise","Random","Step"};
    m["lfotrig"] = {"Poly","Single","Off"};
    m["oneshot"] = {"Off","On","Step"};
    m["dfilter"] = {"LP-BP-HP","LP-Notch-HP","HP Biss 12","HP 3-Pol","HP State 12","BP 3-Pol","BP State 12","LP Kaskade 12","LP Kaskade 24","LP Warm 12","LP Warm 24","LP Gate","LP Biss 12","LP 3-Pol","LP State 12","LP 1-Pol","LP 8-Pol","Vokal"};
    m["drivepos"] = {"Pre","Post"};
    m["vowel"] = {"AEIOU","AIUEO","AUIOE","AOUIE","IOUAE","UEOAI","IOEAU","UIEAO"};
    m["fx"] = {"Bypass","Chorus","Flanger","Rotary","Phaser","Lo-Fi","Tremolo","EQ","Compressor","Distort"};
    m["delay"] = {"Basic Mono","Basic Stereo","Pan Delay","LRC Delay","Reverse"};
    m["reverb"] = {"Hall","Plate","Room","Cloud"};
    m["poly"] = {"Poly Rotate","Poly Reassign","Mono","Mono Lo","Mono Hi","Unison","Unison Lo","Unison Hi","Unison Poly"};
    m["panner"] = {"Alter Loop","Alter LoopMir","Alter","Alter Mir","Alter Rev","Alter RevMir","Rotate Loop","Rotate LoopMir","Rotate","Rotate Mir","Sides","Sides Mir","Sides Rev","Sides RevMir","Random","Mod Only"};
    m["pannermode"] = {"Sequential","Reset"};
    m["bits"] = {"Off","16 bit","14 bit","12 bit","11 bit","10 bit","9 bit","8 bit","7 bit","6 bit","5 bit","4 bit"};
    m["vibwave"] = {"Sine","Triangle","Square","S&H","Noise"};
    m["glide"] = {"Off","Glide","Glissando"};
    m["stereotype"] = {"Carrier Only","Mod Only","Both"};
    m["pedal"] = {"Sustain","Sosten","Mod Only"};
    m["key"] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    m["algomode"] = {"Single","Morph","Custom"};
    m["sync"] = {"0","1/64T","1/64","1/32T","1/64Dot","1/32","1/16T","1/32Dot","1/16","1/8T","1/16Dot","1/8","1/4T","1/8Dot","1/4","1/2T","1/4Dot","1/2","1/1T","1/2Dot","1/1","1/1Dot","8'","12'","16'","24'","32'","48'","64'","96'","128'","192'","272'"};
    m["arpdiv"] = {"64'","32'","24'","16'","12'","8'","1/1","1/2","1/4","1/8","1/16","1/32","1/1T","1/2T","1/4T","1/8T","1/16T","1/32T"};
    m["arpoct"] = {"Up","Dn","UpDn","Alt","Alt2","Random"};
    m["arpmode"] = {"Up","Down","Up/Dn","Up&Dn","Order","RandOnce","Random","Chord","Phrase"};
    m["loop"] = [] { SV r{"Off"}; for (int i = 2; i <= 50; ++i) r.push_back(std::to_string(i)); r.push_back("Infinite"); return r; }();
    m["quant"] = [] { SV r{"Off"}; for (int i = 32; i >= 2; --i) r.push_back(std::to_string(i)); return r; }();
    m["algo"] = [] { SV r; for (int i = 1; i <= kNumAlgos; ++i) { char b[8]; snprintf(b, 8, "%03d", i); r.push_back(b); } return r; }();
    m["algoslot"] = [] { SV r{"Off","Silence"}; for (int i = 1; i <= kNumAlgos; ++i) { char b[8]; snprintf(b, 8, "%03d", i); r.push_back(b); } return r; }();
    m["scale"] = [] { SV r; for (auto& s : kScales) r.push_back(s.name); return r; }();
    m["fxpreset"] = {"1","2","3"};
    return m; }();
  return m.at(key);
}
double syncBeats(int i) {
  static const double b[] = {0,1/24.,1/16.,1/12.,3/32.,1/8.,1/6.,3/16.,1/4.,1/3.,3/8.,1/2.,2/3.,3/4.,1,4/3.,1.5,2,8/3.,3,4,6,8,12,16,24,32,48,64,96,128,192,272};
  return b[std::clamp(i, 0, 32)];
}
double arpBeats(int i) {
  static const double b[] = {64,32,24,16,12,8,4,2,1,.5,.25,.125,8/3.,4/3.,2/3.,1/3.,1/6.,1/12.};
  return b[std::clamp(i, 0, 17)];
}
double envTimeMs(double u, double maxMs) {
  if (u <= 0) return 0;
  if (u < 10) return u;
  double k = std::floor(u / 10), f = u / 10 - k;
  return std::min(maxMs, 10.0 * std::pow(2.0, k - 1) * (1 + f));
}
static std::vector<ParamDef> build() {
  std::vector<ParamDef> d;
  auto add = [&](int ix, std::string id, std::string name, Unit u, float mn, float mx, float df, const char* list = nullptr, bool a = true, float rm = 1) {
    ParamDef p; p.index = ix; p.id = std::move(id); p.name = std::move(name); p.unit = u; p.min = mn; p.max = mx; p.def = df; p.automatable = a;
    if (u == Unit::U128 || u == Unit::Bi64 || u == Unit::Bi128) rm = 0;
    p.rawMul = rm;
    if (list) { p.choices = &listOf(list); p.max = float(p.choices->size() - 1); }
    if (u == Unit::Toggle) { p.choices = &listOf("onoff"); p.max = 1; }
    d.push_back(std::move(p)); };
  auto lv = [&](int ix, std::string id, std::string n, float df, bool a = true) { add(ix, id, n, Unit::U128, 0, 128, df, nullptr, a); };
  auto bi = [&](int ix, std::string id, std::string n, float df = 0, bool a = true) { add(ix, id, n, Unit::Bi64, -64, 64, df, nullptr, a); };
  auto ch = [&](int ix, std::string id, std::string n, const char* l, float df = 0, bool a = false) { add(ix, id, n, Unit::Choice, 0, 0, df, l, a); };
  auto tg = [&](int ix, std::string id, std::string n, float df = 0, bool a = false) { add(ix, id, n, Unit::Toggle, 0, 1, df, nullptr, a); };
  auto tm = [&](int ix, std::string id, std::string n, float mx, float df = 0) { add(ix, id, n, Unit::EnvTime, 0, mx, df); };
  for (int o = 0; o < 8; ++o) {
    auto p = "o" + std::to_string(o + 1) + "."; auto N = "Osc " + std::to_string(o + 1) + " ";
    auto I = [&](int f) { return opP(o, f); };
    ch(I(OKTA_OP(Mode)), p + "mode", N + "Mode", "mode");
    add(I(OKTA_OP(Waveform)), p + "wave", N + "Wave", Unit::Choice, 0, 322, 0); d.back().choices = &waveNames(); d.back().max = 322;
    tg(I(OKTA_OP(WaveformInvert)), p + "inv", N + "Invert");
    ch(I(OKTA_OP(Pitch)), p + "pmode", N + "Pitch Mode", "pitchmode");
    add(I(OKTA_OP(Semi)), p + "semi", N + "Semitone", Unit::Int, -36, 36, 0);
    add(I(OKTA_OP(Cent)), p + "cent", N + "Cent", Unit::Cent, -50, 50, 0);
    add(I(OKTA_OP(Ratio)), p + "ratio", N + "Ratio", Unit::Ratio, .25f, 64, 1, nullptr, true, 100);
    add(I(OKTA_OP(Fine)), p + "fine", N + "Fine", Unit::Pct, -50, 100, 0, nullptr, true, 100);
    add(I(OKTA_OP(Freq)), p + "freq", N + "Frequency", Unit::Hz, 0, 10000, 440);
    lv(I(OKTA_OP(initLvl)), p + "lvl", N + "Init Level", o == 0 ? 128.f : 0.f);
    add(I(OKTA_OP(EnvLevel)), p + "elvl", N + "Env Level", Unit::Bi128, -128, 128, 0);
    add(I(OKTA_OP(Feedback)), p + "fb", N + "Feedback", Unit::Pct, 0, 100, 0, nullptr, true, 0);
    add(I(OKTA_OP(Keytrack)), p + "key", N + "Keytrack", Unit::BiPct, -200, 200, 100);
    add(I(OKTA_OP(Phase)), p + "phase", N + "Phase", Unit::Deg, 0, 360, 0);
    bi(I(OKTA_OP(Pan)), p + "pan", N + "Pan");
    bi(kOscVel + o, p + "vel", N + "Vel > Level"); bi(I(OKTA_OP(PolyAtAmt)), p + "at", N + "PolyAT > Level");
    tg(I(OKTA_OP(DirectOut)), p + "out", N + "Direct Out", o == 0); tg(I(OKTA_OP(Solo)), p + "solo", N + "Solo"); tg(I(OKTA_OP(Mute)), p + "mute", N + "Mute");
    ch(I(OKTA_OP(EnvSrc)), p + "esrc", N + "Env Source", "envsrc");
    tm(I(OKTA_OP(EnvDelay)), p + "del", N + "Delay", 126); tm(I(OKTA_OP(EnvAttack)), p + "a", N + "Attack", 128);
    tm(I(OKTA_OP(EnvHold)), p + "h", N + "Hold", 128); tm(I(OKTA_OP(EnvDecay)), p + "d", N + "Decay", 135, 60);
    lv(I(OKTA_OP(EnvSustain)), p + "s", N + "Sustain", 128); tm(I(OKTA_OP(EnvRelease)), p + "r", N + "Release", 135, 40);
    bi(I(OKTA_OP(EnvAtCrv)), p + "ac", N + "Atk Curve"); bi(I(OKTA_OP(EnvDcCrv)), p + "dc", N + "Dec Curve", 32); bi(I(OKTA_OP(EnvRlCrv)), p + "rc", N + "Rel Curve", 32);
    ch(I(OKTA_OP(EnvSpdMode)), p + "spd", N + "Env Speed", "speed"); tg(I(OKTA_OP(EnvBpm)), p + "bpm", N + "Env BPM");
    ch(I(OKTA_OP(EnvDelay_B)), p + "delb", N + "Delay Sync", "sync"); ch(I(OKTA_OP(EnvAttack_B)), p + "ab", N + "Attack Sync", "sync"); ch(I(OKTA_OP(EnvHold_B)), p + "hb", N + "Hold Sync", "sync"); ch(I(OKTA_OP(EnvDecay_B)), p + "db", N + "Decay Sync", "sync", 14); ch(I(OKTA_OP(EnvRelease_B)), p + "rb", N + "Release Sync", "sync", 11);
    ch(I(OKTA_OP(EnvQuan)), p + "q", N + "Env Quantize", "quant"); tg(I(OKTA_OP(Legato)), p + "leg", N + "Env Legato"); tg(I(OKTA_OP(Reset)), p + "rst", N + "Env Reset", 1); tg(I(OKTA_OP(Freerun)), p + "free", N + "Env Freerun");
    ch(I(OKTA_OP(EnvLoop)), p + "loop", N + "Env Loop", "loop"); ch(I(OKTA_OP(StageLoop)), p + "stage", N + "Stage Loop", "stage", 2);
    bi(I(OKTA_OP(VeloCurve)), p + "vcrv", N + "Vel Curve"); bi(I(OKTA_OP(VeloAmt)), p + "vamt", N + "Vel > Env");
    for (int t = 0; t < 4; ++t) ch(I(OKTA_OP(Trigger1) + t), p + "trg" + std::to_string(t + 1), N + "Trig Src " + std::to_string(t + 1), "trig", t == 0);
    add(I(OKTA_OP(Breakpoint)), p + "bp", N + "Breakpoint", Unit::Int, 0, 127, 60, nullptr, false);
    add(I(OKTA_OP(LowerScale)), p + "lsc", N + "Lower Depth", Unit::Pct, 0, 100, 100, nullptr, false); add(I(OKTA_OP(UpperScale)), p + "usc", N + "Upper Depth", Unit::Pct, 0, 100, 100, nullptr, false);
    bi(I(OKTA_OP(LowerCurve)), p + "lcv", N + "Lower Curve", 0, false); bi(I(OKTA_OP(UpperCurve)), p + "ucv", N + "Upper Curve", 0, false);
  }
  for (int e = 0; e < 5; ++e) {
    auto p = "e" + std::to_string(e + 1) + "."; auto N = "Env " + std::to_string(e + 1) + " ";
    auto I = [&](int f) { return envP(e, f); };
    tm(I(OKTA_EN(EnvDelay)), p + "del", N + "Delay", 126); tm(I(OKTA_EN(EnvAttack)), p + "a", N + "Attack", 128); tm(I(OKTA_EN(EnvHold)), p + "h", N + "Hold", 128); tm(I(OKTA_EN(EnvDecay)), p + "d", N + "Decay", 135, 60);
    lv(I(OKTA_EN(EnvSustain)), p + "s", N + "Sustain", e == 2 ? 128.f : 0.f); tm(I(OKTA_EN(EnvRelease)), p + "r", N + "Release", 135, 40);
    lv(I(OKTA_EN(EnvLevel)), p + "lvl", N + "Level", 128);
    bi(I(OKTA_EN(EnvAttCrv)), p + "ac", N + "Atk Curve"); bi(I(OKTA_EN(EnvDecayCrv)), p + "dc", N + "Dec Curve", 32); bi(I(OKTA_EN(EnvRlsCrv)), p + "rc", N + "Rel Curve", 32);
    ch(I(OKTA_EN(EnvSpdmode)), p + "spd", N + "Speed", "speed"); tg(I(OKTA_EN(EnvBpmSync)), p + "bpm", N + "BPM Sync");
    ch(I(OKTA_EN(EnvDelay_B)), p + "delb", N + "Delay Sync", "sync"); ch(I(OKTA_EN(EnvAttack_B)), p + "ab", N + "Attack Sync", "sync"); ch(I(OKTA_EN(EnvHold_B)), p + "hb", N + "Hold Sync", "sync"); ch(I(OKTA_EN(EnvDecay_B)), p + "db", N + "Decay Sync", "sync", 14); ch(I(OKTA_EN(EnvRelease_B)), p + "rb", N + "Release Sync", "sync", 11);
    ch(I(OKTA_EN(EnvQuantize)), p + "q", N + "Quantize", "quant"); tg(I(OKTA_EN(EnvLegato)), p + "leg", N + "Legato"); tg(I(OKTA_EN(EnvReset)), p + "rst", N + "Reset", 1); tg(I(OKTA_EN(EnvFreeRun)), p + "free", N + "Freerun");
    ch(I(OKTA_EN(EnvRepeat)), p + "loop", N + "Env Loop", "loop"); ch(I(OKTA_EN(EnvStageloop)), p + "stage", N + "Stage Loop", "stage", 2);
    bi(I(OKTA_EN(EnvVeloCurve)), p + "vcrv", N + "Vel Curve"); bi(I(OKTA_EN(EnvVeloAmt)), p + "vamt", N + "Vel > Env");
    for (int t = 0; t < 4; ++t) ch(I(OKTA_EN(EnvTrigSrc1) + t), p + "trg" + std::to_string(t + 1), N + "Trig Src " + std::to_string(t + 1), "trig", t == 0);
  }
  for (int l = 0; l < 5; ++l) {
    auto p = "l" + std::to_string(l + 1) + "."; auto N = "LFO " + std::to_string(l + 1) + " ";
    auto I = [&](int f) { return lfoP(l, f); };
    ch(I(OKTA_LF(LfoWave)), p + "wave", N + "Wave", "lfowave", 0, true); add(I(OKTA_LF(LfoRate)), p + "rate", N + "Rate", Unit::LfoRate, 0, 128, 64, nullptr, true, 0);
    lv(I(OKTA_LF(LfoLevel)), p + "lvl", N + "Level", 128); ch(I(OKTA_LF(LfoTrigSync)), p + "trig", N + "Trig Sync", "lfotrig");
    ch(I(OKTA_LF(LfoSpdmode)), p + "spd", N + "Speed", "lfospeed"); tm(I(OKTA_LF(LfoDelay)), p + "del", N + "Delay", 126); tm(I(OKTA_LF(LfoFadeIn)), p + "fade", N + "Fade In", 128);
    ch(I(OKTA_LF(LfoQuan)), p + "q", N + "Quantize", "quant"); tg(I(OKTA_LF(LfoBPMSync)), p + "bpm", N + "BPM Sync");
    ch(I(OKTA_LF(LfoRate_B)), p + "rateb", N + "Rate Sync", "sync", 14); ch(I(OKTA_LF(LfoDelay_B)), p + "delb", N + "Delay Sync", "sync"); ch(I(OKTA_LF(LfoFadeIn_B)), p + "fadeb", N + "Fade Sync", "sync");
    add(I(OKTA_LF(LfoPhase)), p + "phase", N + "Phase", Unit::Deg, 0, 360, 0); add(I(OKTA_LF(LfoPhaseStagger)), p + "stag", N + "Stagger", Unit::Deg, 0, 360, 0);
    add(I(OKTA_LF(LfoSteps)), p + "steps", N + "Steps", Unit::Int, 2, 64, 8); add(I(OKTA_LF(LfoSmooth)), p + "smooth", N + "Smooth", Unit::Int, 0, 127, 0);
    ch(I(OKTA_LF(LfoOneShot)), p + "one", N + "One-Shot", "oneshot"); tg(I(OKTA_LF(LfoSemiLock)), p + "semi", N + "Semi Lock");
    for (int s = 0; s < 64; ++s) bi(I(OKTA_LF(LfoStep) + s), p + "st" + std::to_string(s + 1), N + "Step " + std::to_string(s + 1), 0, false);
  }
  ch(OKTA_IX(AlgoMode), "algomode", "Algo Mode", "algomode"); ch(OKTA_IX(AlgoSelect), "algo", "Algorithm", "algo", 0, true);
  add(OKTA_IX(AlgoMorph), "algomorph", "Algo Morph", Unit::Ratio, 1, 8, 1, nullptr, true, 100);
  for (int i = 0; i < 8; ++i) ch(OKTA_IX(AlgoListAlgo1) + i, "slot" + std::to_string(i + 1), "Algo Slot " + std::to_string(i + 1), "algoslot", i == 0 ? 2.f : 0.f);
  for (int i = 0; i < 64; ++i) add(OKTA_IX(AlgoUserData) + i, "c" + std::to_string(i / 8 + 1) + std::to_string(i % 8 + 1), "Osc " + std::to_string(i / 8 + 1) + " > Osc " + std::to_string(i % 8 + 1), Unit::Toggle, 0, 1, 0, nullptr, false);
  ch(OKTA_IX(Flt1Type), "df.type", "D Filter Type", "dfilter", 8); lv(OKTA_IX(Flt1Morph), "df.morph", "D Morph", 0); lv(OKTA_IX(Flt1Drive), "df.drive", "D Drive", 0);
  lv(OKTA_IX(Flt1Cutoff), "df.cut", "D Cutoff", 128); lv(OKTA_IX(Flt1Res), "df.res", "D Resonance", 0); bi(OKTA_IX(Flt1Env1Amt), "df.env", "D Env 1 Amt"); bi(OKTA_IX(Flt1Velocity), "df.vel", "D Vel > Env");
  bi(OKTA_IX(Flt1LFO1Amt), "df.lfo", "D LFO 1 Amt"); add(OKTA_IX(Flt1KeyTrk), "df.key", "D Keytrack", Unit::BiPct, -200, 200, 0); bi(OKTA_IX(Flt1PolyAt), "df.at", "D PolyAT");
  ch(OKTA_IX(Flt1DrivePos), "df.pos", "D Drive Pos", "drivepos"); ch(OKTA_IX(Flt1VowelOrder), "df.vow", "Vowel Order", "vowel"); lv(OKTA_IX(Flt1OutputLvl), "df.lvl", "D Filter Level", 64);
  lv(OKTA_IX(Flt2Drive), "af.drive", "A Pre-Drive", 16); lv(OKTA_IX(Flt2Cutoff), "af.cut", "A Cutoff", 128); lv(OKTA_IX(Flt2Res), "af.res", "A Resonance", 0); bi(OKTA_IX(Flt2Env2Amt), "af.env", "A Env 2 Amt"); bi(OKTA_IX(Flt2Velocity), "af.vel", "A Vel > Env");
  bi(OKTA_IX(Flt2LFO2Amt), "af.lfo", "A LFO 2 Amt"); add(OKTA_IX(Flt2KeyTrk), "af.key", "A Keytrack", Unit::BiPct, -200, 200, 100); bi(OKTA_IX(Flt2PolyAt), "af.at", "A PolyAT");
  lv(OKTA_IX(VCA_OscLevel), "vca.osc", "OSCs Level", 128); lv(OKTA_IX(VCA_Level), "vca.lvl", "VCA Level", 100); bi(OKTA_IX(VCA_Velocity), "vca.vel", "VCA Vel > Env", 0); bi(OKTA_IX(VCA_PolyAt), "vca.at", "VCA PolyAT"); bi(OKTA_IX(VCA_Lfo3Amt), "vca.lfo", "VCA LFO 3 Amt"); lv(OKTA_IX(VCA_InitLevel), "vca.init", "VCA Init Level", 0); lv(OKTA_IX(VCA_PatchLevel), "vca.patch", "Patch Level", 64);
  auto fx = [&](std::string p, std::string N, int typ, int pre, int p1, int sc, int dw) {
    ch(typ, p + "type", N + " Type", "fx"); ch(pre, p + "pre", N + " Preset", "fxpreset");
    for (int i = 0; i < 5; ++i) add(p1 + i, p + std::to_string(i + 1), N + " Param " + std::to_string(i + 1), Unit::Generic, 0, 128, 64, nullptr, true, 0);
    add(sc, p + "side", N + " Sidechain", Unit::Toggle, 0, 1, 0, nullptr, false); add(dw, p + "dw", N + " Dry/Wet", Unit::Pct, 0, 100, 50, nullptr, true, 0); };
  fx("pre.", "Pre-FX", OKTA_IX(PrFx1Typ), OKTA_IX(PrFx1PrFx), OKTA_IX(PrFx1Param1), OKTA_IX(PrFxSideChain), OKTA_IX(PrFx1DW));
  fx("post.", "Post-FX", OKTA_IX(PostFxTyp), OKTA_IX(PostFxPostFx), OKTA_IX(PostFxParam1), OKTA_IX(PostFxSideChain), OKTA_IX(PostFxDw));
  ch(OKTA_IX(DlyType), "dly.type", "Delay Type", "delay"); tg(OKTA_IX(DlyBPMSync), "dly.bpm", "Delay BPM Sync", 1); add(OKTA_IX(DlyTime), "dly.time", "Delay Time", Unit::Int, 1, 3000, 375); ch(OKTA_IX(DlyTime_B), "dly.timeb", "Delay Sync Time", "sync", 13);
  lv(OKTA_IX(DlyFeedBack), "dly.fb", "Delay Feedback", 48); bi(OKTA_IX(DlyLoDmp), "dly.tone", "Delay Wet Tone"); lv(OKTA_IX(DlyHiDmp), "dly.damp", "Delay Fb Tone", 90); add(OKTA_IX(DlyDW), "dly.dw", "Delay Dry/Wet", Unit::Pct, 0, 100, 0, nullptr, true, 0);
  ch(OKTA_IX(RvbType), "rev.type", "Reverb Type", "reverb"); lv(OKTA_IX(RvbTime), "rev.time", "Reverb Time", 50); bi(OKTA_IX(RvbTone), "rev.tone", "Reverb Tone"); lv(OKTA_IX(RvbHiDmp), "rev.hi", "Reverb Hi Damp", 40); lv(OKTA_IX(RvbLoDmp), "rev.lo", "Reverb Lo Damp", 10); add(OKTA_IX(RvbPreDly), "rev.pre", "Reverb Pre-Delay", Unit::Int, 1, 250, 12); add(OKTA_IX(RvbDW), "rev.dw", "Reverb Dry/Wet", Unit::Pct, 0, 100, 0, nullptr, true, 0);
  ch(OKTA_IX(Polymode), "poly", "Polyphony", "poly"); add(OKTA_IX(VoiceLimit), "limit", "Voice Limit", Unit::Int, 1, 16, 16, nullptr, false); add(OKTA_IX(Density), "density", "Density", Unit::Int, 1, 16, 4, nullptr, false); add(OKTA_IX(Detune), "detune", "Unison Detune", Unit::Int, 0, 127, 20);
  add(OKTA_IX(AnalogFeel), "analog", "Analog Feel", Unit::Int, 0, 127, 0); tg(OKTA_IX(RandomPhase), "rndph", "Random Phase"); ch(OKTA_IX(StMode), "panner", "Panner", "panner"); add(OKTA_IX(StWidth), "width", "Panner Width", Unit::Int, 0, 127, 0); ch(OKTA_IX(PannerMode), "panmode", "Panner Mode", "pannermode");
  add(OKTA_IX(Pitchbend), "bend", "Pitch Bend", Unit::Int, 0, 24, 2); tg(OKTA_IX(VintageMode), "vintage", "Vintage Digital"); ch(OKTA_IX(BitDepth), "bits", "Bit Depth", "bits");
  add(OKTA_IX(VibAmt), "vib.amt", "Vibrato Amount", Unit::Ratio, 0, 12, .5f, nullptr, true, 10); add(OKTA_IX(VibRate), "vib.rate", "Vibrato Rate", Unit::Ratio, .3f, 10, 5.5f, nullptr, true, 100); tg(OKTA_IX(VibBpm), "vib.bpm", "Vibrato BPM"); ch(OKTA_IX(VibRate_B), "vib.rateb", "Vibrato Sync", "sync", 11); ch(OKTA_IX(VibWave), "vib.wave", "Vibrato Wave", "vibwave");
  ch(OKTA_IX(Glide), "glide", "Glide", "glide", 0, true); add(OKTA_IX(GlideTime), "gltime", "Glide Time", Unit::Int, 0, 127, 50); bi(OKTA_IX(GlideCurv), "glcrv", "Glide Curve"); tg(OKTA_IX(GlideLegato), "glleg", "Glide Legato");
  tg(OKTA_IX(OscStereo), "stereo", "Osc Stereo"); ch(OKTA_IX(OscStereoType), "stype", "Osc Pan", "stereotype"); add(OKTA_IX(LRDetune), "lrdet", "Carrier Detune", Unit::Cent, -20, 20, 5);
  ch(OKTA_IX(ScaleKey), "key", "Key Lock", "key"); ch(OKTA_IX(Scale), "scale", "Scale", "scale"); ch(OKTA_IX(SusPedal), "pedal", "Sustain Pedal", "pedal"); tg(OKTA_IX(Snap), "snap", "Snap");
  for (int i = 0; i < 16; ++i) add(OKTA_IX(VoiceMod) + i, "vm" + std::to_string(i + 1), "Voice " + std::to_string(i + 1) + " Mod", Unit::Bi128, -128, 128, 0, nullptr, false);
  add(OKTA_IX(ArpTempo), "tempo", "Tempo", Unit::Ratio, 30, 240, 120, nullptr, false, 10); ch(OKTA_IX(ArpRate), "arp.div", "Arp Division", "arpdiv", 10); add(OKTA_IX(ArpSwing), "arp.swing", "Arp Swing", Unit::Pct, 25, 75, 50); add(OKTA_IX(ArpGate), "arp.gate", "Arp Gate", Unit::Pct, 5, 150, 60);
  ch(OKTA_IX(ArpOctMode), "arp.oct", "Arp Octave Mode", "arpoct"); add(OKTA_IX(ArpRange), "arp.range", "Arp Octaves", Unit::Int, 1, 6, 1); ch(OKTA_IX(ArpMode), "arp.mode", "Arp Mode", "arpmode"); add(OKTA_IX(ArpLength), "arp.len", "Arp Length (0 = Default)", Unit::Int, 0, 32, 0);
  add(OKTA_IX(ArpRatchet), "arp.rat", "Arp Ratchet", Unit::Int, 0, 127, 0); add(OKTA_IX(ArpChance), "arp.chance", "Arp Chance", Unit::Pct, 0, 100, 0); add(OKTA_IX(ArpStpOffst), "arp.off", "Arp Step Offset", Unit::Int, -64, 64, 0); tg(OKTA_IX(ArpLatchToggle), "arp.latch", "Arp Latch"); tg(kArpOn, "arp.on", "Arp On", 0, true);
  for (int i = 0; i < 32; ++i) { auto n = std::to_string(i + 1);
    add(OKTA_IX(Mod_Source_Num) + i, "m" + n + ".src", "Mod " + n + " Source", Unit::Choice, 0, float(S_Count - 1), 0, nullptr, false); d.back().choices = &modSources();
    add(OKTA_IX(Mod_Target_Num) + i, "m" + n + ".dst", "Mod " + n + " Dest", Unit::Choice, 0, 0, 0, nullptr, false); 
    add(OKTA_IX(Mod_Depth) + i, "m" + n + ".amt", "Mod " + n + " Depth", Unit::Bi128, -128, 128, 0); }
  for (int i = 0; i < 64; ++i) { auto n = std::to_string(i / 8 + 1) + std::to_string(i % 8 + 1);
    add(OKTA_IX(Macro_Target_Num) + i, "x" + n + ".dst", "Macro " + n + " Dest", Unit::Choice, 0, 0, 0, nullptr, false);
    add(OKTA_IX(Macro_Depth) + i, "x" + n + ".amt", "Macro " + n + " Depth", Unit::Bi128, -128, 128, 0, nullptr, false);
    add(OKTA_IX(Macro_Direct_Value) + i, "x" + n + ".btn", "Macro " + n + " Button", Unit::Bi128, -128, 128, 0, nullptr, false); }
  for (int i = 0; i < 8; ++i) { auto n = std::to_string(i + 1); lv(OKTA_IX(HomeValue) + i, "macro" + n, "Macro " + n, 0); tg(OKTA_IX(MacroBtnState) + i, "mbtn" + n, "Macro " + n + " Button", 0, true); }
  lv(kMaster, "master", "Master Volume", 100); tg(kLimiter, "limiter", "Limiter", 1, true);
  return d;
}
const std::vector<ParamDef>& paramDefs() { static const auto d = build(); return d; }
const ParamDef* paramDef(int i) {
  static const auto t = [] { std::vector<const ParamDef*> t(kNumParams, nullptr); for (auto& p : paramDefs()) t[(size_t)p.index] = &p; return t; }();
  return i >= 0 && i < kNumParams ? t[(size_t)i] : nullptr;
}
const ParamDef* paramById(const std::string& id) {
  static const auto t = [] { std::unordered_map<std::string, const ParamDef*> t; for (auto& p : paramDefs()) t[p.id] = &p; return t; }();
  auto it = t.find(id); return it == t.end() ? nullptr : it->second;
}
const SV& modSources() {
  static const SV s = [] { SV r{"-","Env 1","Env 2","Env 3","Env 4","Env 5","LFO 1","LFO 2","LFO 3","LFO 4","LFO 5","LFO 1+","LFO 2+","LFO 3+","LFO 4+","LFO 5+","OSC 1 Env","OSC 2 Env","OSC 3 Env","OSC 4 Env","OSC 5 Env","OSC 6 Env","OSC 7 Env","OSC 8 Env","Keytrack","PolyAT","MonoAT","Velocity On","Velocity Off","Voice Mod","Voice Mod+","Mod Wheel","Pitch Bend","RbnAbs","RbnAbs+","RbnRel","MPE-X","MPE-Y Rel","MPE-Y Abs","Exp Pedal","Sus Pedal","CV Mod In 1","CV Mod In 2"};
    for (int i = 0; i < 128; ++i) r.push_back("CC " + std::to_string(i)); return r; }();
  return s;
}
const std::vector<ModDest>& modDests() {
  static const auto v = [] {
    std::vector<ModDest> r{{"-", "", {}, 0}};
    struct F { const char* n; int f; float range; };
    static const F of[] = {{"Initial Level",OKTA_OP(initLvl),128},{"ENV Level",OKTA_OP(EnvLevel),128},{"Pitch",-1,12.8f},{"Ratio",OKTA_OP(Ratio),64},{"Fine",OKTA_OP(Fine),150},{"Feedback",OKTA_OP(Feedback),100},{"Phase",OKTA_OP(Phase),360},{"Pan",OKTA_OP(Pan),128},{"Wave",OKTA_OP(Waveform),322},{"Attack",OKTA_OP(EnvAttack),128},{"Hold",OKTA_OP(EnvHold),128},{"Decay",OKTA_OP(EnvDecay),128},{"Sustain",OKTA_OP(EnvSustain),128},{"Release",OKTA_OP(EnvRelease),128}};
    for (int o = 0; o <= 8; ++o) for (auto& f : of) { ModDest d{f.n, o < 8 ? "Osc " + std::to_string(o + 1) : "All Osc", {}, f.range};
        for (int k = (o < 8 ? o : 0); k <= (o < 8 ? o : 7); ++k) d.targets.push_back(f.f < 0 ? kModPitch + k : opP(k, f.f)); r.push_back(d); }
    for (int g = 0; g < 2; ++g) for (int f = 0; f < 2; ++f) r.push_back({of[f].n, g ? "Modulators" : "Carriers", {g ? -2 : -1, of[f].f}, 128});
    auto one = [&](const char* g, const char* n, int ix, float rg) { r.push_back({n, g, {ix}, rg}); };
    one("D Filter","Cutoff",OKTA_IX(Flt1Cutoff),128); one("D Filter","Resonance",OKTA_IX(Flt1Res),128); one("D Filter","Morph",OKTA_IX(Flt1Morph),128); one("D Filter","Drive",OKTA_IX(Flt1Drive),128); one("D Filter","ENV 1 Amt",OKTA_IX(Flt1Env1Amt),128); one("D Filter","LFO 1 Amt",OKTA_IX(Flt1LFO1Amt),128); one("D Filter","Level",OKTA_IX(Flt1OutputLvl),128);
    one("A Filter","Cutoff",OKTA_IX(Flt2Cutoff),128); one("A Filter","Resonance",OKTA_IX(Flt2Res),128); one("A Filter","Pre-Drive",OKTA_IX(Flt2Drive),128); one("A Filter","ENV 2 Amt",OKTA_IX(Flt2Env2Amt),128); one("A Filter","LFO 2 Amt",OKTA_IX(Flt2LFO2Amt),128);
    one("VCA","Level",OKTA_IX(VCA_Level),128); one("VCA","LFO 3 Amt",OKTA_IX(VCA_Lfo3Amt),128);
    one("Pre-FX","Param 1",OKTA_IX(PrFx1Param1),128); one("Pre-FX","Param 2",OKTA_IX(PrFx1Param2),128); one("Pre-FX","Dry/Wet",OKTA_IX(PrFx1DW),100);
    one("Delay","Time",OKTA_IX(DlyTime),3000); one("Delay","Feedback",OKTA_IX(DlyFeedBack),128); one("Delay","Wet Tone",OKTA_IX(DlyLoDmp),128); one("Delay","Feedback Tone",OKTA_IX(DlyHiDmp),128); one("Delay","Dry/Wet",OKTA_IX(DlyDW),100);
    one("Reverb","Time",OKTA_IX(RvbTime),128); one("Reverb","Tone",OKTA_IX(RvbTone),128); one("Reverb","High Damp",OKTA_IX(RvbHiDmp),128); one("Reverb","Low Damp",OKTA_IX(RvbLoDmp),128); one("Reverb","Dry/Wet",OKTA_IX(RvbDW),100);
    one("Post-FX","Param 1",OKTA_IX(PostFxParam1),128); one("Post-FX","Param 2",OKTA_IX(PostFxParam2),128); one("Post-FX","Dry/Wet",OKTA_IX(PostFxDw),100);
    static const F ef[] = {{"Attack",OKTA_EN(EnvAttack),128},{"Hold",OKTA_EN(EnvHold),128},{"Decay",OKTA_EN(EnvDecay),128},{"Sustain",OKTA_EN(EnvSustain),128},{"Release",OKTA_EN(EnvRelease),128},{"Level",OKTA_EN(EnvLevel),128},{"Attack Curve",OKTA_EN(EnvAttCrv),128},{"Decay Curve",OKTA_EN(EnvDecayCrv),128},{"Release Curve",OKTA_EN(EnvRlsCrv),128}};
    for (int e = 0; e < 5; ++e) for (auto& f : ef) r.push_back({f.n, "Env " + std::to_string(e + 1), {envP(e, f.f)}, f.range});
    static const F lf[] = {{"Rate",OKTA_LF(LfoRate),128},{"Level",OKTA_LF(LfoLevel),128},{"Smooth",OKTA_LF(LfoSmooth),127},{"Steps",OKTA_LF(LfoSteps),62}};
    for (int l = 0; l < 5; ++l) for (auto& f : lf) r.push_back({f.n, "LFO " + std::to_string(l + 1), {lfoP(l, f.f)}, f.range});
    one("Voice","Unison Detune",OKTA_IX(Detune),127); one("Voice","Pan",kModPan,2); one("Voice","Analog Feel",OKTA_IX(AnalogFeel),127); one("Voice","Pitch Bend",OKTA_IX(Pitchbend),24); one("Voice","Vibrato Amt",OKTA_IX(VibAmt),12); one("Voice","Vibrato Rate",OKTA_IX(VibRate),9.7f); one("Voice","Glide Toggle",OKTA_IX(Glide),1); one("Voice","Glide Time",OKTA_IX(GlideTime),127); one("Voice","Glide Curve",OKTA_IX(GlideCurv),128); one("Voice","Panner Width",OKTA_IX(StWidth),127);
    for (int i = 0; i < 32; ++i) r.push_back({"Depth " + std::to_string(i + 1), "ModMtrx", {OKTA_IX(Mod_Depth) + i}, 128});
    for (int i = 0; i < 8; ++i) r.push_back({"Macro " + std::to_string(i + 1), "Macro", {OKTA_IX(HomeValue) + i}, 128});
    one("Algorithm","Algorithm",OKTA_IX(AlgoSelect),143); one("Algorithm","Morph",OKTA_IX(AlgoMorph),7);
    one("Arp","Mode",OKTA_IX(ArpMode),8); one("Arp","Division",OKTA_IX(ArpRate),17); one("Arp","Swing",OKTA_IX(ArpSwing),50); one("Arp","Gate",OKTA_IX(ArpGate),145); one("Arp","Octave",OKTA_IX(ArpRange),5); one("Arp","Octave Mode",OKTA_IX(ArpOctMode),5); one("Arp","Length",OKTA_IX(ArpLength),32); one("Arp","Ratchet",OKTA_IX(ArpRatchet),127); one("Arp","Chance",OKTA_IX(ArpChance),100);
    return r; }();
  return v;
}
int modSourceByName(const std::string& n) { auto& s = modSources(); for (size_t i = 0; i < s.size(); ++i) if (s[i] == n) return int(i); return 0; }
int modDestByName(const std::string& n) { auto& s = modDests(); for (size_t i = 0; i < s.size(); ++i) if (s[i].group + ":" + s[i].name == n) return int(i); return 0; }
const FxParam& fxParam(int type, int i) {
  static const FxParam t[9][5] = {
    {{"Rate",.02f,10,.6f,"Hz"},{"Depth",0,128,60,""},{"Offset",-180,180,90,"deg"},{"Feedback",-63,63,0,""},{"Mono/St",0,1,1,""}},
    {{"Rate",.02f,10,.2f,"Hz"},{"Depth",0,128,70,""},{"Offset",-180,180,90,"deg"},{"Feedback",-63,63,35,""},{"Mono/St",0,1,1,""}},
    {{"Woofer Rate",.02f,10,.8f,"Hz"},{"Horn Rate",.02f,10,6.2f,"Hz"},{"Lo-Depth",0,127,60,""},{"Hi-Depth",0,127,70,""},{"Low/High",-63,63,0,""}},
    {{"Rate",.02f,10,.3f,"Hz"},{"Feedback",-63,63,30,""},{"Depth",0,127,90,""},{"Phase",0,127,30,""},{"Offset",-180,180,45,"deg"}},
    {{"Cutoff",160,20000,8000,"Hz"},{"Resonance",1,12,1,""},{"Filter Type",0,5,5,""},{"Output",-6,36,0,"dB"},{"Sampling",44100,2756,16000,"Hz"}},
    {{"Rate",.02f,10,4,"Hz"},{"Depth",0,128,80,""},{"LFO Shape",0,1,0,""},{"Phase",-180,180,180,"deg"},{"Pitch Mod",0,127,0,""}},
    {{"LowGain",-36,24,0,"dB"},{"HighGain",-36,24,0,"dB"},{"MidGain",-36,24,0,"dB"},{"Xover Lo",32,2000,250,"Hz"},{"Xover Hi",512,16000,4000,"Hz"}},
    {{"Ratio",1,20,4,":1"},{"Threshold",-64,0,-20,"dB"},{"Attack",1,400,10,"ms"},{"Release",5,560,120,"ms"},{"Output",0,512,128,""}},
    {{"Drive",0,128,50,""},{"Tone",-63,63,0,""},{"Asym",0,128,0,""},{"Curve",0,128,30,""},{"Output",-36,24,-3,"dB"}}};
  if (type < 1) type = 1;
  return t[std::min(type, 9) - 1][std::clamp(i, 0, 4)];
}
std::string formatValue(int ix, float v, const float* all) {
  auto* p = paramDef(ix); if (!p) return "";
  char b[64]; auto F = [&](const char* f, double x) { snprintf(b, 64, f, x); return std::string(b); };
  auto ms = [&](double m) { return m < 1000 ? F("%.0f ms", m) : F("%.2f s", m / 1000); };
  auto r = [&](int j) { return all ? all[j] : (paramDef(j) ? paramDef(j)->def : 0.f); };
  if (ix == OKTA_IX(DlyTime)) return ms(v);
  if (ix == OKTA_IX(RvbPreDly)) return ms(v);
  if (ix == OKTA_IX(RvbTime)) return v >= 128 ? "Freeze" : ms(120 * std::pow(750.0, v / 127));
  if (ix >= OKTA_IX(Mod_Target_Num) && ix < OKTA_IX(Mod_Target_Num) + 32 || ix >= OKTA_IX(Macro_Target_Num) && ix < OKTA_IX(Macro_Target_Num) + 64) { auto& d = modDests()[(size_t)std::clamp(int(v), 0, int(modDests().size()) - 1)]; return d.group.empty() ? "-" : d.group + " " + d.name; }
  for (int s = 0; s < 2; ++s) { int base = s ? OKTA_IX(PostFxParam1) : OKTA_IX(PrFx1Param1);
    if (ix >= base && ix < base + 5) { int t = int(r(s ? OKTA_IX(PostFxTyp) : OKTA_IX(PrFx1Typ))); if (!t) return "-"; auto& f = fxParam(t, ix - base); double x = fxReal(t, ix - base, v);
      if (f.max - f.min <= 1) return (t == 6) ? (x > .5 ? "Square" : "Sine") : (x > .5 ? "Stereo" : "Mono");
      if (t == 5 && ix - base == 2) { static const char* n[] = {"Thru","PWBass","Radio","Tele","Clean","Low"}; return n[std::clamp(int(x + .5), 0, 5)]; }
      return F(std::abs(f.max) > 1000 ? "%.0f " : "%.2f ", x) + f.unit; } }
  if (p->choices && !p->choices->empty()) return (*p->choices)[(size_t)std::clamp(int(v + .5f), 0, int(p->choices->size()) - 1)];
  switch (p->unit) {
    case Unit::EnvTime: { double mx = p->max >= 135 ? 60000 : p->max >= 128 ? 36000 : 32000; return ms(envTimeMs(v, mx)); }
    case Unit::LfoRate: { int l = (ix - kLfoBase) / kLfoSize; bool fast = r(lfoP(l, OKTA_LF(LfoSpdmode))) > .5f; double hz = v <= 0 && !fast ? 0 : fast ? 5 * std::pow(30.0, v / 128) : .02 * std::pow(1250.0, v / 128); return F("%.2f Hz", hz); }
    case Unit::Ratio: return F("%.2f", v);
    case Unit::Pct: case Unit::BiPct: return F("%.0f %%", v);
    case Unit::Cent: return F("%+.1f ct", v); case Unit::Deg: return F("%.0f\xC2\xB0", v); case Unit::Hz: return F("%.1f Hz", v);
    case Unit::Int: return F(p->min < 0 ? "%+.0f" : "%.0f", v);
    case Unit::Bi64: case Unit::Bi128: return F("%+.1f", v);
    default: return F("%.1f", v);
  }
}
void Patch::init() {
  for (auto& x : v) x.store(0, std::memory_order_relaxed);
  for (auto& p : paramDefs()) v[(size_t)p.index].store(p.def, std::memory_order_relaxed);
  for (int s = 0; s < 2; ++s) for (int i = 0; i < 5; ++i) v[size_t((s ? OKTA_IX(PostFxParam1) : OKTA_IX(PrFx1Param1)) + i)] = fxStore(1, i, fxParam(1, i).def);
  name = "Init"; author = category = ""; for (int i = 0; i < 8; ++i) macroName[i] = "Macro " + std::to_string(i + 1);
  raw.clear(); rawSeq.clear(); rawValues.clear(); rawScale = 0;
}
void Patch::set(int i, float x) {
  auto* p = paramDef(i); if (!p || !std::isfinite(x)) return;
  float mx = p->max; if (mx == 0 && p->unit == Unit::Choice) mx = float(modDests().size() - 1);
  x = std::clamp(x, p->min, mx);
  if (p->choices || p->unit == Unit::Choice) x = std::round(x);
  v[(size_t)i].store(x, std::memory_order_relaxed);
}
void Patch::copyFrom(const Patch& o) {
  for (int i = 0; i < kNumParams; ++i) v[(size_t)i].store(o.get(i), std::memory_order_relaxed);
  name = o.name; author = o.author; category = o.category; raw = o.raw; rawSeq = o.rawSeq; rawValues = o.rawValues; rawScale = o.rawScale;
  for (int i = 0; i < 8; ++i) macroName[i] = o.macroName[i];
}
std::string Patch::toText() const {
  std::ostringstream s; s << "okta 1\nname=" << name << "\nauthor=" << author << "\ncategory=" << category << "\n";
  for (int i = 0; i < 8; ++i) s << "mname" << i + 1 << "=" << macroName[i] << "\n";
  Patch ref; for (auto& p : paramDefs()) { float x = get(p.index); if (x != ref.get(p.index)) s << p.id << "=" << x << "\n"; }
  auto hex = [&](const char* k, const std::vector<uint8_t>& b) { if (b.empty()) return; static const char* h = "0123456789abcdef"; s << k << "="; for (auto c : b) s << h[c >> 4] << h[c & 15]; s << "\n"; };
  if (!raw.empty()) { hex("raw", raw); hex("seq", rawSeq); s << "rawscale=" << rawScale << "\n"; }
  return s.str();
}
static std::vector<uint8_t> unhex(const std::string& t) { std::vector<uint8_t> r; auto n = [](char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }; for (size_t i = 0; i + 1 < t.size(); i += 2) r.push_back(uint8_t(n(t[i]) * 16 + n(t[i + 1]))); return r; }
bool Patch::fromText(const std::string& t) {
  std::istringstream s(t); std::string l; if (!std::getline(s, l) || l.rfind("okta ", 0) != 0) return false;
  init();
  while (std::getline(s, l)) { auto e = l.find('='); if (e == std::string::npos) continue; auto k = l.substr(0, e), x = l.substr(e + 1);
    if (!x.empty() && x.back() == '\r') x.pop_back();
    if (k == "name") name = x; else if (k == "author") author = x; else if (k == "category") category = x; else if (k.rfind("mname", 0) == 0 && k.size() == 6 && k[5] >= '1' && k[5] <= '8') macroName[k[5] - '1'] = x;
    else if (k == "raw") raw = unhex(x); else if (k == "seq") rawSeq = unhex(x); else if (k == "rawscale") rawScale = float(std::atof(x.c_str()));
    else if (auto* p = paramById(k)) set(p->index, float(std::atof(x.c_str()))); }
  if (raw.size() != 5120) { raw.clear(); rawSeq.clear(); }
  return true;
}
int syncLength16ths(int i) { return int(syncBeats(i) * 4); }
}
