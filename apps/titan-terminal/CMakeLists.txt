cmake_minimum_required(VERSION 3.16)
project(titan-terminal LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Qml Quick Network DBus Svg)

# titan-common ya está definido por el CMakeLists.txt principal
find_dependency(Qt6)

set(SOURCES
    src/main.cpp
)

qt6_add_resources(RESOURCES resources.qrc)

add_executable(titan-terminal ${SOURCES} ${RESOURCES})

target_link_libraries(titan-terminal PRIVATE
    IntiOS::titan-common
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::Network
    Qt6::DBus
    Qt6::Svg
)

