#pragma once
#include "../engine/Engine.h"
#include "../engine/SysexCodec.h"
#include <juce_audio_utils/juce_audio_utils.h>
class OktaProcessor;
class HostParam : public juce::AudioProcessorParameterWithID {
public:
  HostParam(okta::Patch& p, const okta::ParamDef& d) : AudioProcessorParameterWithID(juce::ParameterID(juce::String(d.id), 1), juce::String::fromUTF8(d.name.c_str())), patch(p), def(d) {}
  float norm(float v) const { return def.max > def.min ? juce::jlimit(0.f, 1.f, (v - def.min) / (def.max - def.min)) : 0.f; }
  float getValue() const override { return norm(patch.get(def.index)); }
  void setValue(float v) override { patch.set(def.index, def.min + (def.max - def.min) * v); }
  float getDefaultValue() const override { return norm(def.def); }
  juce::String getText(float v, int) const override { return juce::String::fromUTF8(okta::formatValue(def.index, def.min + (def.max - def.min) * v).c_str()); }
  float getValueForText(const juce::String& t) const override { return norm(t.getFloatValue()); }
  int getNumSteps() const override { return def.choices ? int(def.max) + 1 : AudioProcessorParameterWithID::getNumSteps(); }
  bool isDiscrete() const override { return def.choices != nullptr; }
private:
  okta::Patch& patch; const okta::ParamDef& def;
};
class OktaProcessor : public juce::AudioProcessor, private juce::Timer {
public:
  OktaProcessor(); ~OktaProcessor() override;
  void prepareToPlay(double, int) override; void releaseResources() override {} bool isBusesLayoutSupported(const BusesLayout&) const override; void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Octaform"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } bool isMidiEffect() const override { return false; } double getTailLengthSeconds() const override { return 10; }
  int getNumPrograms() override { return okta::numPresets(); } int getCurrentProgram() override { return program; } void setCurrentProgram(int) override; const juce::String getProgramName(int i) override { return juce::String::fromUTF8(okta::presetName(juce::jlimit(0, okta::numPresets() - 1, i))); } void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;
  void uiSet(int index, float v); void gesture(int index, bool begin); void load(const okta::Patch&); void randomise();
  juce::File userDir() const; bool savePreset(const juce::File&); bool loadPresetFile(const juce::File&); juce::String importSyx(const juce::MemoryBlock&, const juce::String& label); juce::String exportSyx(const juce::File&);
  okta::Patch patch; okta::Engine engine{patch}; juce::MidiKeyboardState keyboard; std::atomic<int> revision{0}; std::atomic<bool> panic{false}; juce::String status; int program = 0;
private:
  void timerCallback() override; juce::String takeVoices(std::vector<okta::sysex::Voice>&, const juce::String& label);
  std::vector<HostParam*> host; okta::sysex::DumpReader live; juce::AbstractFifo fifo{1 << 20}; std::vector<uint8_t> fifoData; std::vector<uint8_t> liveMsg; std::vector<okta::sysex::Voice> liveVoices; int liveIdle = 0;
};
