#!/usr/bin/env bash
# Build on Linux. Provide the official SDL2 MinGW development archive unpacked in SDL_SDK.
set -euo pipefail
cd "$(dirname "$0")/.."
target="${1:-windows}"
out="${2:-$PWD/Desktop/build}"
mkdir -p "$out"
sdk="${SDL_SDK:?set SDL_SDK to the extracted SDL2-2.32.10 directory}"
mingw="$sdk/x86_64-w64-mingw32"
blender -b -t 4 --python-exit-code 1 -P Desktop/models.py
python3 Desktop/atlas.py
common=(-std=c++20 -O2 -DNDEBUG -ISource/SeoulPlay Desktop/main.cpp)
case "$target" in
windows)
    zig="${ZIG_HOME:?set ZIG_HOME to the folder containing Zig 0.14.1}"
    "$zig/zig" c++ -target x86_64-windows-gnu -I"$mingw/include/SDL2" "${common[@]}" \
        "$mingw/lib/libSDL2.dll.a" -lopengl32 -Wl,--subsystem,windows -s -o "$out/SeoulPlay.exe"
    python3 Desktop/package.py "$out/SeoulPlay.exe" "$out/SeoulPlay-Windows.zip" --zig "$zig" --sdl "$sdk"
    ;;
linux)
    g++ -I"$mingw/include/SDL2" "${common[@]}" -pthread -l:libSDL2-2.0.so.0 -l:libGL.so.1 -o "$out/SeoulPlay"
    python3 Desktop/package.py "$out/SeoulPlay" "$out/SeoulPlay-Linux.zip"
    ;;
*) echo "expected windows or linux" >&2; exit 2 ;;
esac
