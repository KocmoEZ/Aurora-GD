cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
if (APPLE AND NOT IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

project(AuroraMenu VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/Config.cpp
    src/ui/Draw.cpp
    src/ui/Hud.cpp
    src/ui/MenuPopup.cpp
    src/hooks/Gameplay.cpp
    src/hooks/Effects.cpp
    src/hooks/Entry.cpp
)

# Исходники в UTF-8 (в них есть русский текст)
if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
endif()

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Не задана переменная окружения GEODE_SDK (см. README.md)")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME})
