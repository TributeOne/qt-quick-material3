# SPDX-License-Identifier: BSD-3-Clause
# The colors: the value type colorScheme (the baseline schemes and schemes computed from a
# seed color) and the singleton ElevationOverlay. Theme hands out the scheme in effect as
# Theme.colorScheme. Not for apps: colormath.h, the source's arithmetic with colors.

# The color library that computes a scheme from a seed color, a copy of Google's
# material-color-utilities (docs/decisions/0006). Its objects become part of the module.
if(NOT TARGET Material3ColorUtilities)
    add_subdirectory("${PROJECT_SOURCE_DIR}/third_party/material_color_utilities"
        "${PROJECT_BINARY_DIR}/third_party/material_color_utilities")
endif()

material3_add_part(
    SOURCES
        colorscheme.h colorscheme.cpp
        colormath.h colormath.cpp
        elevationoverlay.h elevationoverlay.cpp
    OBJECT_LIBRARIES Material3ColorUtilities
)
