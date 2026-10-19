# X-Ray Monolith Android Port

Android-порт движка **X-Ray Monolith** (X-Ray 1.6 / Modded Exes Edition) —
движка S.T.A.L.K.E.R. **Anomaly 1.5.3**.

Это отдельный репозиторий: история не связана с форком
`themrdemonized/xray-monolith`, изменения идут здесь.

Предыдущий опыт портирования — `openxray-android` (OpenXRay для
SoC/CS/CoP) — лежит в соседнем каталоге и используется как источник
решений для лаунчера, texprep, стриминга текстур и GL-бэкенда.

## Состояние

| Модуль | Статус |
|---|---|
| `libxrCore.so` | ✅ собирается под arm64-v8a |
| `libxrEngine.so` (весь движок: xrCDB, xrPhysics, xrSound, xrParticles, xrServerEntities, xrEngine, xrGame, слои рендера) | ⏳ компилируется, не слинкован |
| Слои рендера под GLES | ⏳ перенос из openxray-android |
| Точка входа `libmain.so`, Gradle/APK | ⏳ не начато |

Подробный план — [`docs/ANDROID_PORT.md`](docs/ANDROID_PORT.md).

## Требования

- Android SDK (compileSdk 34)
- Android NDK **27.0.12077973**
- CMake 3.22.1+
- Java 17
- Gradle 8.2 / AGP 8.2.2

## Сборка

```bash
git clone https://github.com/lesad710/xray-monolith-android.git
cd xray-monolith-android
git submodule update --init --recursive

# Собрать один модуль (быстрая проверка)
./build_android.sh xrCore

# Собрать всё
./build_android.sh
```

`build_android.sh` сам находит NDK в `$ANDROID_SDK_ROOT/ndk/27.0.12077973`
и конфигурирует CMake под `arm64-v8a` / API 24.

Только переконфигурировать:

```bash
./build_android.sh -c
```

## Установка на устройство

Когда появится APK:

```bash
adb install android/app/build/outputs/apk/debug/app-debug.apk
```

## Структура

```
xray-monolith-android/
├── android/              # Gradle-проект: лаунчер, touch-оверлей, texprep, ZIP, моды
├── src/                  # исходники движка
│   ├── xrCore/           # ядро: ФС, память, логи, математика
│   ├── xrCDB/            # коллизии (вендоренный OPCODE)
│   ├── xrPhysics/        # физика (ODE)
│   ├── xrSound/          # звук (OpenAL)
│   ├── xrParticles/      # частицы
│   ├── xrServerEntities/ # серверная часть, ALife
│   ├── xrEngine/         # движок: рендер, устройство, консоль
│   ├── xrGame/           # игровая логика, UI, AI
│   ├── Layers/           # xrAPI, xrRender (общий), xrRenderGL (GLES)
│   ├── Common/           # Platform.hpp / PlatformLinux.inl — слой Win32→POSIX
│   │   └── compat/       # заглушки windows.h, d3d9types.h, tbb/*
│   └── 3rd party/        # luabind (форк ForserX), luajit-2, tbb, ...
├── cmake/                # модули сборки
├── Externals/            # LuaJIT 2.1, gli, imgui, astcenc, ode, sse2neon
├── tools/                # вспомогательные скрипты
└── docs/                 # план порта
```

## Важные решения

**Весь движок — одна библиотека.** Модули X-Ray образуют циклические
зависимости (`xrEngine` ↔ `xrGame`, `xrPhysics` ↔ `xrServerEntities`).
На Windows это работало за счёт импортов между DLL; в ELF с
`-Wl,--no-undefined` — нет. Поэтому на Android всё слито в `libxrEngine.so`,
а `libxrCore.so` остаётся отдельной (базовой) библиотекой.

**Слой совместимости вместо тысяч правок.** `src/Common/compat/` перехватывает
`#include <windows.h>`, `<d3d9types.h>`, `<tbb/...>`; `PlatformLinux.inl`
поднимает типы Win32 и CRT-шимы MSVC.

**CRC32C нельзя подменять.** `crc32.cpp` считает CRC32C (полином Кастаньоли)
через ARM ACLE (`+crc`), а не табличным fallback с полиномом IEEE: полином
участвует в валидации `.db`-архивов и сейвов.

**LuaJIT — версия 2.1.** Вендоренный в monolith LuaJIT 2.0.4 вообще не имеет
бэкенда ARM64, то есть на телефоне работал бы только интерпретатором.
Взят форк OpenXRay (ветка `v2.1`) из `Externals/LuaJIT`.

**luabind — форк monolith.** `src/3rd party/luabind` (ForserX/luabind-latest)
добавляет `luabind::functor` и другое API, на котором написан весь
скриптовый слой. OpenXRay-версия из `Externals/luabind` не подходит.

## Лицензия

`License.txt` — исходный движок X-Ray принадлежит GSC Game World, изменения
разрешены **только для некоммерческого использования**. Сторонние библиотеки
в `Externals/` и `src/3rd party/` — под собственными лицензиями.
