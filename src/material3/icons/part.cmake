# SPDX-License-Identifier: BSD-3-Clause
# The icons: the type Icon, which draws an icon by its name, the table of the names
# (icontable.cpp, generated from the source's icons.dart and the .codepoints lists here by
# tools/icons/gen_icons.py) and the icon fonts themselves, resources of the module. The
# fonts, their .codepoints lists and the license text beside them
# (MaterialDesignIcons_LICENSE.txt) are files of Material Design icons, see
# THIRD_PARTY_NOTICES.md.
foreach(material3_icons_pin IN LISTS MATERIAL3_PIN_ICONS_SHA256)
    string(REGEX MATCH "^([^=]+)=([0-9a-f]+)$" material3_icons_match "${material3_icons_pin}")
    if(NOT material3_icons_match)
        message(FATAL_ERROR "Material3: '${material3_icons_pin}' in cmake/SourcePin.cmake is "
            "not '<file>=<SHA-256>'.")
    endif()
    set(material3_icons_file "${CMAKE_MATCH_1}")
    set(material3_icons_pinned_sha256 "${CMAKE_MATCH_2}")
    file(SHA256 "${CMAKE_CURRENT_LIST_DIR}/${material3_icons_file}" material3_icons_sha256)
    if(NOT material3_icons_sha256 STREQUAL material3_icons_pinned_sha256)
        message(FATAL_ERROR "Material3: icons/${material3_icons_file} is not the file pinned "
            "in cmake/SourcePin.cmake (SHA-256 ${material3_icons_sha256}).")
    endif()
endforeach()
foreach(material3_icons_file IN LISTS MATERIAL3_PIN_ICONS_FONT_FILES)
    if(NOT MATERIAL3_PIN_ICONS_SHA256 MATCHES "(^|;)${material3_icons_file}=")
        message(FATAL_ERROR "Material3: cmake/SourcePin.cmake has no SHA-256 of "
            "icons/${material3_icons_file}.")
    endif()
endforeach()

# Material Symbols Rounded (Theme.iconSet, decision 0038), only where it is asked for: the fonts
# are 1.8 MB of every app that links the library
set(material3_symbols_files "")
if(MATERIAL3_SYMBOLS_ROUNDED)
    set(material3_symbols_files ${MATERIAL3_PIN_SYMBOLS_FONT_FILES})
    foreach(material3_icons_file IN LISTS MATERIAL3_PIN_SYMBOLS_FONT_FILES)
        if(NOT ";${MATERIAL3_PIN_SYMBOLS_SHA256};" MATCHES ";${material3_icons_file}=([0-9a-f]+);")
            message(FATAL_ERROR "Material3: cmake/SourcePin.cmake has no SHA-256 of "
                "icons/${material3_icons_file}.")
        endif()
        set(material3_icons_pinned_sha256 "${CMAKE_MATCH_1}")
        file(SHA256 "${CMAKE_CURRENT_LIST_DIR}/${material3_icons_file}" material3_icons_sha256)
        if(NOT material3_icons_sha256 STREQUAL material3_icons_pinned_sha256)
            message(FATAL_ERROR "Material3: icons/${material3_icons_file} is not the file pinned "
                "in cmake/SourcePin.cmake (SHA-256 ${material3_icons_sha256}).")
        endif()
    endforeach()
endif()

material3_add_part(
    SOURCES icondata.h icondata.cpp icontable_p.h icontable.cpp symboltable.cpp
    QML_FILES Icon.qml
    RESOURCES ${MATERIAL3_PIN_ICONS_FONT_FILES} ${material3_symbols_files}
)

# Four CTest entries, all scripts of tools/icons/ (see its README.md):
# icons/symbols: symboltable.cpp is what its generator writes. Needs nothing from outside.
# icons/lists: the table and the reviewed lists agree and have the pinned numbers. Needs
# nothing from outside.
# icons/table: icontable.cpp is what the generator writes from the source at
# MATERIAL3_SOURCE_DIR. Skipped when that directory is not given.
# icons/drawings: the lists are what a measurement against the original's icon font gives.
# Skipped without MATERIAL3_SOURCE_DIR; the script skips itself without the font, which
# the environment variable MATERIAL3_SOURCE_ICON_FONT names when the test runs, and
# without its Python package.
if(MATERIAL3_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    find_package(Python3 COMPONENTS Interpreter)
    set(material3_icons_tools "${PROJECT_SOURCE_DIR}/tools/icons")

    set(material3_icons_skip "")
    if(NOT Python3_Interpreter_FOUND)
        set(material3_icons_skip "no Python 3 interpreter was found")
    endif()
    if(material3_icons_skip)
        add_test(NAME icons/lists
            COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: ${material3_icons_skip}")
        add_test(NAME icons/symbols
            COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: ${material3_icons_skip}")
    else()
        add_test(NAME icons/lists
            COMMAND Python3::Interpreter "${material3_icons_tools}/check_lists.py")
        add_test(NAME icons/symbols
            COMMAND Python3::Interpreter "${material3_icons_tools}/gen_symbols.py" --check)
    endif()

    if(NOT MATERIAL3_SOURCE_DIR)
        set(material3_icons_skip "MATERIAL3_SOURCE_DIR is not set")
    endif()
    if(material3_icons_skip)
        add_test(NAME icons/table
            COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: ${material3_icons_skip}")
        add_test(NAME icons/drawings
            COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: ${material3_icons_skip}")
    else()
        add_test(NAME icons/table
            COMMAND Python3::Interpreter "${material3_icons_tools}/gen_icons.py"
                --check "${MATERIAL3_SOURCE_DIR}")
        add_test(NAME icons/drawings
            COMMAND Python3::Interpreter "${material3_icons_tools}/check_drawings.py"
                "${MATERIAL3_SOURCE_DIR}")
    endif()
    set_tests_properties(icons/lists icons/symbols icons/table icons/drawings
        PROPERTIES SKIP_REGULAR_EXPRESSION "^Skipped: ")
    # what check_drawings.py exits with when it skips itself
    set_tests_properties(icons/drawings PROPERTIES SKIP_RETURN_CODE 77)
endif()
