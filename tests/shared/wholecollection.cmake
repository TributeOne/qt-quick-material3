# SPDX-License-Identifier: BSD-3-Clause
# The switch for Qt's garbage collector (wholecollection.cpp) as the object library
# material3_wholecollection, for the test programs (tests/auto) and the capture program of the
# comparison (tools/compare/capture). An object library, since nothing calls into the file: out
# of a static library the linker would leave it out. Nothing of it goes into the shipped library.
if(NOT TARGET material3_wholecollection)
    find_package(Qt6 6.9 REQUIRED COMPONENTS Core)
    add_library(material3_wholecollection OBJECT "${CMAKE_CURRENT_LIST_DIR}/wholecollection.cpp")
    target_link_libraries(material3_wholecollection PUBLIC Qt6::Core)
endif()
