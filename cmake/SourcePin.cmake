# SPDX-License-Identifier: BSD-3-Clause
# The sources this project is ported from, at the versions it follows. This file is the one
# place where they are written down: documents and tools refer to it and do not repeat the
# versions. A source reference in the code ("theme_data.dart:480") means that file and line
# at the version given here. Moving to a newer version is a change of this file together
# with every value that changed (docs/decisions/0001).

# The Material library of Flutter, as the package material_ui on pub.dev. File and line
# references without another name mean this package, below lib/src/.
set(MATERIAL3_PIN_MATERIAL_UI_VERSION "1.14.0")
set(MATERIAL3_PIN_MATERIAL_UI_URL
    "https://pub.dev/api/archives/material_ui-${MATERIAL3_PIN_MATERIAL_UI_VERSION}.tar.gz")
set(MATERIAL3_PIN_MATERIAL_UI_SHA256
    "78e38fa3f51c5210da9f4880a5ced6104286d03bec9852bc36339f204e80c626")

# The Flutter framework, for values that live below the Material library: animation curves,
# the painting of shadows, the fonts of each platform. References name it explicitly
# ("flutter: animation/curves.dart:1700", below packages/flutter/lib/src/).
set(MATERIAL3_PIN_FLUTTER_VERSION "3.47.9")
set(MATERIAL3_PIN_FLUTTER_URL "https://github.com/flutter/flutter")

# The Cupertino library of Flutter, as the package cupertino_ui on pub.dev: the scroll bar the
# Material library shows on iOS. The version is the one that material_ui above resolves to in
# tools/golden and tools/gallery_reference (their pubspec.lock). References name the package.
set(MATERIAL3_PIN_CUPERTINO_UI_VERSION "1.1.8")
set(MATERIAL3_PIN_CUPERTINO_UI_URL
    "https://pub.dev/api/archives/cupertino_ui-${MATERIAL3_PIN_CUPERTINO_UI_VERSION}.tar.gz")

# What the shapes of Material 3 Expressive (src/material3/polygon) need below material_ui, each
# for a few lines. The package vector_math on pub.dev, at the version that material_ui above
# resolves to in tools/golden and tools/polygon_reference (their pubspec.lock): the two
# operations of its Matrix4 by which some shapes are turned and scaled. References name it
# ("vector_math 2.4.4: lib/src/vector_math_64/matrix4.dart:923"). And the Dart SDK that the
# Flutter SDK above brings (its bin/cache/dart-sdk/version): the sort of a list, by which a
# morph orders the corners it maps ("dart sdk 3.13.7: sdk/lib/internal/sort.dart:64", below
# the root of its repository, https://github.com/dart-lang/sdk, at the tag of that version).
set(MATERIAL3_PIN_VECTOR_MATH_VERSION "2.4.4")
set(MATERIAL3_PIN_VECTOR_MATH_URL
    "https://pub.dev/api/archives/vector_math-${MATERIAL3_PIN_VECTOR_MATH_VERSION}.tar.gz")
set(MATERIAL3_PIN_DART_SDK_VERSION "3.13.7")
set(MATERIAL3_PIN_DART_SDK_URL
    "https://github.com/dart-lang/sdk/archive/refs/tags/${MATERIAL3_PIN_DART_SDK_VERSION}.tar.gz")

# Material's library for Android views, material-components-android: the origin of components
# that material_ui does not have (docs/decisions/0025). References name it
# ("mdc-android: lib/java/com/google/android/material/listitem/ListItemLayout.java:212",
# below the repository's root at the tag of this version).
set(MATERIAL3_PIN_MDC_ANDROID_VERSION "1.14.0")
set(MATERIAL3_PIN_MDC_ANDROID_URL
    "https://github.com/material-components/material-components-android")

# AndroidX customview, the version that material-components-android above pins (its
# gradle/libs.versions.toml): the class ViewDragHelper, with which the library's swipeable list
# item and its side sheet are dragged and settle. References name it ("androidx customview 1.2.0:
# androidx/customview/widget/ViewDragHelper.java:112", below the root of its sources jar). The
# numbers of the Android framework that the library inherits (the touch slop, the fling
# velocities) are no pin: their references name the commit of frameworks/base they were read
# at.
set(MATERIAL3_PIN_ANDROIDX_CUSTOMVIEW_VERSION "1.2.0")
set(MATERIAL3_PIN_ANDROIDX_CUSTOMVIEW_URL
    "https://maven.google.com/androidx/customview/customview/${MATERIAL3_PIN_ANDROIDX_CUSTOMVIEW_VERSION}/customview-${MATERIAL3_PIN_ANDROIDX_CUSTOMVIEW_VERSION}-sources.jar")
set(MATERIAL3_PIN_ANDROIDX_CUSTOMVIEW_SOURCES_SHA256
    "65f38717b13796fd8e9069cd95c5895c083c30c14204b00bccc586c0a35bc5db")

# Material's library for Jetpack Compose, Compose Material 3: the origin of the parts of
# Material 3 Expressive that material_ui does not have (docs/decisions/0032), first of all which
# spring of a motion scheme moves which part of a component. The sources jar of the Android
# artifact androidx.compose.material3:material3-android, from Google's Maven repository: it holds
# the common sources and the Android ones. References name the library and the file below
# commonMain/androidx/compose/material3/ of that jar ("compose material3: Switch.kt:188"; a file
# of another source set with its path from the jar's root); a file with many of them says once,
# at its top, which files its short references mean. The numbers of the springs do not come
# from there: they are the Springs of material_ui above.
set(MATERIAL3_PIN_COMPOSE_MATERIAL3_VERSION "1.5.0")
set(MATERIAL3_PIN_COMPOSE_MATERIAL3_URL
    "https://maven.google.com/androidx/compose/material3/material3-android/${MATERIAL3_PIN_COMPOSE_MATERIAL3_VERSION}/material3-android-${MATERIAL3_PIN_COMPOSE_MATERIAL3_VERSION}-sources.jar")
set(MATERIAL3_PIN_COMPOSE_MATERIAL3_SOURCES_SHA256
    "0766621e44a17f544d438458d8af5078cfa1b216492891da887ee3e6397c9e6d")

# Compose Foundation, the version that Compose Material 3 above requires (its .module file):
# the anchors its bottom sheet is dragged and settles on, what they do with a drag and with a
# sheet that is on its anchor. References name it ("compose foundation 1.12.0:
# gestures/AnchoredDraggable.kt:1346", below commonMain/androidx/compose/foundation/ of its
# sources jar).
set(MATERIAL3_PIN_COMPOSE_FOUNDATION_VERSION "1.12.0")
set(MATERIAL3_PIN_COMPOSE_FOUNDATION_URL
    "https://maven.google.com/androidx/compose/foundation/foundation-android/${MATERIAL3_PIN_COMPOSE_FOUNDATION_VERSION}/foundation-android-${MATERIAL3_PIN_COMPOSE_FOUNDATION_VERSION}-sources.jar")
set(MATERIAL3_PIN_COMPOSE_FOUNDATION_SOURCES_SHA256
    "5b58cea5db2583142e4b4b39dce10cbd75722bd06ab35161f06f987be90a53f1")

# Compose UI, the version that Compose Material 3 above requires (its .module file): the
# tracker that gives a drag of Compose its velocity at the release, which a component of
# Material 3 Expressive hands a spring. References name it ("compose ui 1.12.0:
# input/pointer/util/VelocityTracker.kt:274", below commonMain/androidx/compose/ui/ of its
# sources jar).
set(MATERIAL3_PIN_COMPOSE_UI_VERSION "1.12.0")
set(MATERIAL3_PIN_COMPOSE_UI_URL
    "https://maven.google.com/androidx/compose/ui/ui-android/${MATERIAL3_PIN_COMPOSE_UI_VERSION}/ui-android-${MATERIAL3_PIN_COMPOSE_UI_VERSION}-sources.jar")
set(MATERIAL3_PIN_COMPOSE_UI_SOURCES_SHA256
    "f54c3721df3a0b066cc3c010db0e8d5ba4d57894fe7c4c9bbf71505d982e31be")

# Compose Animation, the version that Compose Foundation above requires (its .module file;
# Compose Material 3 does not require it itself): what its AnimatedVisibility does with a
# size on its way, which the chips of Compose Material 3 show their icons in. References name
# it ("compose animation 1.12.0: EnterExitTransition.kt:1376", below
# commonMain/androidx/compose/animation/ of its sources jar).
set(MATERIAL3_PIN_COMPOSE_ANIMATION_VERSION "1.12.0")
set(MATERIAL3_PIN_COMPOSE_ANIMATION_URL
    "https://maven.google.com/androidx/compose/animation/animation-android/${MATERIAL3_PIN_COMPOSE_ANIMATION_VERSION}/animation-android-${MATERIAL3_PIN_COMPOSE_ANIMATION_VERSION}-sources.jar")
set(MATERIAL3_PIN_COMPOSE_ANIMATION_SOURCES_SHA256
    "8b3d09dbc800a9f0bcc23ee5437dbde8a31e33d0b2d4521f73c03b1da378b494")

# Compose Animation Core, of the same release as Compose Animation above (the libraries of the
# group androidx.compose.animation are released together): what a tween, keyframes, an
# animation that repeats and a cubic easing are at a time, by which the wavy progress
# indicators of Compose Material 3 move, and what is left of the velocity of an animation
# that is cancelled, as the pressed child of its button group and the shape of its toggle
# button are. References name it ("compose animation core 1.12.0:
# VectorizedAnimationSpec.kt:481", below commonMain/androidx/compose/animation/core/ of its
# sources jar).
set(MATERIAL3_PIN_COMPOSE_ANIMATION_CORE_VERSION "1.12.0")
set(MATERIAL3_PIN_COMPOSE_ANIMATION_CORE_URL
    "https://maven.google.com/androidx/compose/animation/animation-core-android/${MATERIAL3_PIN_COMPOSE_ANIMATION_CORE_VERSION}/animation-core-android-${MATERIAL3_PIN_COMPOSE_ANIMATION_CORE_VERSION}-sources.jar")
set(MATERIAL3_PIN_COMPOSE_ANIMATION_CORE_SOURCES_SHA256
    "abe91405f6a604c16f50e66677b584faf2018cc64d236ad23ac0f1c154a89301")

# Skia, the graphics library the Flutter engine draws with when it makes the reference
# images: the revision named in the DEPS file of the Flutter version above. The shadow of
# an elevated surface is ported from it (src/material3/shadow/). References name its files
# ("SkShadowUtils.cpp:493", below src/).
set(MATERIAL3_PIN_SKIA_REVISION "8df24be66531469e576a806749a0202ae26b8d08")
set(MATERIAL3_PIN_SKIA_URL "https://skia.googlesource.com/skia")

# material-color-utilities, the C++ implementation: computes a color scheme from a seed
# color. Its Dart counterpart, which material_ui depends on, is the package
# material_color_utilities at the version below.
set(MATERIAL3_PIN_COLOR_UTILITIES_COMMIT "e7dd2e6b54aa20d9a820aa11598a020e04ff9aa1")
set(MATERIAL3_PIN_COLOR_UTILITIES_URL
    "https://github.com/material-foundation/material-color-utilities")
set(MATERIAL3_PIN_COLOR_UTILITIES_DART_VERSION "0.13.0")

# Material Design icons, the icon fonts: the four font files of the styles regular,
# outlined, round and sharp, and the .codepoints list of each, which names its glyphs. The
# files lie unchanged in src/material3/icons/ and come from the directory font/ of the
# repository at this commit; the license text beside them is its file LICENSE. The build
# stops when a file is not the pinned one (src/material3/icons/part.cmake). The order of
# the fonts is the order of the styles in tools/icons/gen_icons.py.
set(MATERIAL3_PIN_ICONS_URL "https://github.com/google/material-design-icons")
set(MATERIAL3_PIN_ICONS_COMMIT "10ecc14790612ca8fd164e3f4ffe9c16fc50d5b7")
set(MATERIAL3_PIN_ICONS_FONT_FILES
    "MaterialIcons-Regular.ttf"
    "MaterialIconsOutlined-Regular.otf"
    "MaterialIconsRound-Regular.otf"
    "MaterialIconsSharp-Regular.otf")
# "<file>=<SHA-256>". The lists of the round and the sharp font are the same bytes.
set(MATERIAL3_PIN_ICONS_SHA256
    "MaterialIcons-Regular.ttf=ef149f08bdd2ff09a4e2c8573476b7b0f3fbb15b623954ade59899e7175bedda"
    "MaterialIconsOutlined-Regular.otf=b63fa9edd75e3c20328e04ad31dcc38ce76411f3f9ea1a1ff87f49e5ba874b05"
    "MaterialIconsRound-Regular.otf=bad85e5454b6288104ce03806c37323bcd8f145e3094e727860173ac8c91062e"
    "MaterialIconsSharp-Regular.otf=095a95043a8574c90770ecdc0af53f8b8b5043a816320107e55e2d237d8ff9de"
    "MaterialIcons-Regular.codepoints=530f25bf7b2d71c8e1da9476d53f9a9bb6b7e187bff69bb7128bb679b8194894"
    "MaterialIconsOutlined-Regular.codepoints=c57e7279a7ef29925cd98e538c618a037a42b43120576f4660a6732c7a5a4d4a"
    "MaterialIconsRound-Regular.codepoints=534fc87caafe6c7529a390fbe5b669c158d560caa5e9358c8e49054b817603d8"
    "MaterialIconsSharp-Regular.codepoints=534fc87caafe6c7529a390fbe5b669c158d560caa5e9358c8e49054b817603d8"
    "MaterialDesignIcons_LICENSE.txt=58d1e17ffe5109a7ae296caafcadfdbe6a7d176f0bc4ab01e12a689b0499d8bd")

# Material Symbols Rounded, the second set of icons (Theme.iconSet, decision 0038), from the
# directory variablefont/ of the same repository at the same commit. The .codepoints list lies
# unchanged in src/material3/icons/. The variable font does not: the two font files there are
# made from it by tools/icons/make_symbol_fonts.py. A build with them stops when one is another
# file; the list is checked by the test icons/symbols.
set(MATERIAL3_PIN_SYMBOLS_SOURCE_SHA256
    "7e74e36533ccee12c2b81e75bfcf3ccf123d3bb7e7e46d65d94445f23db0c97c")
set(MATERIAL3_PIN_SYMBOLS_CODEPOINTS_SHA256
    "a7404d9e5a1b63f496cf05ace45d386075886b5a7f123fba9f29527cb6006fde")
set(MATERIAL3_PIN_SYMBOLS_FONT_FILES
    "MaterialSymbolsRounded-Outline.ttf"
    "MaterialSymbolsRounded-Filled.ttf")
set(MATERIAL3_PIN_SYMBOLS_SHA256
    "MaterialSymbolsRounded-Outline.ttf=79dcaa6e92dffb5a61dc3332fc0f9d04cb76ac4bb025de9cf4393919dbefb191"
    "MaterialSymbolsRounded-Filled.ttf=74decad842a51fa453a2051074f9685b39c0bf113a36012e19626779300c0132")

# The font the original draws its icons with: MaterialIcons-Regular.otf of the Flutter SDK
# at the version above (its artifact material_fonts). It is not in this repository. The
# optional check tools/icons/check_drawings.py measures the icons against it and accepts
# only this file.
set(MATERIAL3_PIN_FLUTTER_ICON_FONT_SHA256
    "d9865b671a09d683d13a863089d8825e0f61a37696ce5d7d448bc8023aa62453")

# Optional: the directory of an unpacked material_ui at the pinned version (the one that
# holds its pubspec.yaml), for tools that check ported values against the source. Nothing
# in the build needs it. Pass it on the command line; never write a path into the repo.
set(MATERIAL3_SOURCE_DIR "" CACHE PATH
    "Directory of an unpacked material_ui at the pinned version (optional, for checking tools)")

# Optional: the directory of the unpacked sources jar of Compose Material 3 at the pinned
# version (the one that holds commonMain/), for tools that check what is ported from it against
# the source. Nothing in the build needs it, and no tool reads it yet. Pass it on the command
# line; never write a path into the repo.
set(MATERIAL3_COMPOSE_SOURCE_DIR "" CACHE PATH
    "Directory of the unpacked sources jar of Compose Material 3 at the pinned version (optional, for checking tools)")
