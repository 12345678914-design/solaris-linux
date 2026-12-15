cmake_minimum_required(VERSION 3.16)
project(titan-panel LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus)
find_package(Wayland REQUIRED)
find_package(LayerShellQt REQUIRED)

# titan-common ya está definido por el CMakeLists.txt principal
# find_dependency(Qt6)  # heredado

set(SOURCES
    src/main.cpp
    src/panel.cpp
    src/centro.cpp
    src/catalogo.cpp
    src/tareas.cpp
    src/iconos.cpp
    ../../apps/titan-desktop/src/config.cpp
)

# Compilar el protocolo wayland como C con símbolo visible (separado)
add_library(titan-panel-protocol STATIC
    src/wlr-foreign-toplevel-management-unstable-v1-protocol.c
)
set_source_files_properties(src/wlr-foreign-toplevel-management-unstable-v1-protocol.c
    PROPERTIES LANGUAGE CXX
)
target_include_directories(titan-panel-protocol PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

set(HEADERS
    src/panel.h
    src/centro.h
    src/catalogo.h
    src/tareas.h
    src/iconos.h
    src/wlr-foreign-toplevel-management-unstable-v1-client-protocol.h
)

add_executable(titan-panel ${SOURCES} ${HEADERS})

target_link_libraries(titan-panel PRIVATE
    IntiOS::titan-common
    titan-panel-protocol
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::DBus
    Wayland::Client
    LayerShellQt::Interface
)

target_include_directories(titan-panel PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../apps/titan-desktop/src
)

