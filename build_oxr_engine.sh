#!/usr/bin/env bash
# build_oxr_engine.sh — сборка второго движка (openxray) для APK.
#
# В APK едут два движка:
#   libxrEngine.so     — Monolith (Anomaly, GAMMA);
#   libxrEngine_oxr.so — openxray (Зов Припяти, Чистое небо, Тень Чернобыля,
#                         OpenXRay Gunslinger, Lost Alpha).
#
# Лаунчер выбирает движок по профилю игры: ключ «-engine monolith|oxr»
# (см. android/.../GameProfile.java). Выбор происходит в libmain.so,
# который подгружает движок динамически (src/xr_3da/main.cpp).
#
# Скрипт собирает openxray-android и копирует его движок в jniLibs порта
# под именем libxrEngine_oxr.so.
set -e

RED='\033[0.31m'; GREEN='\033[0.32m'; YELLOW='\033[1.33m'; NC='\033[0m'
# XR_MONOLITH_PORT: скрипт лежит в корне проекта, поэтому ROOT — его каталог
# (раньше был «каталог на уровень выше», из-за чего .so копировались не туда).
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OXR_DIR="${OXR_DIR:-$ROOT/../openxray-android}"
JNILIBS="$ROOT/android/app/src/main/jniLibs/arm64-v8a"
BUILD_DIR="$OXR_DIR/build/android"

export ANDROID_SDK_ROOT="${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}"
export ANDROID_NDK_ROOT="${ANDROID_NDK_ROOT:-$ANDROID_SDK_ROOT/ndk/27.0.12077973}"

if [ ! -d "$OXR_DIR" ]; then
    echo -e "${RED}Не найден исходник openxray: $OXR_DIR${NC}"
    echo -e "${YELLOW}Укажите путь переменной OXR_DIR.${NC}"
    exit 1
fi

echo -e "${YELLOW}Сборка движка openxray (для CoP / CS / SoC и модов)...${NC}"
cmake -S "$OXR_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24 \
    -DANDROID_STL=c++_shared \
    -DCMAKE_BUILD_TYPE=Release \
    -DXRAY_USE_LUAJIT=ON \
    -DXRAY_USE_GLES=ON \
    -DBUILD_SHARED_LIBS=ON \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
ninja -C "$BUILD_DIR"

# XR_MONOLITH_PORT: openxray-android складывает библиотеки не в build/android,
# а в bin/aarch64/Release (свой префикс вывода) — ищем в обоих местах.
ENGINE="$(find "$BUILD_DIR" "$OXR_DIR/bin" -name 'libxrEngine.so' -type f 2>/dev/null | head -1)"
if [ -z "$ENGINE" ]; then
    echo -e "${RED}Движок openxray не собран${NC}"
    exit 1
fi

mkdir -p "$JNILIBS"
cp -f "$ENGINE" "$JNILIBS/libxrEngine_oxr.so"
echo -e "${GREEN}Готово:${NC} $JNILIBS/libxrEngine_oxr.so"
ls -lh "$JNILIBS/libxrEngine_oxr.so"
