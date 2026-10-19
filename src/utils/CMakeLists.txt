# src/utils/CMakeLists.txt
# Утилиты. На Android важен только texprep (libtexprep.so)

if (ANDROID)
    add_subdirectory(texprep)
endif()
