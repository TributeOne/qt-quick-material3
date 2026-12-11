# SPDX-License-Identifier: BSD-3-Clause
# The automated tests, run by CTest. They are found by their files, one directory per part
# of the module (tests/auto/<part>/); no list in this file changes when a test is added.
#
#   tst_<name>.cpp   a Qt Test program of its own: the target tst_<part>_<name> and the
#                    CTest entry <part>/<name>
#   tst_<name>.qml   a Qt Quick Test file, run by the one runner program Material3QuickTests
#                    (quicktestmain.cpp), which selects the style Material3 and no fallback
#                    style: the CTest entry <part>/<name>.qml
find_package(Qt6 6.8 REQUIRED COMPONENTS Test QuickTest)

file(GLOB cpp_tests CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/*/tst_*.cpp")
foreach(file IN LISTS cpp_tests)
    get_filename_component(part "${file}" DIRECTORY)
    get_filename_component(name "${file}" NAME_WE)
    string(REGEX REPLACE "^tst_" "" name "${name}")
    set(target tst_${part}_${name})
    qt_add_executable(${target} "${file}")
    target_link_libraries(${target} PRIVATE Qt6::Test Material3::Material3)
    add_test(NAME ${part}/${name} COMMAND ${target})
endforeach()

qt_add_executable(Material3QuickTests quicktestmain.cpp)
target_link_libraries(Material3QuickTests PRIVATE
    Qt6::QuickTest Qt6::QuickControls2 Material3::Material3)
# where the runner looks when it is started without -input
target_compile_definitions(Material3QuickTests PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

file(GLOB qml_tests CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/*/tst_*.qml")
set(qml_test_files "")
foreach(file IN LISTS qml_tests)
    get_filename_component(part "${file}" DIRECTORY)
    get_filename_component(name "${file}" NAME_WE)
    string(REGEX REPLACE "^tst_" "" name "${name}")
    add_test(NAME ${part}/${name}.qml
        COMMAND Material3QuickTests -input "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
    list(APPEND qml_test_files "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
endforeach()

# qmllint over the test files, which belong to no QML module and so get no lint target from
# Qt. Part of all_qmllint.
find_package(Qt6 6.8 REQUIRED COMPONENTS QmlTools)
add_custom_target(Material3QuickTests_qmllint
    COMMAND Qt6::qmllint -I "${MATERIAL3_QML_IMPORT_PATH}" ${qml_test_files}
    DEPENDS Material3 Material3plugin
    COMMENT "Running qmllint on the Qt Quick tests"
    VERBATIM
)
if(TARGET all_qmllint)
    add_dependencies(all_qmllint Material3QuickTests_qmllint)
endif()

# The check of the token singletons against the source, the CTest entry tokens/source
add_subdirectory("${PROJECT_SOURCE_DIR}/tools/token_reference" token_reference)
