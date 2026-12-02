#!/bin/sh
# Builds the resampler (MinGW-w64) and the plugin, gathers them into build/ and makes
# dist/kerosampler-setup.exe (fixed name; the version is shown in the installer).
# Usage: OPENUTAU_DIR=<folder with OpenUtau.Core.dll and Avalonia*.dll> ./build.sh
set -e
cd "$(dirname "$0")"
ROOT=..
VERSION=$(cat $ROOT/VERSION)

$ROOT/Resampler/build.sh windows
dotnet build -c Release $ROOT/Plugin/KeroPlugin.csproj ${OPENUTAU_DIR:+-p:OpenUtauDir="$OPENUTAU_DIR"}

rm -rf build && mkdir -p build $ROOT/dist
cp installer.nsi $ROOT/README.md build/
printf %s "$VERSION" > build/VERSION   # no trailing newline for !define /file
cp $ROOT/Resampler/build/kerosampler.exe $ROOT/Resampler/kerosampler.yaml build/
cp $ROOT/Plugin/bin/Release/net10.0/OpenUtauKero.dll build/
# One LICENSE.txt: kerosampler's license, then the third-party notices. NSIS shows the
# license page as UTF-8 only with a BOM.
{ printf '\357\273\277'; cat $ROOT/LICENSE; printf '\n\n'; sed '1s/^\xEF\xBB\xBF//' $ROOT/THIRD_PARTY_NOTICES.txt; } > build/LICENSE.txt
(cd build && makensis -V2 installer.nsi)
mv build/kerosampler-setup.exe $ROOT/dist/

echo "built dist/kerosampler-setup.exe ($VERSION)"
