#include "Processor.h"
#include "Editor.h"
using namespace okta;
static juce::String u8(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }
OktaProcessor::OktaProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), fifoData(1 << 20) {
  host.assign(size_t(kNumParams), nullptr);
  for (auto& d : paramDefs()) if (d.automatable) { auto* p = new HostParam(patch, d); addParameter(p); host[size_t(d.index)] = p; }
  loadPreset(patch, 1); program = 1; startTimerHz(20);
}
OktaProcessor::~OktaProcessor() { stopTimer(); }
void OktaProcessor::prepareToPlay(double sr, int) { engine.prepare(sr); }
bool OktaProcessor::isBusesLayoutSupported(const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
void OktaProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals nd; if (panic.exchange(false)) engine.allNotesOff(true); int n = b.getNumSamples(); keyboard.processNextMidiBuffer(midi, 0, n, true);
  Transport t; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { t.bpm = pos->getBpm().orFallback(0); t.beat = pos->getPpqPosition().orFallback(0); t.playing = pos->getIsPlaying(); if (!t.playing && wrapperType == wrapperType_Standalone) t.bpm = 0; }
  if (b.getNumChannels() < 2) { b.clear(); return; }
  float* L = b.getWritePointer(0); float* R = b.getWritePointer(1); int at = 0; double bpm = t.bpm; double inc = bpm / 60 / juce::jmax(1.0, getSampleRate());
  auto run = [&](int to) { if (to > at) { Transport u = t; u.beat += at * inc; engine.process(L + at, R + at, to - at, u); at = to; } };
  for (const auto m : midi) { run(juce::jlimit(at, n, m.samplePosition));
    if (m.numBytes > 0 && m.data[0] == 0xF0) { int s1, z1, s2, z2; if (fifo.getFreeSpace() >= m.numBytes) { fifo.prepareToWrite(m.numBytes, s1, z1, s2, z2); std::copy(m.data, m.data + z1, fifoData.begin() + s1); std::copy(m.data + z1, m.data + z1 + z2, fifoData.begin() + s2); fifo.finishedWrite(z1 + z2); } continue; }
    if (m.numBytes < 2) continue; int st = m.data[0] & 0xF0, ch = m.data[0] & 15, d1 = m.data[1] & 127, d2 = m.numBytes > 2 ? m.data[2] & 127 : 0;
    switch (st) { case 0x90: engine.noteOn(ch, d1, float(d2) / 127.f); break; case 0x80: engine.noteOff(ch, d1, float(d2) / 127.f); break; case 0xA0: engine.polyPressure(d1, float(d2) / 127.f); break; case 0xD0: engine.channelPressure(ch, float(d1) / 127.f); break; case 0xE0: engine.pitchBend(ch, float((d2 << 7 | d1) - 8192) / 8192.f); break;
      case 0xB0: { engine.controller(ch, d1, float(d2) / 127.f); if (d1 >= 16 && d1 <= 23) patch.set(OKTA_IX(HomeValue) + d1 - 16, float(d2) * 128.f / 127.f); else if (d1 == 74) patch.set(OKTA_IX(Flt2Cutoff), float(d2) * 128.f / 127.f); else if (d1 == 71) patch.set(OKTA_IX(Flt2Res), float(d2) * 128.f / 127.f); else if (d1 == 55) patch.set(OKTA_IX(Flt1Cutoff), float(d2) * 128.f / 127.f); else if (d1 == 56) patch.set(OKTA_IX(Flt1Res), float(d2) * 128.f / 127.f); break; } } }
  run(n); midi.clear();
}
void OktaProcessor::timerCallback() {
  int s1, z1, s2, z2; int r = fifo.getNumReady(); if (r > 0) { fifo.prepareToRead(r, s1, z1, s2, z2); auto eat = [&](int s, int z) { for (int i = 0; i < z; ++i) { uint8_t c = fifoData[size_t(s + i)]; if (c == 0xF0) liveMsg.clear(); liveMsg.push_back(c); if (c == 0xF7) { if (live.feed(liveMsg.data(), liveMsg.size()) == sysex::DumpReader::Result::Error) { status = "SysEx: " + u8(live.error); ++revision; } liveMsg.clear(); } } }; eat(s1, z1); eat(s2, z2); fifo.finishedRead(z1 + z2); liveIdle = 0; return; }
  if (!live.out.empty() && ++liveIdle > 24) { liveVoices.swap(live.out); live.out.clear(); status = takeVoices(liveVoices, "MIDI"); liveVoices.clear(); ++revision; }
}
void OktaProcessor::uiSet(int i, float v) { patch.set(i, v); if (auto* h = host[size_t(i)]) h->sendValueChangedMessageToListeners(h->getValue()); }
void OktaProcessor::gesture(int i, bool b) { if (auto* h = host[size_t(i)]) { if (b) h->beginChangeGesture(); else h->endChangeGesture(); } }
void OktaProcessor::load(const Patch& p) { float m = patch.get(kMaster), l = patch.get(kLimiter); patch.copyFrom(p); patch.set(kMaster, m); patch.set(kLimiter, l); for (auto* h : host) if (h) h->sendValueChangedMessageToListeners(h->getValue()); updateHostDisplay(ChangeDetails().withProgramChanged(true)); ++revision; }
void OktaProcessor::setCurrentProgram(int i) { if (i == program || i < 0 || i >= numPresets()) return; program = i; auto p = std::make_unique<Patch>(); loadPreset(*p, i); load(*p); }
void OktaProcessor::randomise() {
  auto p = std::make_unique<Patch>(); p->copyFrom(patch); auto& r = juce::Random::getSystemRandom(); auto f = [&](const char* id, float a, float b) { p->set(paramById(id)->index, a + (b - a) * r.nextFloat()); };
  p->raw.clear(); p->name = "Zufall " + std::to_string(r.nextInt(900) + 100); f("algo", 0, 143); p->set(OKTA_IX(AlgoMode), 0); static const float ratios[] = {.5f, 1, 1, 1, 2, 2, 3, 4, 5, 7, 1.41f, 3.5f, 9};
  for (int o = 1; o <= 8; ++o) { auto k = "o" + std::to_string(o) + "."; auto g = [&](const char* s, float a, float b) { f((k + s).c_str(), a, b); }; g("wave", 0, r.nextInt(3) ? 0.f : 322.f); g("mode", 0, r.nextInt(4) ? 1.f : 6.f); p->set(paramById(k + "pmode")->index, 1); p->set(paramById(k + "ratio")->index, o == 1 ? 1.f : ratios[r.nextInt(13)]); g("lvl", o == 1 ? 90.f : 0.f, o == 1 ? 120.f : 60.f); g("elvl", 0, 50); g("d", 40, 100); g("s", 0, 128); g("fb", 0, r.nextInt(3) ? 0.f : 60.f); }
  f("af.cut", 50, 128); f("af.env", 0, 30); f("e3.a", 0, 60); f("e3.d", 60, 120); f("e3.s", 0, 128); f("e3.r", 30, 90); load(*p); }
juce::File OktaProcessor::userDir() const { auto d = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Octaform");
  // Ordner aus der Zeit vor der Umbenennung einmalig übernehmen
  if (auto old = d.getSiblingFile("Oktaform"); !d.exists() && old.isDirectory()) old.moveFileTo(d);
  d.createDirectory(); return d; }
bool OktaProcessor::savePreset(const juce::File& f) { patch.name = f.getFileNameWithoutExtension().toStdString(); ++revision; return f.replaceWithText(u8(patch.toText()), false, false, "\n"); }
bool OktaProcessor::loadPresetFile(const juce::File& f) { auto p = std::make_unique<Patch>(); if (!p->fromText(f.loadFileAsString().toStdString())) return false; if (!p->raw.empty()) { sysex::Voice v; v.data = p->raw; auto ref = std::make_unique<Patch>(); sysex::toPatch(v, *ref, p->rawScale); p->rawValues = ref->rawValues; } load(*p); return true; }
juce::String OktaProcessor::takeVoices(std::vector<sysex::Voice>& vs, const juce::String& label) {
  if (vs.empty()) return u8("Keine Patch-Dumps in den Daten gefunden"); float sc = sysex::estimateScale(vs); auto first = std::make_unique<Patch>(); sysex::toPatch(vs[0], *first, sc);
  if (vs.size() > 1) { auto dir = userDir().getChildFile("SysEx").getChildFile(juce::File::createLegalFileName(label)); dir.createDirectory(); for (auto& v : vs) { Patch p; sysex::toPatch(v, p, sc); juce::String bank = v.bank < 8 ? juce::String::charToString(juce::juce_wchar('A' + v.bank)) : "M" + juce::String(v.bank - 7) + juce::String::charToString(juce::juce_wchar(v.part)); dir.getChildFile(juce::File::createLegalFileName(bank + juce::String(v.program + 1).paddedLeft('0', 3) + " " + u8(p.name)) + ".okta").replaceWithText(u8(p.toText()), false, false, "\n"); } }
  load(*first); return juce::String(int(vs.size())) + u8(" Patch(es) gelesen, Skalierung x") + juce::String(sc) + u8(" geschätzt (noch nicht kalibriert)");
}
juce::String OktaProcessor::importSyx(const juce::MemoryBlock& m, const juce::String& label) { sysex::DumpReader r; auto* d = static_cast<const uint8_t*>(m.getData()); juce::String err; for (auto& x : sysex::splitMessages({d, d + m.getSize()})) if (r.feed(x.data(), x.size()) == sysex::DumpReader::Result::Error) err = u8(r.error); auto s = takeVoices(r.out, label); return err.isEmpty() ? s : s + " / Fehler: " + err; }
juce::String OktaProcessor::exportSyx(const juce::File& f) { sysex::Bytes v; if (!sysex::fromPatch(patch, v)) return u8("Export geht derzeit nur für Patches, die per SysEx geladen wurden"); juce::MemoryBlock o; for (auto& m : sysex::writePatchDump(v, patch.rawSeq, 0, 0)) o.append(m.data(), m.size()); if (o.isEmpty()) return u8("Diese Dump-Länge wird nicht unterstützt"); return f.replaceWithData(o.getData(), o.getSize()) ? "Gespeichert: " + f.getFileName() : juce::String("Datei konnte nicht geschrieben werden"); }
void OktaProcessor::getStateInformation(juce::MemoryBlock& m) { auto s = patch.toText(); m.append(s.data(), s.size()); }
void OktaProcessor::setStateInformation(const void* d, int n) { auto p = std::make_unique<Patch>(); if (n > 0 && p->fromText(std::string(static_cast<const char*>(d), size_t(n)))) { if (!p->raw.empty()) { sysex::Voice v; v.data = p->raw; auto ref = std::make_unique<Patch>(); sysex::toPatch(v, *ref, p->rawScale); p->rawValues = ref->rawValues; } patch.copyFrom(*p); program = -1; for (int i = 0; i < numPresets(); ++i) if (patch.name == presetName(i)) program = i; if (program < 0) program = 0; ++revision; } }
juce::AudioProcessorEditor* OktaProcessor::createEditor() { return new OktaEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OktaProcessor(); }
