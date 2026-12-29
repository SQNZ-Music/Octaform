#!/bin/bash
# Gibt den Pfad zu CMake aus. Fehlt es, wird es nur für dieses Projekt nach .tools geladen.
set -euo pipefail
cd "$(dirname "$0")/.."
for c in "$(command -v cmake || true)" /opt/homebrew/bin/cmake /usr/local/bin/cmake /Applications/CMake.app/Contents/bin/cmake "$PWD/.tools/bin/cmake"; do
  if [ -n "$c" ] && "$c" --version >/dev/null 2>&1; then echo "$c"; exit 0; fi
done
echo "CMake wird einmalig für dieses Projekt geladen ..." >&2
rm -rf .tools
python3 -m venv .tools >&2
.tools/bin/python -m pip install --quiet --disable-pip-version-check "cmake>=3.22,<4" >&2
.tools/bin/cmake --version >&2
echo "$PWD/.tools/bin/cmake"
