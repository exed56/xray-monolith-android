#!/usr/bin/env bash
# build_android.sh - сборка X-Ray Monolith для Android (arm64-v8a)
#
#   ./build_android.sh              # пересобрать всё
#   ./build_android.sh xrCore       # только один таргет
#   ./build_android.sh -c           # только переконфигурировать
set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

export ANDROID_SDK_ROOT="${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}"
export ANDROID_NDK_ROOT="${ANDROID_NDK_ROOT:-$ANDROID_SDK_ROOT/ndk/27.0.12077973}"
BUILD_DIR="build/android"

if [ ! -d "$ANDROID_NDK_ROOT" ]; then
    echo -e "${RED}NDK не найден: $ANDROID_NDK_ROOT${NC}"
    exit 1
fi

TARGETS=()
for arg in "$@"; do
    case "$arg" in
        -c) CONFIGURE_ONLY=1 ;;
        *)  TARGETS+=("$arg") ;;
    esac
done
[ ${#TARGETS[@]} -eq 0 ] && TARGETS=(xrCore)

if [ ! -f "$BUILD_DIR/build.ninja" ] || [ -n "$CONFIGURE_ONLY" ]; then
    echo -e "${YELLOW}Конфигурация...${NC}"
    cmake -S . -B "$BUILD_DIR" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=arm64-v8a \
        -DANDROID_PLATFORM=android-24 \
        -DANDROID_STL=c++_shared \
        -DCMAKE_BUILD_TYPE=Release \
        -DXRAY_USE_LUAJIT=ON \
        -DXRAY_USE_GLES=ON \
        -DBUILD_SHARED_LIBS=ON
    [ -n "$CONFIGURE_ONLY" ] && exit 0
fi

FAILED=0
for t in "${TARGETS[@]}"; do
    echo -e "${YELLOW}Сборка $t...${NC}"
    if ninja -C "$BUILD_DIR" -k 0 "$t" 2>&1 \
        | grep -E "error:|fatal error:|FAILED:" \
        | sed "s|$PWD/||" | sort -u; then
        :
    fi
    ninja -C "$BUILD_DIR" "$t" >/dev/null 2>&1 || FAILED=1
done

if [ $FAILED -eq 0 ]; then
    echo -e "${GREEN}OK${NC}"
else
    echo -e "${RED}СБОЙ${NC}"
    exit 1
fi