// Renders every page of the interface while a chord is sounding: okta_snapshot <folder> [preset]
#include "../src/plugin/Editor.h"
int main(int argc, char** argv) {
  juce::ScopedJuceInitialiser_GUI gui; OktaProcessor p; p.setPlayConfigDetails(0, 2, 48000, 512); p.prepareToPlay(48000, 512); p.setCurrentProgram(argc > 2 ? std::atoi(argv[2]) : 26);
  std::unique_ptr<juce::AudioProcessorEditor> base(p.createEditor()); auto* e = dynamic_cast<OktaEditor*>(base.get()); base->setVisible(true);
  juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m; for (int n : {48, 55, 60, 64}) m.addEvent(juce::MidiMessage::noteOn(1, n, .8f), 0);
  auto play = [&](int blocks) { for (int i = 0; i < blocks; ++i) { p.processBlock(b, m); m.clear(); } }; play(260);
  for (int i = 0; i < 12; ++i) { if (i < 11) e->showPage(i); else e->openBrowser(); play(12); juce::MessageManager::getInstance()->runDispatchLoopUntil(260); play(2);
    auto img = base->createComponentSnapshot(base->getLocalBounds(), true, 1.f); juce::File f(juce::File(juce::String(argv[1])).getChildFile("ui" + juce::String(i) + ".png")); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(img, o); }
  return 0;
}
