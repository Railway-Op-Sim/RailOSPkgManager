#!/usr/bin/bash
set -euo pipefail

if [ ! -f "$PWD/src/railos_packager.cxx" ]; then
    echo "ERROR: This build script must be run from the source directory"
    exit 1
fi

QT_MINGW_CMAKE_DIR=$(ls -d C:/Qt/*/mingw_*/lib/cmake 2>/dev/null | sort -V | tail -n 1)
QT_TOOLS_BIN=$(ls -d C:/Qt/Tools/mingw*/bin 2>/dev/null | sort -V | tail -n 1)
QT_MINGW_BIN=$(ls -d C:/Qt/*/mingw_*/bin 2>/dev/null | sort -V | tail -n 1)

echo "Using $QT_MINGW_CMAKE_DIR for CMake prefix..."
echo "Using $QT_TOOLS_BIN for compilers..."
echo "Using $QT_MINGW_BIN for deployment..."

OUT_DIR="$PWD/RailOSPkgManager_Release"

#rm -rf "$PWD/build" "$OUT_DIR"

PATH="$QT_TOOLS_BIN:$PATH" \
CXX="$QT_TOOLS_BIN/g++.exe" \
CC="$QT_TOOLS_BIN/gcc.exe" \
cmake -B "$PWD/build" -G "MinGW Makefiles" \
  -DCMAKE_PREFIX_PATH="$QT_MINGW_CMAKE_DIR" \
  -DCMAKE_BUILD_TYPE=Release

cmake --build "$PWD/build"

mkdir -p "$OUT_DIR"
cp "$PWD/build/RailOSPkgManager.exe" "$OUT_DIR/"
"$QT_MINGW_BIN/windeployqt.exe" "$OUT_DIR/RailOSPkgManager.exe"
cp "$QT_MINGW_BIN"/libstdc++*.dll "$OUT_DIR/"
cp "$QT_MINGW_BIN"/libwinpthread*.dll "$OUT_DIR/"
cp "$PWD/release"/libcurl*.dll "$OUT_DIR/"
