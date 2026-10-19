# PreProjectInit.cmake
# Инициализация переменных и функций перед созданием проекта

function(calculate_xray_build_id OUTPUT_VAR)
    # Простой вычисление build_id на основе даты
    string(TIMESTAMP BUILD_ID "%Y%m%d")
    set(${OUTPUT_VAR} ${BUILD_ID} PARENT_SCOPE)
endfunction()
