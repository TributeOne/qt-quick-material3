# SPDX-License-Identifier: BSD-3-Clause
cmake_minimum_required(VERSION 3.21)
project(Material3 VERSION 0.1 LANGUAGES CXX)

# Works on its own and inside another project:
#
#   add_subdirectory(qt-quick-material3)      # or FetchContent at a commit
#   target_link_libraries(myapp PRIVATE Material3::Material3)
#
# The QML module Material3 is a static library with a static QML plugin. Material3::Material3
# links both, which also registers the plugin, on every platform. It is a Qt Quick Controls
# style: the app selects it with QQuickStyle::setStyle("Material3") before it loads QML.

if(PROJECT_IS_TOP_LEVEL)
    set(material3_default_dev ON)
else()
    set(material3_default_dev OFF)
endif()
option(MATERIAL3_BUILD_TESTS "Build the automated tests (tests/auto)" ${material3_default_dev})
option(MATERIAL3_BUILD_EXAMPLES "Build the gallery app (examples/gallery)" ${material3_default_dev})
# The fonts of Theme.iconSet: Theme.MaterialSymbolsRounded, 1.8 MB in every app that links the
# library. An app that wants them sets it before it adds this project.
option(MATERIAL3_SYMBOLS_ROUNDED "Bring the fonts of Material Symbols Rounded (Theme.iconSet)"
    ${material3_default_dev})
# The Qt side of the image comparison against the original (tools/compare). Not built when
# cross-compiling: it runs on the machine that builds.
option(MATERIAL3_BUILD_COMPARE "Build the capture program of the image comparison (tools/compare/capture)"
    ${material3_default_dev})
# The list of the pipelines that Metal builds for the style (tools/pipelines). macOS only.
option(MATERIAL3_BUILD_PIPELINES "Build the tool that lists the style's Metal pipelines (tools/pipelines)"
    ${material3_default_dev})

# The versions of the sources this project is ported from
include(cmake/SourcePin.cmake)

find_package(Qt6 6.9 REQUIRED COMPONENTS Quick QuickControls2)
# A tool of the build only: qt_add_shaders() compiles the module's shaders with qsb. Nothing
# links the ShaderTools library.
find_package(Qt6 6.9 REQUIRED COMPONENTS ShaderTools)
qt_standard_project_setup(REQUIRES 6.9)

# Before any directory adds a test: CTest drops tests added while testing is off. The module
# (the check of the icon table) and the comparison tool (its self-test) add tests too.
if((MATERIAL3_BUILD_TESTS OR MATERIAL3_BUILD_COMPARE) AND NOT CMAKE_CROSSCOMPILING)
    enable_testing()
endif()

# The module ends up below one directory laid out like its URI (<path>/Material3), so that
# qmllint, the QML language server and qmlimportscanner find it with one path.
if(QT_QML_OUTPUT_DIRECTORY)
    set(MATERIAL3_QML_IMPORT_PATH "${QT_QML_OUTPUT_DIRECTORY}")
else()
    set(MATERIAL3_QML_IMPORT_PATH "${CMAKE_CURRENT_BINARY_DIR}/qml")
endif()
set(MATERIAL3_QML_IMPORT_PATH "${MATERIAL3_QML_IMPORT_PATH}" CACHE INTERNAL
    "Import path of the Material3 QML module in the build directory (for tooling and consumers)")

add_subdirectory(src/material3)

if(IOS AND (MATERIAL3_BUILD_TESTS OR MATERIAL3_BUILD_EXAMPLES))
    # Apple Development team ID (10 characters), the OU field of your signing certificate.
    # Leave empty to pick the team in Xcode (Signing & Capabilities) instead.
    set(MATERIAL3_DEVELOPMENT_TEAM "" CACHE STRING "Apple Development team ID for code signing")
endif()

if(MATERIAL3_BUILD_TESTS)
    if(CMAKE_CROSSCOMPILING)
        # The tests are console programs run by CTest on the machine that builds.
        message(STATUS "Material3: tests/auto is not built when cross-compiling")
    else()
        add_subdirectory(tests/auto)
    endif()
endif()
if(MATERIAL3_BUILD_EXAMPLES)
    add_subdirectory(examples/gallery)
endif()
if(MATERIAL3_BUILD_COMPARE AND NOT CMAKE_CROSSCOMPILING)
    # its self-test is switched on with -DMATERIAL3_CAPTURE_TESTS=ON
    add_subdirectory(tools/compare/capture)
endif()
if(MATERIAL3_BUILD_PIPELINES AND APPLE AND NOT CMAKE_CROSSCOMPILING)
    add_subdirectory(tools/pipelines)
endif()
