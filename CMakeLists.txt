# AÑO: 2026 CREADOR: Ramírez León Christian Yael
# Estación Terrena CENTINELA II — versión C++ / Qt Quick (render en GPU)

cmake_minimum_required(VERSION 3.21)
project(CentinelaII VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilación" FORCE)
endif()

find_package(Qt6 6.7 REQUIRED COMPONENTS
    Core Gui Qml Quick QuickControls2 Quick3D SerialPort Concurrent)

qt_standard_project_setup(REQUIRES 6.7)

qt_add_executable(centinela src/main.cpp)

set(CENTINELA_SOURCES
    src/core/paths.h            src/core/paths.cpp
    src/core/configmanager.h    src/core/configmanager.cpp
    src/core/telemetria.h       src/core/telemetria.cpp
    src/core/telemetryhub.h     src/core/telemetryhub.cpp
    src/core/serialworker.h     src/core/serialworker.cpp
    src/ui/theme.h              src/ui/theme.cpp
    src/ui/backend.h            src/ui/backend.cpp
    src/ui/seriesstore.h        src/ui/seriesstore.cpp
    src/ui/trackstore.h         src/ui/trackstore.cpp
    src/ui/seriallogmodel.h     src/ui/seriallogmodel.cpp
    src/ui/polyline.h           src/ui/polyline.cpp
    src/ui/telemetryplot.h      src/ui/telemetryplot.cpp
    src/ui/maptrail.h           src/ui/maptrail.cpp
    src/ui/trajectorygeometry.h src/ui/trajectorygeometry.cpp
    src/ui/linesetgeometry.h    src/ui/linesetgeometry.cpp
    src/ui/tintimageprovider.h  src/ui/tintimageprovider.cpp
)

# Todos los .qml viven planos en la raíz del módulo "Centinela"
file(GLOB CENTINELA_QML RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(qml_file IN LISTS CENTINELA_QML)
    get_filename_component(qml_name "${qml_file}" NAME)
    set_source_files_properties("${qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${qml_name}")
endforeach()

qt_add_qml_module(centinela
    URI Centinela
    VERSION 1.0
    DEPENDENCIES QtQuick QtQuick3D
    QML_FILES ${CENTINELA_QML}
    SOURCES ${CENTINELA_SOURCES}
)

target_include_directories(centinela PRIVATE src/core src/ui)

# Carpeta raíz de datos: este mismo directorio (assets, models, mapas_satelite,
# extras, logs y config_centinela.json)
get_filename_component(CENTINELA_BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
target_compile_definitions(centinela PRIVATE
    CENTINELA_DEFAULT_BASE_DIR="${CENTINELA_BASE_DIR}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(centinela PRIVATE -Wall -Wextra)
endif()

target_link_libraries(centinela PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
    Qt6::Quick3D Qt6::SerialPort Qt6::Concurrent)

set_target_properties(centinela PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON)

# Lanzador de escritorio con rutas absolutas a esta carpeta: se puede copiar a
# ~/.local/share/applications (o al escritorio) y abre la app de forma nativa.
set(CENTINELA_EXE "${CMAKE_CURRENT_BINARY_DIR}/centinela")
set(CENTINELA_ICON "${CENTINELA_BASE_DIR}/assets/images/logo.png")
configure_file(packaging/centinela.desktop.in "${CENTINELA_BASE_DIR}/centinela.desktop" @ONLY)
file(CHMOD "${CENTINELA_BASE_DIR}/centinela.desktop"
     PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ WORLD_READ)
