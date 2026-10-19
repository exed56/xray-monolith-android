#!/usr/bin/env bash
# Host side check of the on-device texture converter.
#
# Compiles src/utils/texprep/texture_convert.cpp (with astcenc, gli and bcdec)
# with the host compiler and runs tools/texprep_host_test.cpp against it. The
# point is to verify the converter without building the APK: the test checks the
# KTX1 container gli's loader reads back, the ASTC 4x4 payload layout of every
# mip level and the resulting colors for DXT1/3/5, BGRA8, L8 and A8 sources, and
# that broken or unknown DDS files are skipped instead of crashing the loader.
#
# Usage: bash tools/texprep_host_test.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CXX="${CXX:-g++}"
OUT="$(mktemp -d "${TMPDIR:-/tmp}/texprep_host_test.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT

if [ ! -d "$ROOT/Externals/astcenc/Source" ]; then
    echo "Externals/astcenc is missing: this check needs the astcenc sources." >&2
    exit 1
fi

INC=(
    -I"$ROOT/src/Layers/xrRenderGL"
    -I"$ROOT/src/utils/texprep"
    -I"$ROOT/Externals"
    -I"$ROOT/Externals/gli"
    -I"$ROOT/Externals/gli/external"
    -I"$ROOT/Externals/astcenc/Source"
)
# The ASTC encoder is CPU independent; build it generic for the host.
DEFS=(-DASTCENC_NEON=0 -DASTCENC_SSE=0 -DASTCENC_AVX=0 -DASTCENC_POPCNT=0 -DASTCENC_F16C=0)
CXXFLAGS=(-std=c++17 -O1 -w)

compile() # <source> <object>
{
    "$CXX" "${CXXFLAGS[@]}" "${INC[@]}" "${DEFS[@]}" -c "$1" -o "$2"
}

echo "* compiling astcenc and the converter (takes a minute)"
pids=()
for source in "$ROOT"/Externals/astcenc/Source/astcenc_*.cpp; do
    case "$source" in
        *astcenccli*) continue ;; # the command line tool is not part of libtexprep
    esac
    compile "$source" "$OUT/$(basename "${source%.cpp}").o" &
    pids+=($!)
done
compile "$ROOT/src/utils/texprep/texture_convert.cpp" "$OUT/texture_convert.o" &
pids+=($!)
compile "$ROOT/tools/texprep_host_test.cpp" "$OUT/texprep_host_test.o" &
pids+=($!)

status=0
for pid in "${pids[@]}"; do
    wait "$pid" || status=1
done
[ "$status" = 0 ] || { echo "compilation failed" >&2; exit 1; }

echo "* linking and running the checks"
"$CXX" -o "$OUT/texprep_host_test" "$OUT"/*.o
"$OUT/texprep_host_test"
