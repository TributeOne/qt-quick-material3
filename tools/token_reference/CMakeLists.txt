# SPDX-License-Identifier: BSD-3-Clause
# The check of the token singletons (Durations, Easings, Springs, Shapes, Elevations,
# StateLayers) and of the text theme's geometry against the source. Included by tests/auto, so it is built and run with the
# tests only.
#
#   Material3TokenDump   prints the singletons and the text theme as JSON
#   tokens/source        the CTest entry: check_tokens.py compares that with the source in
#                        MATERIAL3_SOURCE_DIR. Without that directory the script answers
#                        with the code below and CTest reports the test as skipped.
qt_add_executable(Material3TokenDump dump_tokens.cpp)
target_link_libraries(Material3TokenDump PRIVATE Material3::Material3)

find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_Interpreter_FOUND)
    message(STATUS "Material3: no Python 3, the test tokens/source is not added")
    return()
endif()

add_test(NAME tokens/source
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/check_tokens.py"
        --dump "$<TARGET_FILE:Material3TokenDump>"
        --source "${MATERIAL3_SOURCE_DIR}"
)
set_tests_properties(tokens/source PROPERTIES SKIP_RETURN_CODE 77)
