# SPDX-License-Identifier: BSD-3-Clause
# The shapes of Material 3 Expressive as geometry: for C++ code RoundedPolygon, a polygon with
# rounded corners as cubic curves (roundedpolygon.h, cubicbezier.h), and Morph, the way from
# one to another (morph.h); MaterialShapes, the catalog of the 35 shapes, for QML their names;
# the type MaterialShape, an item that fills one of them, with materialshapeborder.h, where its
# curves lie in a rectangle, and the type its QML file reads that through (not for apps).
# shapepoint_p.h is the arithmetic of a point, for the files of this part only. The item
# draws with Qt Quick Shapes.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES
        cubicbezier.h cubicbezier.cpp
        shapepoint_p.h
        roundedpolygon.h roundedpolygon.cpp
        morph.h morph.cpp
        materialshapes.h materialshapes.cpp
        materialshapeborder.h materialshapeborder.cpp
    QML_FILES MaterialShape.qml
    QML_DEPENDENCIES QtQuick.Shapes
    # a shape is the original's digit by digit (cubicbezier.cpp)
    NO_FP_CONTRACT_SOURCES
        cubicbezier.cpp
        roundedpolygon.cpp
        morph.cpp
        materialshapes.cpp
        materialshapeborder.cpp
)
