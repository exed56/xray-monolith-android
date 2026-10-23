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
    # Движок (xrEngine/main) пока собирается не полностью, поэтому ошибки
    # отдельных таргетов не останавливают упаковку: в APK попадёт всё, что
    # собралось. Когда движок будет дописан, скрипт соберёт его целиком.
    ( cd "$ROOT" && ./build_android.sh xrCore texprep ) || true
    ( cd "$ROOT" && ./build_android.sh xrEngine main ) || \
        echo -e "${YELLOW}Внимание: движок (xrEngine/main) ещё не собирается полностью.${NC}"
fi

echo -e "${YELLOW}Подготовка jniLibs...${NC}"
mkdir -p "$JNILIBS"
# XR_MONOLITH_PORT: libxrEngine_oxr.so (движок openxray) собирается отдельным
# скриптом build_oxr_engine.sh — сохраняем его при очистке каталога.
OXR_ENGINE_KEEP="$JNILIBS/libxrEngine_oxr.so"
OXR_ENGINE_TMP=""
if [ -f "$OXR_ENGINE_KEEP" ]; then
    OXR_ENGINE_TMP="$(mktemp /tmp/libxrEngine_oxr.XXXXXX.so)"
    cp -f "$OXR_ENGINE_KEEP" "$OXR_ENGINE_TMP"
fi
rm -f "$JNILIBS"/*.so
if [ -n "$OXR_ENGINE_TMP" ]; then
    cp -f "$OXR_ENGINE_TMP" "$OXR_ENGINE_KEEP"
    rm -f "$OXR_ENGINE_TMP"
fi

# XR_MONOLITH_PORT: библиотеки лежат и в build/android, и в каталогах
# oxr_deps (SDL2, OpenAL, ogg/vorbis/theora собираются отдельно).
SEARCH_DIRS=("$JNILIBS" "$BUILD_DIR" "$ROOT/../oxr_deps" "$ROOT/../oxr_deps/sdl2-build" \
             "$ROOT/../oxr_deps/openal-soft-build" "$ROOT/../oxr_deps/ogg-build" \
             "$ROOT/../oxr_deps/vorbis-build/lib" "$ROOT/../oxr_deps/theora-build/lib" \
             "$ROOT/Externals" \
             "${ANDROID_NDK_HOME:-/home/lesad/Android/Sdk/ndk/27.0.12077973}/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android")

collect() {
    # $1 — список файлов, каждый либо готовый .so, либо префикс имени
    for f in "$@"; do
        local found=""
        for d in "${SEARCH_DIRS[@]}"; do
            [ -d "$d" ] || continue
            found=$(find "$d" -name "$f" -type f 2>/dev/null | head -1)
            [ -n "$found" ] && break
        done
        if [ -n "$found" ]; then
            # файл может уже лежать в jniLibs (например openxray-движок) —
            # тогда копировать его на себя нельзя
            if [ "$found" != "$JNILIBS/$(basename "$found")" ]; then
                cp -f "$found" "$JNILIBS/"
            fi
            echo "  + $(basename "$found")"
        else
            echo "  - $(basename "$f") НЕ НАЙДЕН"
        fi
    done
}

# библиотеки движка
# libxrEngine.so     — Monolith (Anomaly, GAMMA)
# libxrEngine_oxr.so — openxray (CoP, CS, SoC, Gunslinger, Lost Alpha);
#                       собирается скриптом build_oxr_engine.sh
collect libxrCore.so libxrEngine.so libxrEngine_oxr.so libxrLuabind.so libxrLuaJIT.so libxrODE.so \
        libtexprep.so libmain.so
# сторонние
# libtheora собирается статически (libtheora.a), .so не нужен.
collect libSDL2.so libopenal.so libogg.so libvorbis.so libvorbisfile.so \
        libc++_shared.so

# XR_MONOLITH_PORT: собранные с отладочной информацией (-g) библиотеки
# весят сотни мегабайт. Для APK символы не нужны — убираем их.
STRIP="${ANDROID_NDK_HOME:-/home/lesad/Android/Sdk/ndk/27.0.12077973}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip"
if [ -x "$STRIP" ]; then
    for so in "$JNILIBS"/*.so; do
        [ -f "$so" ] || continue
        before=$(stat -c%s "$so")
        "$STRIP" --strip-unneeded "$so" 2>/dev/null || "$STRIP" "$so" 2>/dev/null || true
        after=$(stat -c%s "$so")
        if [ "$before" != "$after" ]; then
            echo "  strip $(basename "$so"): $((before/1024/1024))M -> $((after/1024/1024))M"
        fi
    done
else
    echo -e "${YELLOW}llvm-strip не найден ($STRIP) — библиотеки останутся с отладочной информацией.${NC}"
fi

if [ ! -f "$JNILIBS/libmain.so" ]; then
    echo -e "${YELLOW}Внимание: нет libmain.so — libxrEngine.so ещё не собран.${NC}"
    echo -e "${YELLOW}APK получится неполным (без движка).${NC}"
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
