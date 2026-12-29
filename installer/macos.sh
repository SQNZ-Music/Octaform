#!/bin/bash
# installer/macos.sh <version> <ordner mit Octaform.vst3 und Octaform.app> <ziel.pkg>
set -euo pipefail
[ $# -eq 3 ] || { echo "Aufruf: $0 VERSION BIN-ORDNER ZIEL.pkg"; exit 1; }
VERSION="$1"; BIN="$2"; OUT="$3"
for f in Octaform.vst3 Octaform.app; do
  [ -d "$BIN/$f" ] || { echo "$BIN/$f fehlt, zuerst: make plugin-mac"; exit 1; }
done
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/root/Library/Audio/Plug-Ins/VST3" "$TMP/root/Applications"
cp -R "$BIN/Octaform.vst3" "$TMP/root/Library/Audio/Plug-Ins/VST3/"
cp -R "$BIN/Octaform.app" "$TMP/root/Applications/"
codesign --force --deep -s - "$TMP/root/Library/Audio/Plug-Ins/VST3/Octaform.vst3"
codesign --force --deep -s - "$TMP/root/Applications/Octaform.app"
# Ohne diesen Schritt würde macOS eine ältere Kopie an anderer Stelle überschreiben
pkgbuild --analyze --root "$TMP/root" "$TMP/parts.plist" >/dev/null
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$TMP/parts.plist" >/dev/null 2>&1; do
  /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$TMP/parts.plist" 2>/dev/null ||
    /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$TMP/parts.plist"
  i=$((i + 1))
done
mkdir -p "$(dirname "$OUT")"
pkgbuild --root "$TMP/root" --component-plist "$TMP/parts.plist" --identifier com.sqnzmusic.octaform.pkg --version "$VERSION" --install-location / "$OUT"
echo "Fertig: $OUT"
