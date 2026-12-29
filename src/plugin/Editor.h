#pragma once
#include "Processor.h"
class Surface;
class OktaEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget {
public:
  explicit OktaEditor(OktaProcessor&); ~OktaEditor() override;
  void resized() override; void paint(juce::Graphics&) override;
  bool isInterestedInFileDrag(const juce::StringArray& f) override; void filesDropped(const juce::StringArray&, int, int) override;
  static constexpr int W = 1320, H = 820;
  void showPage(int); void openBrowser();
private:
  OktaProcessor& proc; std::unique_ptr<Surface> surface;
};
