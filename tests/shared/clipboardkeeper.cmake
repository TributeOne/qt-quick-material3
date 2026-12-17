# SPDX-License-Identifier: BSD-3-Clause
# The guard of the clipboard (clipboardkeeper.h) as the static library
# material3_clipboardkeeper, for the programs that change the clipboard: the capture program of
# the comparison (tools/compare/capture), also when it is built on its own, and the test
# programs (tests/auto). Whichever directory includes this file first defines the target; the
# others link it. Nothing of it goes into the shipped library.
if(NOT TARGET material3_clipboardkeeper)
    find_package(Qt6 6.9 REQUIRED COMPONENTS Gui)
    add_library(material3_clipboardkeeper STATIC
        "${CMAKE_CURRENT_LIST_DIR}/clipboardkeeper.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/clipboardkeeper.h"
    )
    target_include_directories(material3_clipboardkeeper PUBLIC "${CMAKE_CURRENT_LIST_DIR}")
    target_link_libraries(material3_clipboardkeeper PUBLIC Qt6::Gui)
endif()
