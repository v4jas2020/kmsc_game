#!/bin/bash
set -euo pipefail

if [[ $# != 2 ]]; then
  echo "Usage: $0 BUILD_DIRECTORY OUTPUT.AppImage" >&2
  exit 2
fi
project="$(cd "$(dirname "$0")/.." && pwd)"
build="$(realpath "$1")"
output="$(realpath -m "$2")"
stage="$(mktemp -d)"
trap 'rm -rf -- "$stage"' EXIT

tool="$stage/appimagetool"
curl --fail --location --silent --show-error \
  https://github.com/AppImage/appimagetool/releases/download/1.9.0/appimagetool-x86_64.AppImage \
  --output "$tool"
echo "46fdd785094c7f6e545b61afcfb0f3d98d8eab243f644b4b17698c01d06083d1  $tool" | sha256sum --check
chmod +x "$tool"

app="$stage/KMSC.AppDir"
mkdir -p "$app/usr/lib" "$(dirname "$output")"
cmake --install "$build" --prefix "$app/usr/bin"
# The cloud build uses shared SDL. The release build links it statically.
shopt -s nullglob
for library in "$build"/_deps/sdl3-build/libSDL3.so.*; do
  cp -a "$library" "$app/usr/lib/"
done
install -m 755 "$project/packaging/linux/AppRun" "$app/AppRun"
install -m 644 "$project/packaging/linux/kmsc-adventure.desktop" "$app/kmsc-adventure.desktop"
convert "$project/assets/ui/logo.png" -thumbnail 256x256 -background none \
  -gravity center -extent 256x256 "$app/kmsc-adventure.png"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$tool" --no-appstream \
  --mksquashfs-opt=-processors --mksquashfs-opt=4 "$app" "$output"
