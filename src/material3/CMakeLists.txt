# SPDX-License-Identifier: BSD-3-Clause
# The QML module Material3: one static library with one static QML plugin, whose content
# comes from parts. A part is a directory below this one with a part.cmake that calls
# material3_add_part(). The parts are found by their directories: adding one is adding a
# directory, and no list in this file changes (CONTRIBUTING.md, "Parts").

set(material3_sources "")
set(material3_qml_files "")
set(material3_resources "")
set(material3_shaders "")
set(material3_qml_dependencies "")
set(material3_public_libraries "")
set(material3_private_libraries "")
set(material3_object_libraries "")
set(material3_include_directories "")
# names that must be unique in the module, with the part that has them (for the messages)
set(material3_qml_names "")
set(material3_header_names "")

# material3_add_part([SOURCES ...] [QML_FILES ...] [QML_SINGLETONS ...] [RESOURCES ...]
#                    [QML_DEPENDENCIES ...] [PUBLIC_LIBRARIES ...] [PRIVATE_LIBRARIES ...]
#                    [OBJECT_LIBRARIES ...] [SHADERS ...] [NO_FP_CONTRACT_SOURCES ...])
# Called once from a part's part.cmake; file names are relative to the part's directory.
# SOURCES: C++ files; their QML_ELEMENT types become types of the module.
# QML_FILES: QML types, named after their files. QML_SINGLETONS: the same, as singletons.
# RESOURCES: other files, found at run time below qrc:/qt/qml/Material3/<part>/.
# QML_DEPENDENCIES: QML modules whose types the part's C++ types refer to (besides QtQuick
# and QtQuick.Templates). PUBLIC_LIBRARIES, PRIVATE_LIBRARIES: what the part's code links.
# OBJECT_LIBRARIES: object library targets (code from third_party/) whose objects become
# part of the module's library and whose headers the module's code may include.
# SHADERS: shader sources in Vulkan-style GLSL (.vert, .frag), compiled when the module is
# built and found at run time as qrc:/qt/qml/Material3/<part>/<file>.qsb.
# NO_FP_CONTRACT_SOURCES: those of SOURCES in which no multiplication and addition may become
# one fused operation, for arithmetic that has to round as the source's does: compiled with
# -ffp-contract=off, whatever the flags of the build say before it, by the compilers that
# take the option in that spelling: GCC, Clang, Apple's Clang and Intel's compiler on LLVM
# with their command line of GCC's kind. Clang with the command line of MSVC's kind (clang-cl)
# gets the same option through its pass-through, /clang:-ffp-contract=off. Only Apple's Clang
# was tried; the other spellings are those of the compilers' documentation. MSVC and Intel's
# compiler with MSVC's command line get nothing from here; such a file also says so itself
# (a pragma), which is all there is for them.
function(material3_add_part)
    cmake_parse_arguments(PARSE_ARGV 0 arg "" "" "SOURCES;QML_FILES;QML_SINGLETONS;RESOURCES;QML_DEPENDENCIES;PUBLIC_LIBRARIES;PRIVATE_LIBRARIES;OBJECT_LIBRARIES;SHADERS;NO_FP_CONTRACT_SOURCES")
    if(arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "material3_add_part: unknown arguments: ${arg_UNPARSED_ARGUMENTS}")
    endif()
    # the directory of the part.cmake that is calling
    file(RELATIVE_PATH part "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_LIST_DIR}")

    foreach(file IN LISTS arg_SOURCES)
        if(file MATCHES "\\.h$")
            # the generated type registration includes a header by its bare name
            _material3_claim_name(material3_header_names "${file}" "${part}")
        endif()
        list(APPEND material3_sources "${part}/${file}")
    endforeach()

    foreach(file IN LISTS arg_NO_FP_CONTRACT_SOURCES)
        if(NOT file IN_LIST arg_SOURCES)
            message(FATAL_ERROR "material3_add_part: NO_FP_CONTRACT_SOURCES names '${file}', "
                "which is not among the SOURCES of the part '${part}'")
        endif()
        # after the options of the target on the command line, so it wins over them
        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            # clang-cl hands what follows /clang: to Clang's own driver
            set(no_fp_contract "$<$<CXX_COMPILER_ID:Clang>:/clang:-ffp-contract=off>")
        else()
            set(no_fp_contract
                "$<$<CXX_COMPILER_ID:GNU,Clang,AppleClang,IntelLLVM>:-ffp-contract=off>")
        endif()
        set_source_files_properties("${part}/${file}" PROPERTIES COMPILE_OPTIONS
            "${no_fp_contract}")
    endforeach()

    foreach(file IN LISTS arg_QML_FILES arg_QML_SINGLETONS)
        get_filename_component(name "${file}" NAME)
        _material3_claim_name(material3_qml_names "${file}" "${part}")
        # The files of a Qt Quick Controls style lie side by side in the module's directory,
        # where the style is looked up: Material3/Button.qml, not Material3/controls/Button.qml.
        set_source_files_properties("${part}/${file}" PROPERTIES QT_RESOURCE_ALIAS "${name}")
        list(APPEND material3_qml_files "${part}/${file}")
    endforeach()
    foreach(file IN LISTS arg_QML_SINGLETONS)
        set_source_files_properties("${part}/${file}" PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
    endforeach()

    foreach(file IN LISTS arg_RESOURCES)
        list(APPEND material3_resources "${part}/${file}")
    endforeach()

    foreach(file IN LISTS arg_SHADERS)
        list(APPEND material3_shaders "${part}/${file}")
    endforeach()

    list(APPEND material3_qml_dependencies ${arg_QML_DEPENDENCIES})
    list(APPEND material3_public_libraries ${arg_PUBLIC_LIBRARIES})
    list(APPEND material3_private_libraries ${arg_PRIVATE_LIBRARIES})
    list(APPEND material3_object_libraries ${arg_OBJECT_LIBRARIES})
    list(APPEND material3_include_directories "${CMAKE_CURRENT_LIST_DIR}")

    foreach(list IN ITEMS sources qml_files resources shaders qml_dependencies public_libraries
            private_libraries object_libraries include_directories qml_names header_names)
        set(material3_${list} "${material3_${list}}" PARENT_SCOPE)
    endforeach()
endfunction()

# Two parts must not bring a file of the same name: the module has one directory.
macro(_material3_claim_name list file part)
    get_filename_component(_name "${file}" NAME)
    foreach(_entry IN LISTS ${list})
        if(_entry MATCHES "^${_name}=(.*)$")
            message(FATAL_ERROR "Material3: '${_name}' exists in the parts '${CMAKE_MATCH_1}' "
                "and '${part}'. File names are unique in the module.")
        endif()
    endforeach()
    list(APPEND ${list} "${_name}=${part}")
endmacro()

file(GLOB material3_part_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*/part.cmake")
list(SORT material3_part_files)
foreach(part_file IN LISTS material3_part_files)
    # include(), not add_subdirectory(): the properties of the source files have to be set in
    # the directory scope that creates the module
    include("${part_file}")
endforeach()
list(REMOVE_DUPLICATES material3_qml_dependencies)
list(REMOVE_DUPLICATES material3_public_libraries)
list(REMOVE_DUPLICATES material3_private_libraries)
list(REMOVE_DUPLICATES material3_object_libraries)

# AUTOMOC does not run by itself when only new files join the list of the sources, as those of a part
# that comes to an existing build folder: its classes with Q_OBJECT would not link. It runs when a
# header it knows is newer; this one is written anew when the list is another one, and only then.
file(CONFIGURE OUTPUT material3sources.h @ONLY
    CONTENT "// ${material3_sources}\n")
list(APPEND material3_sources "${CMAKE_CURRENT_BINARY_DIR}/material3sources.h")

# The qmldir names no fallback style on purpose (no "import QtQuick.Controls.Basic auto"):
# a fallback can be chosen at run time only if the style's qmldir does not choose one
# (docs/decisions/0003).
qt_add_qml_module(Material3
    STATIC
    URI Material3
    VERSION 1.0
    OUTPUT_DIRECTORY "${MATERIAL3_QML_IMPORT_PATH}/Material3"
    DEPENDENCIES QtQuick QtQuick.Templates ${material3_qml_dependencies}
    SOURCES ${material3_sources}
    QML_FILES ${material3_qml_files}
    RESOURCES ${material3_resources}
)
# Headers are included as "<part>/<header>.h". The parts' own directories are there for the
# generated type registration, which includes a header by its bare name.
target_include_directories(Material3
    PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    PRIVATE ${material3_include_directories}
)
target_link_libraries(Material3
    PUBLIC Qt6::Quick Qt6::QuickControls2 ${material3_public_libraries}
    PRIVATE ${material3_private_libraries}
)
# The objects go into the module's own static library, so whoever links it needs nothing
# else. The headers are for the module's code only (PRIVATE), and SYSTEM keeps their
# warnings out of it.
foreach(library IN LISTS material3_object_libraries)
    target_sources(Material3 PRIVATE "$<TARGET_OBJECTS:${library}>")
    target_include_directories(Material3 SYSTEM PRIVATE
        "$<TARGET_PROPERTY:${library},INTERFACE_INCLUDE_DIRECTORIES>")
endforeach()

# The shaders of the parts, compiled by qsb into resources of the module's library. Their
# resource names are their paths below this directory, with .qsb appended, beside the
# module's other resources.
if(material3_shaders)
    qt_add_shaders(Material3 "Material3Shaders"
        PREFIX "/qt/qml/Material3"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES ${material3_shaders}
    )
endif()

add_library(Material3Module INTERFACE)
target_link_libraries(Material3Module INTERFACE Material3 Material3plugin)
add_library(Material3::Material3 ALIAS Material3Module)
