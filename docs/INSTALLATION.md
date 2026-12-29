# Installation

## Mac (Intel und Apple Silicon, ab macOS 11)
1. `Octaform.vst3` nach `/Library/Audio/Plug-Ins/VST3` kopieren.
2. Das Plugin ist nicht bei Apple notarisiert. Einmalig im Terminal ausführen:
   `sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/Octaform.vst3`
3. DAW neu starten und Plugins neu scannen.

### Selbst bauen
Voraussetzung: Xcode (oder die Command Line Tools). CMake holt sich das Projekt bei Bedarf selbst. Einmalig holen:
```
git clone https://github.com/SQNZ-Music/Octaform.git ~/Octaform
```
Bauen und Installer auf den Schreibtisch legen, auch für jede neue Version:
```
cd ~/Octaform && git pull && make plugin-mac && bash installer/macos.sh "$(cat VERSION)" bin ~/Desktop/Octaform-macOS.pkg
```
Das Paket installiert nach `/Library/Audio/Plug-Ins/VST3` und `/Programme`.

## Windows (64 Bit)
1. Den Ordner `Octaform.vst3` nach `C:\Program Files\Common Files\VST3` kopieren.
2. DAW neu starten und Plugins neu scannen.

Eigene Presets liegen unter `Dokumente/Octaform`, importierte Patches in `Dokumente/Octaform/SysEx`.
