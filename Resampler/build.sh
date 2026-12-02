#!/bin/sh
# Usage: ./build.sh          -> native build (Linux/macOS), output build/kerosampler
#        ./build.sh windows  -> cross build with MinGW-w64, output build/kerosampler.exe
set -e
cd "$(dirname "$0")"
[ -d third_party/OpenUtau ] || ./fetch_deps.sh

# Embed the manifest so the exe can write it next to itself (drag-and-drop installs).
{ echo '// Generated from kerosampler.yaml by build.sh. Written next to the exe when missing.'
  echo '#pragma once'; echo 'namespace kero {'
  echo "inline const char* kVersion = \"$(cat ../VERSION)\";"
  echo 'inline const char* kManifestYaml = R"YAML('; echo "# kerosampler $(cat ../VERSION)"; cat kerosampler.yaml; echo ')YAML";'
  echo '}  // namespace kero'; } > build.manifest.tmp
cmp -s build.manifest.tmp src/manifest_yaml.h && rm build.manifest.tmp || mv build.manifest.tmp src/manifest_yaml.h

T=third_party
WL=$T/OpenUtau/cpp/worldline
NPY=$(dirname "$(find $T/libnpy -name npy.hpp | head -1)")
if [ "$1" = "windows" ]; then
  CC=x86_64-w64-mingw32-gcc; CXX=x86_64-w64-mingw32-g++
  OUT=build/kerosampler.exe; LDFLAGS="-static -municode"
else
  CC=${CC:-gcc}; CXX=${CXX:-g++}
  OUT=build/kerosampler; LDFLAGS=""
fi
OBJ=build/obj-${1:-native}
mkdir -p "$OBJ"

CFLAGS="-O2 -DNOMINMAX -include src/compat_min.h -DFP_TYPE=double -I$T/include -I$T/libgvps -I$T/libpyin"
CXXFLAGS="-O2 -std=c++17 -DNOMINMAX -Isrc/compat -DFP_TYPE=double -I$T/OpenUtau/cpp -I$T/World/src -I$T/libpyin -I$T/include -I$NPY"

compile() {  # compiler flags source
  o="$OBJ/$(echo "$3" | tr '/.' '__').o"
  newest=$3
  case $3 in src/*|*/effects.cpp) for h in src/*.h src/compat/*.h; do [ "$h" -nt "$newest" ] && newest=$h; done ;; esac
  [ "$o" -nt "$newest" ] || $1 $2 -c "$3" -o "$o"
}
for f in $T/libgvps/*.c $T/libpyin/*.c; do compile $CC "$CFLAGS" "$f"; done
for f in $T/World/src/*.cpp $WL/worldline.cpp $WL/common/vec_utils.cpp $WL/f0/*.cpp \
         $WL/model/continuous_noise.cpp $WL/model/effects.cpp src/*.cpp; do
  compile $CXX "$CXXFLAGS" "$f"
done
$CXX -O2 -o "$OUT" "$OBJ"/*.o $LDFLAGS
echo "built $OUT"
