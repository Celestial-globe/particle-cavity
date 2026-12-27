#!/bin/sh
# Needs MinGW-w64 (Linux: apt install g++-mingw-w64-x86-64, Windows: MSYS2)
set -e
cd "$(dirname "$0")/src"
P=x86_64-w64-mingw32-
command -v ${P}windres >/dev/null 2>&1 && RES=${P}windres || RES=windres
$RES app.rc app.o
${P}g++ -O2 -s -mwindows -fno-exceptions -fno-rtti -static -Wl,--no-insert-timestamp -Wall -Wno-misleading-indentation -Wno-missing-field-initializers \
  -o ../ParticleCavity.exe main.cpp app.o -ld3d11 -ldxgi -ldxguid -lwtsapi32 -lpsapi -lole32 -luuid
rm -f app.o
