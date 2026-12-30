# SPDX-License-Identifier: BSD-3-Clause
# The colors: the value type colorScheme (the baseline schemes and schemes computed from a
# seed color), the singleton ElevationOverlay and the type ImageSeed, the seed color of an image,
# with it as a function for C++ code (imageseedcolor.h). Theme hands out the scheme in effect as
# Theme.colorScheme. Not for apps: colormath.h, the source's arithmetic with colors;
# colorquantizer.h, the colors of an image, and colorscore.h, which of them is the seed.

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
        colorquantizer.h colorquantizer.cpp
        colorscore.h colorscore.cpp
        imageseedcolor.h imageseedcolor.cpp
        imageseed.h imageseed.cpp
    OBJECT_LIBRARIES Material3ColorUtilities
    # the colors of an image are the source's, bit by bit (colorquantizer.cpp)
    NO_FP_CONTRACT_SOURCES colorquantizer.cpp colorscore.cpp imageseedcolor.cpp
)
