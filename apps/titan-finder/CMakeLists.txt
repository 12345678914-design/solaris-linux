cmake_minimum_required(VERSION 3.16)
project(titan-finder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network DBus Qml Quick Svg Concurrent QuickControls2)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GIO REQUIRED gio-2.0)

# titan-common ya está definido por el CMakeLists.txt principal
find_dependency(Qt6)

set(SOURCES
    src/main.cpp
    src/Red.cpp
    src/FinderBackend.cpp
    src/Operaciones.cpp
    src/Explorador.cpp
    src/Etiquetas.cpp
)

set(HEADERS
    src/Red.h
    src/FinderBackend.h
)

qt6_add_resources(RESOURCES resources.qrc)

add_executable(titan-finder ${SOURCES} ${HEADERS} ${RESOURCES})

target_link_libraries(titan-finder PRIVATE
    IntiOS::titan-common
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::DBus
    Qt6::Qml
    Qt6::Quick
    Qt6::Svg
    Qt6::Concurrent
    Qt6::QuickControls2
    ${GIO_LIBRARIES}
)

target_include_directories(titan-finder PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GIO_INCLUDE_DIRS}
)

