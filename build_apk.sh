#!/usr/bin/env bash
# build_apk.sh — сборка APK для Android (arm64-v8a).
#
#   ./build_apk.sh              # пересобрать нативную часть и упаковать
#   ./build_apk.sh --no-native  # только упаковать (нативные .so уже собраны)
#
# Шаги:
#   1) native: build_android.sh собирает lib*.so в build/android
#   2) staging: нужные библиотеки копируются в android/app/src/main/jniLibs/arm64-v8a
#   3) gradle: android/ собирает APK (Java + ресурсы + нативные библиотеки)
#
# Gradle работает офлайн: дистрибутив 8.2 и зависимости уже лежат в
# ~/.gradle. Сеть не требуется.
set -e

RED='\033[0.31m'; GREEN='\033[0.32m'; YELLOW='\033[1;33m'; NC='\033[0m'
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT/build/android"
JNILIBS="$ROOT/android/app/src/main/jniLibs/arm64-v8a"
ABI=arm64-v8a

NO_NATIVE=0
ALLOW_PARTIAL=0
for a in "$@"; do
    case "$a" in
        --no-native) NO_NATIVE=1 ;;
        --allow-partial) ALLOW_PARTIAL=1 ;;
    esac
done

if [ "$NO_NATIVE" -eq 0 ]; then
    echo -e "${YELLOW}Сборка нативной части...${NC}"
    ( cd "$ROOT" && ./build_android.sh xrCore xrEngine main texprep )
fi

echo -e "${YELLOW}Подготовка jniLibs...${NC}"
mkdir -p "$JNILIBS"
rm -f "$JNILIBS"/*.so

collect() {
    # $1 — список файлов, каждый либо готовый .so, либо префикс имени
    for f in "$@"; do
        local found
        found=$(find "$BUILD_DIR" -name "$f" -type f 2>/dev/null | head -1)
        if [ -n "$found" ]; then
            cp -f "$found" "$JNILIBS/"
            echo "  + $(basename "$found")"
        fi
    done
}

# библиотеки движка
collect libxrCore.so libxrEngine.so libxrLuabind.so libxrLuaJIT.so libxrODE.so \
        libtexprep.so libmain.so
# сторонние
collect libSDL2.so libopenal.so libogg.so libvorbis.so libtheora.so \
        libc++_shared.so

if [ ! -f "$JNILIBS/libmain.so" ]; then
    if [ "$ALLOW_PARTIAL" = "1" ]; then
        echo -e "${YELLOW}Внимание: нет libmain.so — libxrEngine.so ещё не собран.${NC}"
        echo -e "${YELLOW}APK получится неполным (без движка).${NC}"
    else
        echo -e "${RED}Нет libmain.so — нативная часть не собрана${NC}"
        echo -e "${RED}(Для проверки упаковки: --allow-partial)${NC}"
        exit 1
    fi
fi

echo -e "${YELLOW}Сборка APK...${NC}"
cd "$ROOT/android"
# свои флаги (--no-native/--allow-partial) в gradle не передаём
./gradlew --offline assembleRelease

APK="$ROOT/android/app/build/outputs/apk/release/app-release.apk"
if [ -f "$APK" ]; then
    echo -e "${GREEN}Готово:${NC} $APK"
    ls -lh "$APK"
else
    echo -e "${RED}APK не собран${NC}"
    exit 1
fi
