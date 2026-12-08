#!/usr/bin/env bash
# Builds equinox-genesis-plus-gx.nro inside the devkitPro container.
# The CMake build tree lives in a Docker volume (/build) because bind mounts on
# Windows are slow; only the final files are copied back to the repo.
set -euo pipefail

SRC=/src
BUILD=/build/switch
OUT="$SRC/build/docker"
JOBS="${JOBS:-$(nproc)}"
BUILD_TYPE="${BUILD_TYPE:-Release}"

git config --global --add safe.directory '*'

if [ ! -f "$SRC/extern/genesis-plus-gx/Makefile.libretro" ]; then
    echo "Submodules are missing. Run: git submodule update --init --recursive" >&2
    exit 1
fi

# SDL2 and SDL2_ttf come from devkitPro portlibs.
for pkg in switch-sdl2 switch-sdl2_ttf switch-freetype switch-libpng switch-bzip2 switch-zlib; do
    dkp-pacman -Q "$pkg" >/dev/null 2>&1 || dkp-pacman -S --noconfirm "$pkg"
done

# Genesis Plus GX core as a static library:
# extern/genesis-plus-gx/genesis_plus_gx_libretro_libnx.a
make -C "$SRC/extern/genesis-plus-gx" -f Makefile.libretro platform=libnx -j"$JOBS"
CORE_LIB="$SRC/extern/genesis-plus-gx/genesis_plus_gx_libretro_libnx.a"

cmake -S "$SRC" -B "$BUILD" \
    -DCMAKE_TOOLCHAIN_FILE=/opt/devkitpro/cmake/Switch.cmake \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE"     -DEQX_CORE_LIB="$CORE_LIB"
cmake --build "$BUILD" --target equinox-genesis-plus-gx_nro -j"$JOBS"

mkdir -p "$OUT"
cp "$BUILD/equinox-genesis-plus-gx.nro" "$OUT/equinox-genesis-plus-gx.nro"
cp "$BUILD/equinox-genesis-plus-gx.elf" "$OUT/equinox-genesis-plus-gx.elf"
echo "Done: build/docker/equinox-genesis-plus-gx.nro"
