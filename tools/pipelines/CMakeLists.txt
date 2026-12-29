# SPDX-License-Identifier: BSD-3-Clause
# The list of the pipelines that Metal builds for the style (README.md). For the Mac that
# builds; it takes the scenes of tools/compare and, when the gallery is built too, its pages.

enable_language(OBJCXX)
find_package(Qt6 6.9 REQUIRED COMPONENTS Quick QuickControls2 Test)

set(compare_capture "${CMAKE_CURRENT_SOURCE_DIR}/../compare/capture")

qt_add_executable(material3_pipelines
    "${compare_capture}/src/animationdriver.h"
    "${compare_capture}/src/index.cpp"
    "${compare_capture}/src/index.h"
    src/main.cpp
    src/pipelinelog.h
    src/pipelinelog.mm
    src/stage.h
    src/stage.mm
    src/walk.cpp
    src/walk.h
)
set_source_files_properties(src/pipelinelog.mm src/stage.mm PROPERTIES COMPILE_OPTIONS -fobjc-arc)
target_include_directories(material3_pipelines PRIVATE "${compare_capture}/src")
target_compile_definitions(material3_pipelines PRIVATE
    MATERIAL3_PIPELINES_ROOT="${Material3_SOURCE_DIR}")

set_source_files_properties(qml/StageTheme.qml PROPERTIES QT_RESOURCE_ALIAS StageTheme.qml)
qt_add_qml_module(material3_pipelines
    URI Material3Pipelines
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml/Material3Pipelines"
    QML_FILES qml/StageTheme.qml
    DEPENDENCIES TARGET Material3
)

# The type Scene that the scenes of tools/compare import; there it is part of the program
qt_add_library(material3_pipelines_scene STATIC)
set_source_files_properties("${compare_capture}/qml/Scene.qml" PROPERTIES
    QT_RESOURCE_ALIAS Scene.qml)
qt_add_qml_module(material3_pipelines_scene
    URI Material3Compare
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml/Material3Compare"
    QML_FILES "${compare_capture}/qml/Scene.qml"
)

target_link_libraries(material3_pipelines PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Test
    Material3::Material3
    material3_pipelines_sceneplugin
    "-framework Foundation"
    "-framework Metal"
)

if(TARGET Material3GalleryQml)
    qt_add_library(material3_pipelines_gallery STATIC)
    set_source_files_properties(qml/GalleryStage.qml PROPERTIES
        QT_RESOURCE_ALIAS GalleryStage.qml)
    qt_add_qml_module(material3_pipelines_gallery
        URI Material3PipelinesGallery
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml/Material3PipelinesGallery"
        QML_FILES qml/GalleryStage.qml
        DEPENDENCIES TARGET Material3GalleryQml
    )
    target_link_libraries(material3_pipelines PRIVATE
        material3_pipelines_galleryplugin
        Material3GalleryQmlplugin
    )
    target_compile_definitions(material3_pipelines PRIVATE MATERIAL3_PIPELINES_GALLERY)
endif()

if(MATERIAL3_BUILD_TESTS)
    # The test runs the program.
    qt_add_executable(tst_material3_pipelines tests/tst_pipelines.cpp)
    target_link_libraries(tst_material3_pipelines PRIVATE Qt6::Test)
    target_compile_definitions(tst_material3_pipelines PRIVATE
        PIPELINES_PROGRAM="$<TARGET_FILE:material3_pipelines>")
    if(TARGET Material3GalleryQml)
        target_compile_definitions(tst_material3_pipelines PRIVATE PIPELINES_GALLERY)
    endif()
    add_dependencies(tst_material3_pipelines material3_pipelines)
    add_test(NAME material3_pipelines COMMAND tst_material3_pipelines)
endif()
