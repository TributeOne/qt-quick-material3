# SPDX-License-Identifier: BSD-3-Clause
# The type ShaderWarmup, which lets the first picture of a window draw once in every way in
# which the style draws. ShaderWays (not for apps) is one of each; tools/pipelines checks that
# none is missing.
material3_add_part(
    SOURCES shaderwarmup.h shaderwarmup.cpp
    QML_FILES ShaderWays.qml
)
