# SPDX-License-Identifier: BSD-3-Clause
# The shadow of a surface at an elevation: the type ElevationShadow. physicalshadow.h has
# the numbers of the engine's shadow, ShadowLayers (the inside of ElevationShadow, not for
# apps) turns them into what elevationshadow.frag draws.
material3_add_part(
    SOURCES physicalshadow.h physicalshadow.cpp shadowlayers.h shadowlayers.cpp
    QML_FILES ElevationShadow.qml
    SHADERS elevationshadow.frag
)
