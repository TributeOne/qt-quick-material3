# SPDX-License-Identifier: BSD-3-Clause
cmake_minimum_required(VERSION 3.21)
project(material3_capture LANGUAGES CXX)

# The Qt side of the comparison tool: loads the scenes of tools/compare/scenes, puts each into
# a state and writes its picture and its measure file.
#
# Two flavors:
#   styled  the default. The program sets the Material3 style. The target Material3::Material3
#           is the one of the build this directory is part of (add_subdirectory from the
#           repository root); standalone, the repository root is built into this build folder.
#   plain   with -DMATERIAL3_CAPTURE_PLAIN=ON. No style and no Qt Quick Controls; it runs only
#           scenes that need neither. This is the self-test of the tool, independent of the
#           state of the style.
#
# Standalone:
#   qt-cmake -S tools/compare/capture -B tools/compare/capture/build -G Ninja
#   qt-cmake -S tools/compare/capture -B tools/compare/capture/build-plain -G Ninja \
#       -DMATERIAL3_CAPTURE_PLAIN=ON

option(MATERIAL3_CAPTURE_PLAIN "Build the capture program without the Material3 style" OFF)
option(MATERIAL3_CAPTURE_TESTS "Build the self-test of the capture program" ${PROJECT_IS_TOP_LEVEL})

find_package(Qt6 6.9 REQUIRED COMPONENTS Quick Test)
qt_standard_project_setup(REQUIRES 6.9)

if(NOT MATERIAL3_CAPTURE_PLAIN AND NOT TARGET Material3::Material3)
    # Inside another project the library builds neither its tests nor its gallery.
    add_subdirectory(../../.. material3)
endif()

qt_add_executable(material3_capture
    src/animationdriver.h
    src/capturer.cpp
    src/capturer.h
    src/index.cpp
    src/index.h
    src/main.cpp
)

# One of the two hosts becomes the module's Host type.
if(NOT MATERIAL3_CAPTURE_PLAIN)
    set(material3_capture_host qml/styled/Host.qml)
else()
    set(material3_capture_host qml/plain/Host.qml)
endif()
set_source_files_properties(qml/Scene.qml PROPERTIES QT_RESOURCE_ALIAS Scene.qml)
set_source_files_properties(${material3_capture_host} PROPERTIES QT_RESOURCE_ALIAS Host.qml)

# How qmllint and the other QML tools find the module Material3 in the build directory: the
# dependency names its target, and Qt takes the URI and the import path from it.
set(material3_capture_dependencies "")
if(NOT MATERIAL3_CAPTURE_PLAIN)
    set(material3_capture_dependencies DEPENDENCIES TARGET Material3)
endif()

qt_add_qml_module(material3_capture
    URI Material3Compare
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml/Material3Compare"
    QML_FILES
        qml/Scene.qml
        ${material3_capture_host}
    ${material3_capture_dependencies}
)

# The scenes are loaded at run time and belong to no module, so no lint target exists for
# them by itself. material3_capture_scenes_qmllint lints the self-test scenes and, with the
# style, the scenes of the comparison and those of the series (tools/compose_reference/scenes);
# all_qmllint runs it too. Two self-test scenes are
# wrong on purpose and left out. The scenes are found by their directories: a scene is
# added by adding its file.
file(GLOB material3_capture_lint_files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/selftest/scenes/*/*.qml")
list(FILTER material3_capture_lint_files EXCLUDE REGEX "/selftest/(broken|warning)\\.qml$")
set(material3_capture_lint_paths -I "${CMAKE_CURRENT_BINARY_DIR}/qml")
set(material3_capture_lint_depends material3_capture)
if(NOT MATERIAL3_CAPTURE_PLAIN)
    file(GLOB material3_capture_scene_files CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/selftest/styled/*/*.qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/../scenes/*/*.qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../compose_reference/scenes/*/*.qml")
    # Two files of a folder whose names differ only by letter case are one file on a file
    # system that ignores case (the default on macOS and Windows): a checkout there loses one.
    set(material3_capture_seen "")
    foreach(file IN LISTS material3_capture_scene_files)
        string(TOLOWER "${file}" lower)
        if(lower IN_LIST material3_capture_seen)
            message(FATAL_ERROR "material3_capture: ${file} differs only by letter case from "
                "another file of its folder. Rename the helper type (README.md, Write a scene).")
        endif()
        list(APPEND material3_capture_seen "${lower}")
    endforeach()
    list(APPEND material3_capture_lint_files ${material3_capture_scene_files})
    list(APPEND material3_capture_lint_paths -I "${MATERIAL3_QML_IMPORT_PATH}")
    list(APPEND material3_capture_lint_depends Material3 Material3plugin)
endif()
# qmllint takes the directory it is run in as an import path, before those it is given
# (Qt 6.11, "qmllint": "The current directory, as well as the import paths for Qt's
# built-in types, are used as import paths by default"). Run in the build directory, it
# would lint against whatever module lies there: a folder Material3Compare left from an
# older layout of the output gave every scene a stale Scene type. So it runs in a directory
# of its own, which is made empty whenever the build is configured and in which the build
# writes nothing.
set(material3_capture_lint_directory "${CMAKE_CURRENT_BINARY_DIR}/scenes_qmllint")
file(REMOVE_RECURSE "${material3_capture_lint_directory}")
file(MAKE_DIRECTORY "${material3_capture_lint_directory}")
add_custom_target(material3_capture_scenes_qmllint
    COMMAND Qt6::qmllint ${material3_capture_lint_paths} ${material3_capture_lint_files}
    DEPENDS ${material3_capture_lint_depends}
    WORKING_DIRECTORY "${material3_capture_lint_directory}"
    COMMENT "Running qmllint on the scenes of the comparison"
    VERBATIM
)
if(TARGET all_qmllint)
    add_dependencies(all_qmllint material3_capture_scenes_qmllint)
endif()

# Qt::Test provides the synthesized pointer events (QTest::mouseMove, QTest::touchEvent).
# Qt::GuiPrivate provides QWindowSystemInterface: the program gives its window the focus
# inside the process, and drops the desktop's reports of the application state there
# (QWindowSystemEventHandler). Since Qt 6.10 the private module is a package of its own;
# before, it comes with Qt6::Gui.
set(QT_NO_PRIVATE_MODULE_WARNING ON) # a tool of this repository, built with the Qt at hand
find_package(Qt6 6.9 QUIET OPTIONAL_COMPONENTS GuiPrivate)
if(NOT TARGET Qt6::GuiPrivate)
    message(FATAL_ERROR
        "material3_capture needs the private headers of Qt Gui (Qt6::GuiPrivate), which this "
        "Qt does not provide. Install the private development files of Qt Gui, or configure "
        "without MATERIAL3_BUILD_COMPARE.")
endif()
target_link_libraries(material3_capture PRIVATE Qt6::Quick Qt6::Test Qt6::GuiPrivate)
# The guard of the clipboard, which the test programs share (tests/shared/clipboardkeeper.h)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/shared/clipboardkeeper.cmake")
target_link_libraries(material3_capture PRIVATE material3_clipboardkeeper)
# and the switch for Qt's garbage collector (tests/shared/wholecollection.cpp)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/shared/wholecollection.cmake")
target_link_libraries(material3_capture PRIVATE material3_wholecollection)

if(NOT MATERIAL3_CAPTURE_PLAIN)
    find_package(Qt6 6.9 REQUIRED COMPONENTS QuickControls2)
    target_link_libraries(material3_capture PRIVATE Qt6::QuickControls2 Material3::Material3)
    target_compile_definitions(material3_capture PRIVATE MATERIAL3_CAPTURE_STYLED)
    message(STATUS "material3_capture: styled flavor (Material3::Material3)")
else()
    message(STATUS "material3_capture: plain flavor (no style)")
endif()

if(MATERIAL3_CAPTURE_TESTS AND NOT CMAKE_CROSSCOMPILING)
    # The test runs the program, so it is the same for both flavors.
    if(PROJECT_IS_TOP_LEVEL)
        # Standalone only: inside another project, testing is switched on at its root.
        enable_testing()
    endif()
    qt_add_executable(tst_material3_capture tests/tst_capture.cpp)
    target_link_libraries(tst_material3_capture PRIVATE Qt6::Gui Qt6::Test)
    target_compile_definitions(tst_material3_capture PRIVATE
        CAPTURE_PROGRAM="$<TARGET_FILE:material3_capture>"
        SELFTEST_SCENES="${CMAKE_CURRENT_SOURCE_DIR}/selftest/scenes"
        SELFTEST_STYLED_SCENES="${CMAKE_CURRENT_SOURCE_DIR}/selftest/styled"
    )
    if(NOT MATERIAL3_CAPTURE_PLAIN)
        # The scenes of selftest/styled need the style: the test skips them without it.
        target_compile_definitions(tst_material3_capture PRIVATE CAPTURE_STYLED)
    endif()
    add_dependencies(tst_material3_capture material3_capture)
    add_test(NAME material3_capture COMMAND tst_material3_capture)
endif()
