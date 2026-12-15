cmake_minimum_required(VERSION 3.16)
project(IntiOS VERSION 2.0.0 LANGUAGES CXX)

# Configuración global
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build types
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Opciones por app
option(BUILD_TITAN_COMMON     "Build titan-common library"     ON)
option(BUILD_TITAN_PANEL      "Build titan-panel"              ON)
option(BUILD_TITAN_FINDER     "Build titan-finder"             ON)
option(BUILD_TITAN_TERMINAL   "Build titan-terminal"           ON)
option(BUILD_TITAN_SHELL      "Build titan-shell"              ON)
option(BUILD_TITAN_SETTINGS   "Build titan-settings"           OFF)
option(BUILD_TITAN_FOTOS      "Build titan-fotos"              OFF)
option(BUILD_TITAN_MUSICA     "Build titan-musica"             OFF)
option(BUILD_TITAN_ACERCA     "Build titan-acerca"             OFF)
option(BUILD_TITAN_INSTALLER  "Build titan-installer"          OFF)
option(BUILD_TITAN_GREETER    "Build titan-greeter"            OFF)
option(BUILD_TITAN_DESKTOP    "Build titan-desktop"            OFF)
option(BUILD_TITAN_LIGERO     "Build titan-ligero"             OFF)
option(BUILD_TITAN_CALC       "Build titan-calc"               OFF)
option(BUILD_TITAN_CALENDAR   "Build titan-calendar"           OFF)
option(BUILD_TITAN_CLOCK      "Build titan-clock"              OFF)
option(BUILD_TITAN_VIDEO      "Build titan-video"              OFF)
option(BUILD_TITAN_MONITOR    "Build titan-monitor"            OFF)
option(BUILD_TITAN_BIENVENIDA "Build titan-bienvenida"         OFF)
option(BUILD_TITAN_POLKIT     "Build titan-polkit"             OFF)
option(BUILD_TITAN_TECLADO    "Build titan-teclado"            OFF)
option(BUILD_TITAN_THEME      "Build titan-theme"              OFF)
option(BUILD_WAYFIRE_TITAN    "Build wayfire-titan plugins"    OFF)

# Qt6 base
find_package(Qt6 REQUIRED COMPONENTS
    Core Gui Widgets Network DBus Qml Quick Svg Concurrent
    QuickControls2
)

# Subdirectorios en orden de dependencia
if(BUILD_TITAN_COMMON)
    add_subdirectory(apps/titan-common)
endif()

if(BUILD_TITAN_PANEL)
    add_subdirectory(apps/titan-panel)
endif()

if(BUILD_TITAN_FINDER)
    add_subdirectory(apps/titan-finder)
endif()

if(BUILD_TITAN_TERMINAL)
    add_subdirectory(apps/titan-terminal)
endif()

if(BUILD_TITAN_SHELL)
    add_subdirectory(apps/titan-shell)
endif()

# Para apps no migradas: mensaje informativo
if(BUILD_TITAN_SETTINGS OR BUILD_TITAN_FOTOS OR BUILD_TITAN_MUSICA OR
   BUILD_TITAN_ACERCA OR BUILD_TITAN_INSTALLER OR BUILD_TITAN_GREETER OR
   BUILD_TITAN_DESKTOP OR BUILD_TITAN_LIGERO OR BUILD_TITAN_CALC OR
   BUILD_TITAN_CALENDAR OR BUILD_TITAN_CLOCK OR BUILD_TITAN_VIDEO OR
   BUILD_TITAN_MONITOR OR BUILD_TITAN_BIENVENIDA OR BUILD_TITAN_POLKIT OR
   BUILD_TITAN_TECLADO OR BUILD_TITAN_THEME OR BUILD_WAYFIRE_TITAN)
    message(WARNING "Algunas apps no tienen CMakeLists.txt aún. Usa qmake para ellas.")
endif()

# Target alias para compilar todo
add_custom_target(apps ALL
    COMMAND ${CMAKE_COMMAND} -E echo "Targets disponibles:"
    COMMAND ${CMAKE_COMMAND} -E echo "  titan-common, titan-panel, titan-finder, titan-terminal, titan-shell"
)