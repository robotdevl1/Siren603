#!/usr/bin/env bash
# A portable Linux build of Siren603 (the program on core603): built inside
# an Ubuntu 24.04 container and packaged to copy to any Linux with glibc
# 2.39 or newer (Bazzite, SteamOS, Fedora, Ubuntu 24.04...). SDL3 and the
# C++ runtime go inside the program; the window, sound, gamepads and the
# Vulkan driver are found at run time.
#
#   dist/Siren603/          the folder to copy (siren603, siren603.sh, siren603-log.sh, PLAY.txt, roms/)
#   dist/Siren603.tar.gz    the same in one file
#
# Usage: tools/build_ubuntu24.sh [--with-data [ZIP...]]
# CONTAINER_ENGINE=docker or podman to pick one.
#
# By default the package holds no part of the game: the player puts their
# eca zip in its roms/ (or gives it on the program's ROMs screen) and
# the program makes everything from it. --with-data also
# puts in this machine's data made from the ROMs (data/eca/: the
# unpacked ROMs and the logo; cache/eca/: the recompiler's list of
# blocks; roms/*.zip unpacked first when there is none): for the player's
# own machines only, never for sharing.
set -euo pipefail
cd "$(dirname "$0")/.."
WITH_DATA=0
if [ "${1:-}" = "--with-data" ]; then WITH_DATA=1; shift; fi
SET=eca

ENGINE="${CONTAINER_ENGINE:-}"
if [ -z "$ENGINE" ]; then
    for e in docker podman; do
        if command -v "$e" >/dev/null; then ENGINE="$e"; break; fi
    done
fi
[ -n "$ENGINE" ] || { echo "Docker or Podman is needed (or run ./build.sh for this machine only)."; exit 1; }
[ -f core/CMakeLists.txt ] || { echo "core603 is missing: git submodule update --init"; exit 1; }

# the ROMs are unpacked on this side (python3 is here for certain)
if [ $WITH_DATA = 1 ] && [ ! -f data/$SET/romset.json ]; then
    ZIPS=("$@")
    if [ ${#ZIPS[@]} -eq 0 ]; then for z in roms/*.zip; do [ -f "$z" ] && ZIPS+=("$z"); done; fi
    [ ${#ZIPS[@]} -gt 0 ] || { echo "Put your zip in roms/ (eca.zip)."; exit 1; }
    python3 core/tools/romtool.py --table tools/romsets.json "${ZIPS[@]}" -o data
fi

IMAGE=siren603-build:ubuntu24.04
echo "[container] preparing the build image ($ENGINE, $IMAGE)"
"$ENGINE" build -t "$IMAGE" - <<'IMG'
FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ cmake ninja-build python3 ca-certificates git pkg-config \
    libvulkan-dev glslc \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev \
    libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev libegl-dev \
    libpipewire-0.3-dev libpulse-dev libasound2-dev libudev-dev libdbus-1-dev libusb-1.0-0-dev \
    && rm -rf /var/lib/apt/lists/*
IMG

BUILD=build/ubuntu24
echo "[container] building"
"$ENGINE" run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp \
    -v "$PWD:/src:z" -w /src "$IMAGE" bash -c \
    "cmake -S . -B $BUILD -G Ninja -DCMAKE_BUILD_TYPE=Release -DD2_FETCH_SDL=ON -DCORE603_TESTS=OFF >/dev/null && ninja -C $BUILD siren603"

[ -f "$BUILD/siren603" ] || { echo "Nothing was built."; exit 1; }
OUT=dist/Siren603
echo "[package] $OUT"
rm -rf "$OUT"
mkdir -p "$OUT/roms"
cp "$BUILD/siren603" "$OUT/"
strip "$OUT/siren603" 2>/dev/null || true
if [ $WITH_DATA = 1 ]; then
    mkdir -p "$OUT/data/$SET"; cp data/$SET/* "$OUT/data/$SET/"
    # the recompiler's list of blocks, so the first run compiles them ahead
    if [ -f cache/$SET/blocks.bin ]; then mkdir -p "$OUT/cache/$SET"; cp cache/$SET/blocks.bin "$OUT/cache/$SET/"; fi
fi
cp tools/package/PLAY.txt tools/package/siren603.sh tools/package/siren603-log.sh core/assets/fonts/OFL-Outfit.txt "$OUT/"
chmod +x "$OUT/siren603.sh" "$OUT/siren603-log.sh" "$OUT/siren603"
tar -C dist -czf dist/Siren603.tar.gz Siren603
# shareable: nothing made from the game inside
if [ $WITH_DATA = 0 ]; then
    if tar tzf dist/Siren603.tar.gz | grep -E '/(data|cache)/|\.bin$|\.png$' ; then echo "error: game data in the package"; rm -f dist/Siren603.tar.gz; exit 1; fi
    if [ -f data/$SET/crom.bin ] && python3 - "$OUT/siren603" data/$SET/crom.bin <<'CHK'
import sys
exe = open(sys.argv[1], 'rb').read(); rom = open(sys.argv[2], 'rb').read()
# 64-byte pieces of the program ROM, every 64 KB, looked for in the program
hits = sum(1 for o in range(0, len(rom) - 64, 0x10000) if len(set(rom[o:o + 64])) > 8 and rom[o:o + 64] in exe)
sys.exit(0 if hits else 1)
CHK
    then echo "error: pieces of $SET's program ROM inside siren603"; rm -f dist/Siren603.tar.gz; exit 1; fi
    echo "[check] no game data in the package"
fi
echo
echo "Done: $OUT and dist/Siren603.tar.gz ($(du -h dist/Siren603.tar.gz | cut -f1))."
echo "On the other machine: unpack it anywhere and run ./siren603.sh (or add it to Steam)."
if command -v objdump >/dev/null; then
    echo "siren603 needs glibc $(objdump -T "$OUT/siren603" | grep -oE 'GLIBC_[0-9.]+' | sort -t. -k2,2n -k3,3n -u | tail -1 | cut -d_ -f2) or newer."
fi
