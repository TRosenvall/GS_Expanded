#!/bin/sh
# Builds tools/out/gs-shot, the windowless runner for checking the expanded
# build: mGBA 0.10.5's library from source (into tools/out, which git
# ignores), then gs-shot.c against it. Needs git, a C compiler, libpng and
# Python 3 (CMake is installed into a private environment under tools/out).
set -e
cd "$(dirname "$0")/../.."
out=tools/out
[ -x $out/venv/bin/cmake ] || { python3 -m venv $out/venv && $out/venv/bin/pip install --quiet cmake; }
[ -d $out/mgba-src ] || git clone --quiet --depth 1 --branch 0.10.5 https://github.com/mgba-emu/mgba.git $out/mgba-src
if [ ! -f $out/mgba-build/libmgba.a ]; then
  mkdir -p $out/mgba-build
  (cd $out/mgba-build && ../venv/bin/cmake ../mgba-src -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_SHARED=OFF -DBUILD_STATIC=ON -DBUILD_LIBRETRO=OFF -DBUILD_PERF=OFF \
    -DBUILD_TEST=OFF -DBUILD_SUITE=OFF -DBUILD_CINEMA=OFF -DBUILD_PYTHON=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF \
    -DBUILD_GLES3=OFF -DUSE_FFMPEG=OFF -DUSE_EPOXY=OFF -DUSE_LIBZIP=OFF -DUSE_MINIZIP=OFF -DUSE_LUA=OFF \
    -DUSE_SQLITE3=OFF -DUSE_DISCORD_RPC=OFF -DUSE_EDITLINE=OFF -DUSE_GDB_STUB=OFF -DUSE_ELF=OFF -DUSE_PNG=ON \
    -DUSE_ZLIB=ON -DM_CORE_GB=OFF -DUSE_DEBUGGERS=OFF -DENABLE_SCRIPTING=OFF > /dev/null && make -j4 > /dev/null)
fi
cc -O2 -o $out/gs-shot tools/gs-shot/gs-shot.c -I$out/mgba-src/include -I$out/mgba-build/include \
  $(libpng-config --cflags) $out/mgba-build/libmgba.a $(libpng-config --ldflags) -lz -framework Foundation
echo "built $out/gs-shot"
