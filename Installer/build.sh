#!/bin/sh
# Builds the resampler (MinGW-w64) and the plugin, gathers them into build/ and makes
# dist/kerosampler-<version>-setup.exe, plus dist/kerosampler-<version>-source.zip: the
# complete source of that build (this repository at HEAD and the patched third-party
# sources it links), which the GPL requires to go with the exe.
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
# NSIS shows the license page as UTF-8 only with a BOM.
{ printf '\357\273\277'; sed '1s/^\xEF\xBB\xBF//' $ROOT/THIRD_PARTY_NOTICES.txt; } > build/THIRD_PARTY_NOTICES.txt
(cd build && makensis -V2 installer.nsi)
mv build/kerosampler-$VERSION-setup.exe $ROOT/dist/

SRC=build/kerosampler-$VERSION-source
mkdir -p $SRC
git -C $ROOT archive HEAD | tar -x -C $SRC
(cd $ROOT/Resampler && tar -c --exclude=.git \
  third_party/OpenUtau/LICENSE.txt third_party/OpenUtau/cpp/worldline third_party/OpenUtau/cpp/third_party \
  third_party/World third_party/libpyin third_party/libgvps third_party/spline third_party/libnpy third_party/include) |
  tar -x -C $SRC/Resampler
rm -f $ROOT/dist/kerosampler-$VERSION-source.zip
(cd build && zip -qr ../$ROOT/dist/kerosampler-$VERSION-source.zip kerosampler-$VERSION-source)
echo "built dist/kerosampler-$VERSION-setup.exe and dist/kerosampler-$VERSION-source.zip"
