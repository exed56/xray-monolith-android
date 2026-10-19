# X-Ray Monolith Android Port

Это Android-порт движка X-Ray Monolith (STALKER Anomaly 1.5.3), основанный на опыте портирования OpenXRay на Android.

## Быстрый старт

### Требования
- Android SDK (compileSdk 34)
- Android NDK 27.0.12077973
- CMake 3.22.1
- Java 17
- Gradle

### Сборка

```bash
# Клонируем репозиторий
git clone https://github.com/themrdemonized/xray-monolith.git
cd xray-monolith

# Переключаемся на ветку Android
git checkout android

# Собираем APK
cd android
./gradlew assembleDebug
```

### Установка на устройство

```bash
adb install app/build/outputs/apk/debug/app-debug.apk
```

## Структура проекта

```
xray-monolith/
├── android/              # Android-приложение (Gradle)
│   ├── app/              # Модуль приложения
│   │   ├── src/          # Исходный код Java/Kotlin
│   │   └── build.gradle  # Конфигурация сборки
│   └── build.gradle      # Корневой Gradle-файл
├── src/                  # Исходный код движка (C++)
│   ├── xrCore/           # Ядро движка
│   ├── xrEngine/         # Движок
│   ├── xrGame/           # Игровая логика
│   ├── Layers/           # Слои рендеринга
│   │   ├── xrRender/     # Базовый рендер
│   │   ├── xrRenderGL/   # OpenGL ES рендер
│   │   └── xrRender_R2/  # Рендерер R2
│   └── ...
├── cmake/                # CMake модули
├── CMakeLists.txt        # Корневой CMakeLists.txt
├── build_android.sh      # Скрипт для сборки
└── docs/                 # Документация
    └── ANDROID_PORT.md   # План портирования
```

## Особенности порта

### Платформенный слой
- `src/xrCore/Platform.hpp` — кроссплатформенные макросы
- `src/xrCore/xrCore_platform_posix.h` — совместимость WinAPI с POSIX/Android

### Рендеринг
- OpenGL ES 3.2 через SDL2
- Перенесен из openxray-android (`Layers/xrRenderGL`)
- Поддержка ASTC/ETC2 текстур

### Оптимизации
- Стриминг текстур (TextureStreamer)
- Стриминг секторов
- Конвертация текстур в ASTC на устройстве (texprep)
- Авто-пресет по размеру ОЗУ

## Разработка

### Сборка для отладки
```bash
cd android
./gradlew assembleDebug
```

### Сборка релизной версии
```bash
cd android
./gradlew assembleRelease
```

### Очистка сборки
```bash
cd android
./gradlew clean
```

## Известные проблемы

1. **Рендер:** В данный момент используется базовый OpenGL ES рендер. Для полной поддержки всех эффектов Anomaly требуется дополнительная работа.
2. **Память:** Движок использует агрессивные оптимизации памяти, которые могут потребовать дополнительной настройки для Android.
3. **Производительность:** MT-версия движка может работать медленнее на некоторых устройствах из-за различий в планировщике потоков.

## Лицензия

X-Ray Monolith распространяется под лицензией MIT. Подробности см. в файле `LICENSE`.

## Ссылки

- [X-Ray Monolith](https://github.com/themrdemonized/xray-monolith)
- [OpenXRay Android](https://github.com/OpenXRay/xray-16)
- [STALKER Anomaly](https://www.stalker-anomaly.com/)
