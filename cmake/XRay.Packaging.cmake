# XRay.Packaging.cmake
# Настройки упаковки и установки

if (ANDROID)
    # Для Android упаковка не требуется (APK собирается через Gradle)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install")
else()
    # Стандартная упаковка для десктопных платформ
    include(GNUInstallDirs)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install")
endif()
