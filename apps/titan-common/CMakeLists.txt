cmake_minimum_required(VERSION 3.16)
project(titan-common LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus Network)

# Library
add_library(titan-common STATIC
    ThemeManager.cpp
    ThemeManager.h
    TitanPrefs.cpp
    TitanPrefs.h
    TitanBinary.h
    TitanDesktopEntry.h
    TitanIconoApp.h
    TitanIconoSvg.h
    TitanPredeterminadas.h
    TitanRecientes.h
    TitanTinte.h
    TitanUsuario.h
    layershell.cpp
    layershell.h
)

target_include_directories(titan-common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(titan-common PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::DBus
    Qt6::Network
)

# Install headers
install(FILES
    ThemeManager.h
    TitanPrefs.h
    TitanBinary.h
    TitanDesktopEntry.h
    TitanIconoApp.h
    TitanIconoSvg.h
    TitanPredeterminadas.h
    TitanRecientes.h
    TitanTinte.h
    TitanUsuario.h
    layershell.h
    IntiVersion.h
    DESTINATION include/titan-common
)

# Alias para uso fácil
add_library(IntiOS::titan-common ALIAS titan-common)