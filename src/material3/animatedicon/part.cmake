# SPDX-License-Identifier: BSD-3-Clause
# The animated icons: the type AnimatedIcon, which draws one at a progress, and AnimatedIcons,
# their names. Not for apps: AnimatedIconFrame (animatediconframe.h), what is drawn at a
# progress, as functions and for the item's QML file. The data (animatedicondata.cpp) is
# written from the source's by tools/animated_icons/gen_animated_icons.py. The item draws with
# Qt Quick Shapes. Of the project's own are the forms in playpause.h: the play and pause sign with
# round corners, and as a morph.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES
        animatedicons.h
        animatedicondata_p.h animatedicondata.cpp
        animatediconframe.h animatediconframe.cpp
        playpause.h playpause.cpp
    QML_FILES AnimatedIcon.qml
    QML_DEPENDENCIES QtQuick.Shapes
    # the points are the original's digit by digit (animatediconframe.cpp)
    NO_FP_CONTRACT_SOURCES animatediconframe.cpp
)

# The CTest entry animatedicon/data: animatedicondata.cpp is what the generator writes from the
# source at MATERIAL3_SOURCE_DIR. Skipped when that directory is not given.
if(MATERIAL3_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    find_package(Python3 COMPONENTS Interpreter)
    if(NOT Python3_Interpreter_FOUND)
        add_test(NAME animatedicon/data
            COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: no Python 3 interpreter was found")
    elseif(NOT MATERIAL3_SOURCE_DIR)
        add_test(NAME animatedicon/data
            COMMAND "${CMAKE_COMMAND}" -E echo "Skipped: MATERIAL3_SOURCE_DIR is not set")
    else()
        add_test(NAME animatedicon/data
            COMMAND Python3::Interpreter
                "${PROJECT_SOURCE_DIR}/tools/animated_icons/gen_animated_icons.py"
                --check "${MATERIAL3_SOURCE_DIR}")
    endif()
    set_tests_properties(animatedicon/data PROPERTIES SKIP_REGULAR_EXPRESSION "^Skipped: ")
endif()
