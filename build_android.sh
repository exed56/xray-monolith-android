#!/bin/bash
# build_android.sh - Сборка X-Ray Monolith для Android

set -e

# Цвета для вывода
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== X-Ray Monolith Android Build ===${NC}"

# Проверяем наличие Android SDK
if [ -z "$ANDROID_SDK_ROOT" ]; then
    echo -e "${RED}Error: ANDROID_SDK_ROOT not set${NC}"
    exit 1
fi

# Проверяем наличие Android NDK
if [ -z "$ANDROID_NDK_ROOT" ]; then
    echo -e "${RED}Error: ANDROID_NDK_ROOT not set${NC}"
    exit 1
fi

echo -e "${GREEN}Android SDK: $ANDROID_SDK_ROOT${NC}"
echo -e "${GREEN}Android NDK: $ANDROID_NDK_ROOT${NC}"

# Создаем директорию для сборки
mkdir -p build/android
cd build/android

# Конфигурируем проект
echo -e "${YELLOW}Configuring...${NC}"
cmake ../.. \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24 \
    -DANDROID_STL=c++_shared \
    -DCMAKE_BUILD_TYPE=Release \
    -DXRAY_USE_LUAJIT=ON \
    -DXRAY_USE_GLES=ON \
    -DBUILD_SHARED_LIBS=ON

# Собираем проект
echo -e "${YELLOW}Building...${NC}"
cmake --build . --config Release -j$(nproc)

echo -e "${GREEN}=== Build Complete ===${NC}"
echo -e "${GREEN}APK will be built via Gradle${NC}"
echo -e "${YELLOW}Run: cd android && ./gradlew assembleRelease${NC}"
