#pragma once
// Everything in here is an ESTIMATE until it has been measured.
namespace okta::cal {
constexpr float kPmCycles = 2.0f;       // phase deviation (cycles) of a modulator at level 128
constexpr float kFeedbackCycles = .55f; // self modulation at 100 %
constexpr float kLevelPower = 2.0f;     // level 0..1 -> amplitude
constexpr float kSyncRange = 7.0f;      // Osc Sync: extra slave frequency at level 128
constexpr float kVoiceGain = .32f;      // per carrier gain into the digital filter
constexpr float kAnalogSelfOsc = 110.f; // documented: self oscillation around resonance 110
constexpr float kAnalogComp = .5f;      // Q compensation of the analog low-pass
constexpr float kPreDriveMax = 5.0f;    // input gain of the analog drive at 128
constexpr float kCutoffBaseHz = 20.f, kCutoffUnitsPerOct = 12.8f;
}
