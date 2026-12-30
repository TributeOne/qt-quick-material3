# SPDX-License-Identifier: BSD-3-Clause
# The automated tests, run by CTest. They are found by their files, one directory per part
# of the module (tests/auto/<part>/); no list in this file changes when a test is added.
#
#   tst_<name>.cpp   a Qt Test program of its own: the target tst_<part>_<name> and the
#                    CTest entry <part>/<name>
#   tst_<name>.qml   a Qt Quick Test file, run by the one runner program Material3QuickTests
#                    (quicktestmain.cpp), which selects the style Material3 and no fallback
#                    style: the CTest entry <part>/<name>.qml
find_package(Qt6 6.9 REQUIRED COMPONENTS Test QuickTest GuiPrivate)

# The guard of the clipboard (tests/shared/clipboardkeeper.h): the tests that write the
# clipboard run only offscreen, and the programs that write it put back the clipboard of their
# start
include("${PROJECT_SOURCE_DIR}/tests/shared/clipboardkeeper.cmake")
# The switch for Qt's garbage collector, in every test program
include("${PROJECT_SOURCE_DIR}/tests/shared/wholecollection.cmake")

# A test program that skips as a whole because it needs a window that draws with the
# graphics card (with the platform plugin offscreen it has none) says so in its
# initTestCase with this text, verbatim: QSKIP(...) in C++, skip(...) in QML. CTest then
# shows it as skipped and not as passed. Qt Test prints the skip as the line
# "SKIP   : <test case>::initTestCase() <text>"; the expression also wants the totals with
# no failure after it, so that a QML test, whose functions run after a skip in
# initTestCase, still fails when one of them fails. A test that skips only some of its
# functions uses another text and stays passed.
set(MATERIAL3_WINDOW_SKIP_TEXT "needs a window that draws with the graphics card")
set(window_skip_expression
    "SKIP   : [^\n]*::initTestCase\\(\\) ${MATERIAL3_WINDOW_SKIP_TEXT}.*Totals: [0-9]+ passed, 0 failed")

# A test fails when a file of the style prints a TypeError or a ReferenceError, whatever its
# functions say: QML goes on after one with a value missing, so a test that does not look at
# that value passes. Asked of the whole output of the program, so also of what is printed
# between the functions and while the scenes go. CTest does this: a test program that is
# started by hand only prints the line.
set(qml_error_expression "/Material3/[^\n]*: (TypeError|ReferenceError)")

file(GLOB cpp_tests CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/*/tst_*.cpp")
foreach(file IN LISTS cpp_tests)
    get_filename_component(part "${file}" DIRECTORY)
    get_filename_component(name "${file}" NAME_WE)
    string(REGEX REPLACE "^tst_" "" name "${name}")
    set(target tst_${part}_${name})
    qt_add_executable(${target} "${file}")
    target_link_libraries(${target} PRIVATE Qt6::Test Material3::Material3 material3_clipboardkeeper
                          material3_wholecollection)
    # the swipeable list item's, the side sheet's and the app bar's touches at the times a test gives
    # (QWindowSystemInterface), the platform's menu, which the test of a native menu stands
    # in for (QPlatformTheme), and the on-screen keyboard of the search view's test
    # (QPlatformInputContext)
    if(target STREQUAL "tst_swipeablelistitem_swipeablelistitem"
       OR target STREQUAL "tst_sidesheet_sidesheetanimation"
       OR target STREQUAL "tst_appbar_sliverappbarmotion"
       OR target STREQUAL "tst_menu_menunative"
       OR target STREQUAL "tst_searchbar_searchanchoraccessible")
        target_link_libraries(${target} PRIVATE Qt6::GuiPrivate)
    endif()
    # touches on scroll views at the times a test gives (gesture/timedtouch.h)
    if(target MATCHES "^tst_(gesture_(draggedplace|releasevelocityofscrollviews)|tabs_tabbarview.*|carousel_carouselview.*)$")
        target_link_libraries(${target} PRIVATE Qt6::GuiPrivate)
    endif()
    # the on-screen keyboard of the text fields' test (QPlatformInputContext), and the window that
    # becomes active for the reason a test gives (QWindowSystemInterface)
    if(target MATCHES "^tst_textfield_(textfieldinputmethod|windowfocus)$")
        target_link_libraries(${target} PRIVATE Qt6::GuiPrivate)
    endif()
    # the keys of macOS in the test of a DropdownMenu (QPlatformTheme)
    if(target STREQUAL "tst_dropdownmenu_dropdownmenuaccessible")
        target_link_libraries(${target} PRIVATE Qt6::GuiPrivate)
    endif()
    # the gallery's own window, where the gallery is built; the test skips without it
    if(target STREQUAL "tst_gallery_gallery" AND MATERIAL3_BUILD_EXAMPLES)
        target_link_libraries(${target} PRIVATE Material3GalleryQml Material3GalleryQmlplugin)
        target_compile_definitions(${target} PRIVATE MATERIAL3_TEST_HAS_GALLERY)
    endif()
    # whether the library has the fonts of Material Symbols Rounded, which the tests of the icons
    # must not take from the library itself
    if(MATERIAL3_SYMBOLS_ROUNDED AND target MATCHES "^tst_(icons_icondata|animatedicon_playpause)$")
        target_compile_definitions(${target} PRIVATE MATERIAL3_TEST_HAS_SYMBOLS)
    endif()
    # the widths of Core Text that the system font's spacing is measured against
    if(APPLE AND target STREQUAL "tst_typography_systemtracking")
        target_link_libraries(${target} PRIVATE "-framework CoreText"
                              "-framework CoreFoundation")
    endif()
    add_test(NAME ${part}/${name} COMMAND ${target})
    set_tests_properties(${part}/${name} PROPERTIES
        FAIL_REGULAR_EXPRESSION "${qml_error_expression}"
        SKIP_REGULAR_EXPRESSION "${window_skip_expression}")
endforeach()

# Once more without the QML cache. What qmlcachegen has compiled to C++ says nothing where the
# interpreter finds no Math in a delegate that is the first one its engine makes, and an app
# may run without that code.
add_test(NAME motion/goneontheway_interpreted COMMAND tst_motion_goneontheway)
set_tests_properties(motion/goneontheway_interpreted PROPERTIES
    ENVIRONMENT "QML_DISABLE_DISK_CACHE=1"
    FAIL_REGULAR_EXPRESSION "${qml_error_expression}"
    SKIP_REGULAR_EXPRESSION "${window_skip_expression}")

qt_add_executable(Material3QuickTests quicktestmain.cpp)
target_link_libraries(Material3QuickTests PRIVATE
    Qt6::QuickTest Qt6::QuickControls2 Material3::Material3 material3_clipboardkeeper
    material3_wholecollection)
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
    set_tests_properties(${part}/${name}.qml PROPERTIES
        FAIL_REGULAR_EXPRESSION "${qml_error_expression}"
        SKIP_REGULAR_EXPRESSION "${window_skip_expression}")
    list(APPEND qml_test_files "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
endforeach()

# qmllint over the test files, which belong to no QML module and so get no lint target from
# Qt. Part of all_qmllint.
find_package(Qt6 6.9 REQUIRED COMPONENTS QmlTools)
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

# The counter gallery has the gallery's pages, in the same order and with the same fixed
# texts (tools/gallery_reference/check_pages.py). Needs only Python 3; without it the test
# says so and is skipped.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME gallery/pages
        COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/gallery_reference/check_pages.py")
else()
    add_test(NAME gallery/pages
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
endif()
set_tests_properties(gallery/pages PROPERTIES SKIP_REGULAR_EXPRESSION "^Skipped: ")

# The table of Material 3 Expressive in docs/expressive.md answers for every part of the module:
# each directory below src/material3 has a row with its status or is named as no component
# (tools/expressive_coverage/check_coverage.py, docs/decisions/0032). The second entry checks the
# check, with mistakes planted in copies of that file. Both need only Python 3.
if(Python3_Interpreter_FOUND)
    add_test(NAME expressive/coverage
        COMMAND Python3::Interpreter
            "${PROJECT_SOURCE_DIR}/tools/expressive_coverage/check_coverage.py")
    add_test(NAME expressive/coverageselftest
        COMMAND Python3::Interpreter
            "${PROJECT_SOURCE_DIR}/tools/expressive_coverage/check_coverage.py" --self-test)
else()
    add_test(NAME expressive/coverage
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
    add_test(NAME expressive/coverageselftest
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
endif()
set_tests_properties(expressive/coverage expressive/coverageselftest
    PROPERTIES SKIP_REGULAR_EXPRESSION "^Skipped: ")

# THIRD_PARTY_NOTICES.md lists every file whose head says that it is derived, and no file that is
# gone (tools/notices/check_notices.py). The second entry checks the check. Both need only
# Python 3.
if(Python3_Interpreter_FOUND)
    add_test(NAME notices/files
        COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/notices/check_notices.py")
    add_test(NAME notices/filesselftest
        COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/notices/check_notices.py" --self-test)
else()
    add_test(NAME notices/files
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
    add_test(NAME notices/filesselftest
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
endif()
set_tests_properties(notices/files notices/filesselftest
    PROPERTIES SKIP_REGULAR_EXPRESSION "^Skipped: ")

# The C++ that qmlcachegen has made of the QML of this build reads no value that not every way
# through its function has set (tools/compiled_qml/check_compiled_qml.py; "QML" in
# CONTRIBUTING.md). The second entry checks the check. Both need only Python 3. The form of that C++
# is Qt's own affair, and the check knows that of Qt 6.11: with another version the first entry could
# fail without a fault in the QML, so it is skipped.
if(Python3_Interpreter_FOUND)
    if(Qt6_VERSION MATCHES "^6\\.11\\.")
        add_test(NAME compiledqml/values
            COMMAND Python3::Interpreter
                "${PROJECT_SOURCE_DIR}/tools/compiled_qml/check_compiled_qml.py" "${PROJECT_BINARY_DIR}")
    else()
        add_test(NAME compiledqml/values
            COMMAND "${CMAKE_COMMAND}" -E echo
                "Skipped: the check knows the code of Qt 6.11 alone, this is ${Qt6_VERSION}")
    endif()
    add_test(NAME compiledqml/valuesselftest
        COMMAND Python3::Interpreter
            "${PROJECT_SOURCE_DIR}/tools/compiled_qml/check_compiled_qml.py" --self-test)
else()
    add_test(NAME compiledqml/values
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
    add_test(NAME compiledqml/valuesselftest
        COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
endif()
set_tests_properties(compiledqml/values compiledqml/valuesselftest
    PROPERTIES SKIP_REGULAR_EXPRESSION "^Skipped: ")
