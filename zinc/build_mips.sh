#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
# Settings for one computer, such as SF3500_TC, may go in build.local.sh, which
# Git ignores. Write them as NAME=${NAME:-value} so the environment still wins.
if [ -f "$ROOT/build.local.sh" ]; then
    . "$ROOT/build.local.sh"
fi
# The toolchain is not included: see "Building" in ../README.md.
TC_ROOT=${TC_ROOT:-${SF3500_TC:-}}
if [ -z "$TC_ROOT" ] && { [ -z "${MIPS_PREFIX:-}" ] || [ -z "${SYSROOT:-}" ]; }; then
    echo "Set SF3500_TC to the host directory of your SF3500 toolchain" >&2
    echo "(or set both MIPS_PREFIX and SYSROOT). See README.md." >&2
    exit 1
fi
ZINC_ROOT=${ZINC_ROOT:-$ROOT/../third_party/zinc-1.3}
ZINC_PLATFORM=${ZINC_PLATFORM:-$ROOT/platform/h.os-mips32r2-o32}
HOST_CC=${HOST_CC:-gcc}
MIPS_PREFIX=${MIPS_PREFIX:-$TC_ROOT/bin/mips-mti-linux-gnu-}
SYSROOT=${SYSROOT:-$TC_ROOT/mipsel-buildroot-linux-gnu/sysroot}
HW_ROOT=${HW_ROOT:-$ROOT/src/sf3500}
ORIGINAL_DATA=$ROOT/../Installer/ZombieAttack/Data
ENHANCED_DATA=$ROOT/assets
BUILD=$ROOT/build
DIST=$ROOT/dist/roms/ports
DATA_OUT=$DIST/zombieattack/data

mkdir -p "$BUILD" "$DIST/zombieattack"
rm -rf "$DATA_OUT"
mkdir -p "$DATA_OUT/classic" "$DATA_OUT/enhanced"

# ZC may name an already built Zinc compiler. Otherwise one is built here from
# the included source. It must be a 32-bit program, because the compiler takes
# its pointer size from the way it was built, so the host compiler needs -m32.
if [ -z "${ZC:-}" ]; then
    "$HOST_CC" -m32 -O2 -fomit-frame-pointer \
        "$ZINC_ROOT/bootstrap/zc.c" "$ZINC_ROOT/bootstrap/io.c" \
        -o "$BUILD/zc-host"
    ZC=$BUILD/zc-host
fi

# zc exits with status 0 even after a source error, so check its output and
# never leave an older generated file to be compiled by mistake.
rm -f "$BUILD/zombie_game.c"
"$ZC" \
    -I "$ZINC_PLATFORM" \
    -I "$ZINC_ROOT/lib" \
    -I "$ROOT/src" \
    -o "$BUILD/zombie_game.c" "$ROOT/src/zombie_game.zc" \
    > "$BUILD/zc.log" 2>&1 || { cat "$BUILD/zc.log"; exit 1; }
cat "$BUILD/zc.log"
if grep -q 'Error' "$BUILD/zc.log" || [ ! -s "$BUILD/zombie_game.c" ]; then
    echo "Zinc compilation failed" >&2
    exit 1
fi

MIPS_FLAGS="--sysroot=$SYSROOT -EL -mips32r2 -mtune=74kc -mabi=32 -mhard-float -mfp32 -mnan=legacy -G0 -O2 -fno-strict-aliasing -Wall"

"${MIPS_PREFIX}gcc" $MIPS_FLAGS -I "$ROOT/src" -I "$HW_ROOT" \
    -c "$BUILD/zombie_game.c" -o "$BUILD/zombie_game.o"
"${MIPS_PREFIX}gcc" $MIPS_FLAGS -I "$ROOT/src" -I "$HW_ROOT" \
    -c "$ROOT/src/zombie_host.c" -o "$BUILD/zombie_host.o"
"${MIPS_PREFIX}gcc" $MIPS_FLAGS -I "$HW_ROOT" \
    -c "$HW_ROOT/hwdisp.c" -o "$BUILD/hwdisp.o"
"${MIPS_PREFIX}gcc" $MIPS_FLAGS -I "$HW_ROOT" \
    -c "$HW_ROOT/hwaudio.c" -o "$BUILD/hwaudio.o"
"${MIPS_PREFIX}gcc" $MIPS_FLAGS -I "$HW_ROOT" \
    -c "$HW_ROOT/joykey.c" -o "$BUILD/joykey.o"

"${MIPS_PREFIX}gcc" $MIPS_FLAGS -o "$BUILD/zombie-attack.mipsel" \
    "$BUILD/zombie_game.o" "$BUILD/zombie_host.o" "$BUILD/hwdisp.o" \
    "$BUILD/hwaudio.o" "$BUILD/joykey.o" -ldl -lpthread

cp "$BUILD/zombie-attack.mipsel" "$DIST/zombieattack/"
cp "$ROOT/run.sh" "$ROOT/README.md" "$DIST/zombieattack/"
# The licence and credits travel with the program.
cp "$ROOT/../LICENSE" "$ROOT/../NOTICE.md" "$DIST/zombieattack/"
cp "$ROOT/Zombie Attack.sh" "$DIST/"
# TreeFrogUI shows art from .res/<launcher name without .sh>.png, not from the
# port folder. The collection tooling reads boxart.png in the port folder.
mkdir -p "$DIST/.res"
cp "$ROOT/../boxart.png" "$DIST/zombieattack/boxart.png"
cp "$ROOT/../boxart.png" "$DIST/.res/Zombie Attack.png"
# Keep the source game's data intact for Classic. Enhanced starts from the
# same baseline and overlays only the Zinc additions/replacements. The root
# data directory remains an Enhanced-compatible fallback for older launchers.
# The original sound samples are never packaged (see NOTICE.md), even if a
# local copy of them sits among the original data.
copy_original() {
    find "$ORIGINAL_DATA" -maxdepth 1 -type f ! -iname '*.wav' \
        -exec cp -a {} "$1/" \;
}
copy_original "$DATA_OUT/classic"
copy_original "$DATA_OUT/enhanced"
find "$ENHANCED_DATA" -maxdepth 1 -type f -exec cp -a {} "$DATA_OUT/enhanced/" \;
copy_original "$DATA_OUT"
find "$ENHANCED_DATA" -maxdepth 1 -type f -exec cp -a {} "$DATA_OUT/" \;
# The port's own sounds (tools/make_sounds.py). A player may add the originals
# to original-sounds/, which the package leaves empty so that an update never
# overwrites them.
cp "$ROOT/sounds/"*.wav "$DATA_OUT/classic/"
cp "$ROOT/sounds/enhanced/"*.wav "$DATA_OUT/enhanced/"
mkdir -p "$DATA_OUT/original-sounds"
cp "$ROOT/original-sounds.txt" "$DATA_OUT/original-sounds/README.txt"
chmod 755 "$DIST/zombieattack/run.sh" "$DIST/Zombie Attack.sh"

echo "built $DIST/zombieattack/zombie-attack.mipsel"
