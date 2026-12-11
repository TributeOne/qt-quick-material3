# SPDX-License-Identifier: BSD-3-Clause
# material-color-utilities, C++ (Apache-2.0, see LICENSE in this directory): a copy of the
# upstream sources, see ../README.md. Upstream has no CMake files; this one belongs to the
# qt-quick-material3 project.
#
# An object library: the module Material3 takes the objects into its own static library,
# so an app that links Material3::Material3 gets them without another library to link
# (src/material3/color/part.cmake).

file(GLOB material3_color_utilities_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cpp/*/*.cc" "${CMAKE_CURRENT_SOURCE_DIR}/cpp/*/*.h")

add_library(Material3ColorUtilities OBJECT ${material3_color_utilities_sources})
# The sources include their headers as "cpp/<directory>/<file>.h". SYSTEM, so that the code
# of this project that includes them does not get their warnings.
target_include_directories(Material3ColorUtilities SYSTEM PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>")
target_compile_features(Material3ColorUtilities PUBLIC cxx_std_17)
set_target_properties(Material3ColorUtilities PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
    # no Qt in here
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
)

if(MSVC)
    # Code of another project: its warnings are not ours to fix.
    target_compile_options(Material3ColorUtilities PRIVATE /w)
else()
    target_compile_options(Material3ColorUtilities PRIVATE -w)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    # Do not let the compiler fuse a multiplication and an addition into one operation
    # (which arm64 compilers do by default): it changes the last bit of a result, and the
    # colors are tested to be those of the Dart implementation, which does not fuse.
    target_compile_options(Material3ColorUtilities PRIVATE -ffp-contract=off)
endif()
