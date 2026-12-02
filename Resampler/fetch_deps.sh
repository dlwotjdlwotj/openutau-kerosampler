#!/bin/sh
# Fetches the pinned sources the resampler links in: OpenUtau's worldline engine and its
# third-party dependencies (same commits and patches as OpenUtau's own Bazel build).
set -e
cd "$(dirname "$0")"
mkdir -p third_party && cd third_party

fetch() {  # repo commit dir
  [ -d "$3" ] && return
  git clone -q "https://github.com/$1.git" "$3"
  git -C "$3" checkout -q "$2"
}

fetch openutau/OpenUtau 6e44e04 OpenUtau
P=OpenUtau/cpp/third_party
fetch mmorise/World f8dd5fb289db6a7f7f704497752bf32b258f9151 World
fetch Sleepwalking/libpyin b38135390b335c3e8cea6ef35cf5093789b36dac libpyin
fetch Sleepwalking/libgvps 2f1b4106d72f8f8138dc447bf0123820c0772cbd libgvps
fetch ttk592/spline 5894beaf91e9adbfdbe5c6c9a1c60770e380e8e8 spline
fetch llohse/libnpy v1.0.1 libnpy

git -C World apply --check "../$P/world.patch" 2>/dev/null && git -C World apply "../$P/world.patch"
git -C libpyin apply --check "../$P/libpyin.patch" 2>/dev/null && git -C libpyin apply "../$P/libpyin.patch"
git -C spline apply --check "../$P/spline.patch" 2>/dev/null && git -C spline apply "../$P/spline.patch"
mkdir -p include/libgvps && cp libgvps/*.h libgvps/*.hc include/libgvps/ 2>/dev/null || true
echo "dependencies ready"
