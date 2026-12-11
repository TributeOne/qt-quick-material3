# SPDX-License-Identifier: BSD-3-Clause
# The text styles: the value types textStyle and textTheme, Typography, which builds the
# text theme of a platform, and the singleton TextLeading, which places the glyphs in their
# lines. Theme hands out the theme in effect as Theme.textTheme.
material3_add_part(
    SOURCES
        textstyle.h textstyle.cpp
        texttheme.h texttheme_p.h texttheme.cpp
        typography.h typography.cpp
        textleading.h textleading.cpp
)
