cmake_minimum_required(VERSION 3.16)
project(titan-shell LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core Gui Widgets Network DBus Qml Quick Svg Concurrent
    QuickControls2
)
find_package(Wayland REQUIRED)
find_package(LayerShellQt REQUIRED)

# titan-common ya está definido por el CMakeLists.txt principal
find_dependency(Qt6)

set(SOURCES
    src/main.cpp
    src/BandejaSistema.cpp
    src/ShellBackend.cpp
    src/WindowTracker.cpp
    src/DockModel.cpp
    src/LauncherBackend.cpp
    src/DesktopBackend.cpp
    src/WayfireIpc.cpp
    src/AsistenteAcople.cpp
    src/ColaApps.cpp
    src/Mpris.cpp
    src/Portapapeles.cpp
    ../../apps/titan-greeter/src/Usuarios.cpp
    ../../apps/titan-panel/src/tareas.cpp
    ../../apps/titan-panel/src/wlr-foreign-toplevel-management-unstable-v1-protocol.c
)

set(HEADERS
    src/ShellBackend.h
    src/Portapapeles.h
    src/WindowTracker.h
    src/DockModel.h
    src/LauncherBackend.h
    src/DesktopBackend.h
    src/WayfireIpc.h
    src/AsistenteAcople.h
    src/IconosTema.h
    src/BandejaSistema.h
    src/ColaApps.h
    src/Mpris.h
    ../../apps/titan-greeter/src/Usuarios.h
    ../../apps/titan-common/ThemeManager.h
    ../../apps/titan-common/TitanPrefs.h
    ../../apps/titan-common/TitanBinary.h
    ../../apps/titan-common/TitanDesktopEntry.h
    ../../apps/titan-common/TitanIconoApp.h
    ../../apps/titan-panel/src/tareas.h
    ../../apps/titan-panel/src/wlr-foreign-toplevel-management-unstable-v1-client-protocol.h
)

qt6_add_resources(RESOURCES resources.qrc)

add_executable(titan-shell ${SOURCES} ${HEADERS} ${RESOURCES})

target_link_libraries(titan-shell PRIVATE
    IntiOS::titan-common
    titan-panel-protocol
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
    Wayland::Client
    LayerShellQt::Interface
)

target_include_directories(titan-shell PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../apps/titan-greeter/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../apps/titan-panel/src
    ${CMAKE_CURRENT_SOURCE_DIR}/../../apps/titan-common
    /usr/include/qt6/QtGui/6.12.1/QtGui
)

target_compile_definitions(titan-shell PRIVATE
    QT_DISABLE_DEPRECATED_BEFORE=0x060000
)

