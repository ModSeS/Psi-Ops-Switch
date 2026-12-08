#!/usr/bin/env bash
# psiops-switch-deko.nro: the recompiled Russian Xbox build on Horizon, drawn with deko3d.
# Generated code (283 MB of C++) compiles with Clang for aarch64-none-elf; the SDK runtime and the host layer
# compile with devkitA64's GCC and link against libnx, deko3d and UAM (build-uam.sh first).
#
#   ./build.sh            incremental build
#   ./build.sh --clean    remove objects first
set -euo pipefail

REPO=$(cd "$(dirname "$0")/../../.." && pwd)
SDK=$REPO/reference/xbe-sdk-switch
GEN=$REPO/game/generated/switch/game
SW=$REPO/game/switch/headless
DK=$REPO/game/switch/deko3d
OUT=${OUT:-$REPO/game/out/switch/deko}
BUILD=$OUT/build
UAM=$OUT/uam
RT=$SDK/runtime
JOBS=${JOBS:-$(nproc)}

: "${DEVKITPRO:?source /etc/profile.d/devkit-env.sh first}"
[ -f "$GEN/x86_recomp_shared.h" ] || { echo "no generated code in $GEN"; exit 1; }
[ -f "$UAM/libuam.a" ] || { echo "no $UAM/libuam.a: run build-uam.sh first"; exit 1; }

[[ "${1:-}" == "--clean" ]] && rm -rf "$BUILD"
mkdir -p "$BUILD/gen" "$BUILD/host"

A64=$(cygpath -m "$DEVKITPRO/devkitA64")
NX=$(cygpath -m "$DEVKITPRO/libnx")
REPO_W=$(cygpath -m "$REPO")
SDK_W=$(cygpath -m "$SDK")
GEN_W=$(cygpath -m "$GEN")
SW_W=$(cygpath -m "$SW")
DK_W=$(cygpath -m "$DK")
OUT_W=$(cygpath -m "$OUT")
BUILD_W=$(cygpath -m "$BUILD")
UAM_W=$(cygpath -m "$UAM")
RT_W=$(cygpath -m "$RT")
H_W=$(cygpath -m "$SDK/harness")
GCC=$A64/bin/aarch64-none-elf-g++.exe
GCCVER=$("$GCC" -dumpversion)
CLANG=${CLANG:-clang++}

COMMON="-std=gnu++20 -O2 -g -fno-omit-frame-pointer -fPIE -ffunction-sections -fdata-sections \
        -fno-strict-aliasing -ffp-contract=off -D__SWITCH__"
CLANG_FLAGS="--target=aarch64-none-elf -mcpu=cortex-a57 $COMMON -fno-math-errno -w -nostdinc++ \
    -isystem $A64/aarch64-none-elf/include/c++/$GCCVER \
    -isystem $A64/aarch64-none-elf/include/c++/$GCCVER/aarch64-none-elf \
    -isystem $A64/aarch64-none-elf/include"
GCC_FLAGS="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft $COMMON -fexceptions \
    -DXBE_RAW_VERTICES=1 -DXBE_RENDER_THREAD=0 \
    -I$RT_W -I$GEN_W -I$SW_W -I$DK_W -I$H_W -I$H_W/compat \
    -I$UAM_W/src/source -I$UAM_W/src/mesa-imported -I$NX/include"

echo "generated: $GEN_W"
echo "objects:   $BUILD_W"
echo "uam:       $UAM_W/libuam.a"
echo "clang:     $CLANG"
echo "gcc:       $GCC ($GCCVER)"

# ---- generated code: one object per partition, rebuilt when the partition or the shared header is newer ----
export CLANG CLANG_FLAGS RT_W GEN_W BUILD_W JOBS
compile_gen() {
    local f=$1
    local o="$BUILD_W/gen/$(basename "$f" .cpp).o"
    if [ -f "$o" ] && [ "$o" -nt "$f" ] && [ "$o" -nt "$GEN_W/x86_recomp_shared.h" ]; then return 0; fi
    echo "gen $(basename "$f")"
    "$CLANG" $CLANG_FLAGS -I"$RT_W" -I"$GEN_W" -c "$f" -o "$o.tmp" && mv "$o.tmp" "$o"
}
export -f compile_gen
if ls "$GEN"/x86_recomp.*.cpp >/dev/null 2>&1; then
    printf '%s\n' "$GEN"/x86_recomp.*.cpp "$GEN"/x86_func_mapping.cpp |
        xargs -P "$JOBS" -I{} bash -c 'compile_gen "$@"' _ {}
else
    echo "no x86_recomp.*.cpp partitions"; exit 1
fi

# ---- host code: the portable SDK runtime, the Horizon app/input layer and the deko3d renderer ----
SRC=(
    "$RT/core/log.cpp"
    "$RT/cpu/dispatch.cpp"
    "$RT/gpu/shaders.cpp"
    "$RT/gpu/texture.cpp"
    "$RT/gpu/vertex.cpp"
    "$RT/kernel/boot.cpp"
    "$RT/kernel/crypto.cpp"
    "$RT/kernel/disc.cpp"
    "$RT/kernel/files.cpp"
    "$RT/kernel/memory.cpp"
    "$RT/kernel/objects.cpp"
    "$RT/kernel/ordinals.cpp"
    "$RT/kernel/rtl.cpp"
    "$RT/kernel/threads.cpp"
    "$RT/kernel/xboxkrnl.cpp"
    "$RT/xdk/bink.cpp"
    "$RT/xdk/crt_math.cpp"
    "$RT/xdk/d3d8.cpp"
    "$RT/xdk/dsound.cpp"
    "$RT/xdk/dsp_image.cpp"
    "$RT/xdk/xapi.cpp"
    "$RT/xdk/xnet.cpp"
    "$SW/app_switch.cpp"
    "$SW/menu_switch.cpp"
    "$SW/settings_switch.cpp"
    "$SW/switch_legal.cpp"
    "$SW/switch_audio.cpp"
    "$SW/switch_input.cpp"
    "$SW/hooks_switch.cpp"
    "$SW/newlib_hooks.cpp"
    "$SW/crash.cpp"
    "$SW/main.cpp"
    "$DK/deko3d_backend.cpp"
    "$DK/nv2a_glsl.cpp"
    "$DK/shader_cache.cpp"
    "$DK/ui_overlay.cpp"
)
for f in "${SRC[@]}"; do
    [ -f "$f" ] || { echo "missing source $f"; exit 1; }
done

export GCC GCC_FLAGS
compile_host() {
    local f=$1
    local o="$BUILD_W/host/$(echo "${f#/}" | tr / _ | sed 's/\.cpp$/.o/')"
    if [ -f "$o" ] && [ "$o" -nt "$f" ]; then return 0; fi
    echo "host $(basename "$f")"
    "$GCC" $GCC_FLAGS -c "$f" -o "$o.tmp" && mv "$o.tmp" "$o"
}
export -f compile_host
printf '%s\n' "${SRC[@]}" | xargs -P "$JOBS" -I{} bash -c 'compile_host "$@"' _ {}

# ---- link and wrap ----
{
    for o in "$BUILD"/host/*.o; do echo "\"$(cygpath -m "$o")\""; done
    for o in "$BUILD"/gen/*.o; do echo "\"$(cygpath -m "$o")\""; done
} > "$BUILD/objects.rsp"

"$GCC" -specs="$NX/switch.specs" -g -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE \
    -Wl,--gc-sections -Wl,-Map,"$OUT_W/psiops-switch-deko.map" \
    @"$BUILD_W/objects.rsp" "$UAM_W/libuam.a" -L"$NX/lib" -ldeko3d -lnx -o "$OUT_W/psiops-switch-deko.elf"

NACP="$OUT/psiops-switch-deko.nacp"
NRO="$OUT/psiops-switch-deko.nro"
# the 256x256 cover the homebrew menu shows; drawn from the title screen of this very build
ICON="$DK/icon.jpg"
"$DEVKITPRO/tools/bin/nacptool" --create "Psi-Ops" "Psi-Ops Switch port" "0.1" "$NACP" >/dev/null
"$DEVKITPRO/tools/bin/elf2nro" "$OUT_W/psiops-switch-deko.elf" "$NRO" --nacp="$NACP" --icon="$ICON" >/dev/null
ls -l "$NRO"
