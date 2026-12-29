# Octaform

8-Oszillator-Synthesizer (VST3 und Standalone) für Mac und Windows. Arbeitsstand: Prototyp.

Unabhängiges Projekt, kein Firmware-Code, keine Werkssounds und keine Wellenformdaten der Hardware.

## Fertige Plugins herunterladen
Oben auf **Actions** klicken, den neuesten grünen Lauf öffnen, unten bei **Artifacts** `Octaform-Mac` oder `Octaform-Windows` laden. Einbau: [docs/INSTALLATION.md](docs/INSTALLATION.md)

## Drin
- 16 Stimmen, 8 Oszillatoren, 7 Modulationsarten je Oszillator
- 144 Algorithmen, Morphing über 8 Plätze, eigener Algorithmus als 8x8-Raster
- 18 Digitalfilter-Typen, modellierter 4-Pol-Tiefpass mit Pre-Drive
- 13 DAHDSR-Hüllkurven mit Kurven, Loop und Tempo-Sync, 5 LFOs mit Step-Modus
- 32 Mod-Routen, 8 Makros mit je 8 Zielen
- Pre-/Post-FX (9 Typen), 5 Delays, 4 Reverbs, Arpeggiator
- 42 eigene Presets, SysEx-Import (`.syx` per Knopf oder Drag & Drop)

Schrift: Barlow Semi Condensed (SIL Open Font License, siehe `assets/Barlow-OFL.txt`).

## Noch nicht drin
Sequencer, Multi-Modus, Arp-Phrasen und Entropy, Chord-Modus, Mikrotuning, Bias-Regler, Effekt-Presets, CV, NRPN sowie die direkte USB-Verbindung.

## Was geschätzt ist
Klangkonstanten stehen in `src/engine/Calibration.h`. Von den 323 Wellenform-Plätzen sind die fünf klassischen mathematisch definiert, die übrigen sind eigene Spektren.

## Selbst bauen
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```
Verwendet [JUCE 8](https://juce.com) (AGPLv3 oder kommerzielle Lizenz). Vor einer Weitergabe des Plugins muss die Lizenzfrage geklärt sein.
