// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): how its ButtonStyleButton (button_style_button.dart)
// makes the size of a button from the minimum size, the padding, the visual density and
// the tap target size of its style.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The sizes of a button of the style. Not for apps: a helper of TextButton, FilledButton,
// OutlinedButton, ElevatedButton, IconButton and FloatingActionButton, which bind their
// implicit size, their insets and their paddings to it.
//
// The source builds a button as tap target > constraints > container > padding > content
// (button_style_button.dart:624-643, 563-573):
// - The container is at least the minimum size of the style, changed by the visual
//   density (:501-508, theme_data.dart:3489-3503), and at least its content with the
//   padding around it.
// - The density is added to the padding too, but never takes anything off the left and
//   the right one, and no padding goes below zero (:529-533).
// - With the tap target size Padded the button is at least kMinInteractiveDimension plus
//   the density in each direction, and the container lies in its middle (:606-617,
//   :756-762). In Qt the control is the tap target and its background, moved in by the
//   insets, is the container.
// - A button that is given a size has a container of that size: the source hands tight
//   constraints through to the container (:725-730). So an inset exists only in a
//   direction in which the control has its implicit size.
//
// The control's own paddings are the source's padding and what the sizes are made of, so
// an app that sets a padding gets a button of the size that follows.
//
// The default paddings of the text buttons follow the text scale: scaledPadding() is the
// source's ButtonStyleButton.scaledPadding for one side (button_style_button.dart:316-328),
// at fontSizeMultiplier, and iconSpacing the gap between the icon and the label
// (text_button.dart:597-611). Nothing else here depends on the text scale.
//
// With expressive, which the buttons set under Theme.Material3Expressive, the density is the
// standard one and the tap target is padded, whatever the theme has: the Expressive defaults
// of the source have their own (generated/text_button_defaults_m3e.g.dart:221, 224,
// generated/filled_button_defaults_m3e.g.dart:328, 331,
// generated/outlined_button_defaults_m3e.g.dart:374, 377,
// generated/elevated_button_defaults_m3e.g.dart:328, 331,
// generated/icon_button_defaults_m3e.g.dart:267, 270), where those of Material 3 take
// the theme's (generated/text_button_defaults_m3.g.dart:109, 112). A FloatingActionButton
// keeps the theme's tap target in that level (padded). The minimum size and the
// paddings of that level are the button's to give; the source does not scale them
// (text_button.dart:500-501).
QtObject {
    id: root

    required property T.Control control

    // Whether the button has its Material 3 Expressive form
    property bool expressive: false

    // ButtonStyle.minimumSize
    property real minimumWidth: 0
    property real minimumHeight: 0

    // ButtonStyle.padding, before the density: start and end follow the control's
    // mirroring
    property real paddingStart: 0
    property real paddingEnd: 0
    property real paddingTop: 0
    property real paddingBottom: 0

    // The source's effectiveTextScale of a button: labelLarge's font size, scaled by
    // Theme.textScale, over 14 (text_button.dart:559-561, filled_button.dart:622-624,
    // outlined_button.dart:535-536, elevated_button.dart:596-597). With an icon the source
    // takes the size of the style's own textStyle or 14 (text_button.dart:530-533,
    // filled_button.dart:587-590, outlined_button.dart:508-511,
    // elevated_button.dart:559-562); the style has no textStyle, and labelLarge is 14 in
    // every text theme of it (typography.h), so the two are the same.
    readonly property real fontSizeMultiplier: root.control.Theme.textTheme.labelLarge.fontSize * root.control.Theme.textScale / 14

    // The gap between the icon and the label: lerpDouble(8, 4, clamp(multiplier, 1, 2) - 1)
    // (text_button.dart:597-611, filled_button.dart:663-668, outlined_button.dart:572-577,
    // elevated_button.dart:634-639)
    readonly property real iconSpacing: 8 + (4 - 8) * (Math.min(Math.max(root.fontSizeMultiplier, 1), 2) - 1)

    // ButtonStyleButton.scaledPadding for one side (button_style_button.dart:316-328): the
    // value at 1x up to a multiplier of 1, between the 1x and 2x values up to 2, between the
    // 2x and 3x values up to 3, the 3x value above
    function scaledPadding(geometry1x: real, geometry2x: real, geometry3x: real): real {
        const multiplier = root.fontSizeMultiplier;
        if (multiplier <= 1)
            return geometry1x;
        if (multiplier < 2)
            return geometry1x + (geometry2x - geometry1x) * (multiplier - 1);
        if (multiplier < 3)
            return geometry2x + (geometry3x - geometry2x) * (multiplier - 2);
        return geometry3x;
    }

    // ButtonStyle.visualDensity as what it adds to a size (VisualDensity.baseSizeAdjustment);
    // VisualDensity.standard adds nothing
    property point densityAdjustment: root.expressive ? Qt.point(0, 0) : root.control.Theme.visualDensity.baseSizeAdjustment

    // The paddings of the control: Padding(padding: padding)
    // (button_style_button.dart:529-533, 563-564)
    readonly property real leftPadding: Math.max(0, (root.control.mirrored ? root.paddingEnd : root.paddingStart) + Math.max(0, root.densityAdjustment.x))
    readonly property real rightPadding: Math.max(0, (root.control.mirrored ? root.paddingStart : root.paddingEnd) + Math.max(0, root.densityAdjustment.x))
    readonly property real topPadding: Math.max(0, root.paddingTop + root.densityAdjustment.y)
    readonly property real bottomPadding: Math.max(0, root.paddingBottom + root.densityAdjustment.y)

    // The size of the container: effectiveConstraints around the padded content
    // (button_style_button.dart:501-508, 626-628)
    readonly property real containerWidth: Math.max(Math.max(0, root.minimumWidth + root.densityAdjustment.x), root.control.implicitContentWidth + root.control.leftPadding + root.control.rightPadding)
    readonly property real containerHeight: Math.max(Math.max(0, root.minimumHeight + root.densityAdjustment.y), root.control.implicitContentHeight + root.control.topPadding + root.control.bottomPadding)

    // ButtonStyle.tapTargetSize: whether the tap target is padded. The Expressive defaults
    // of the label buttons and of the IconButton have a padded one, the others the theme's; a
    // FloatingActionButton has the theme's in both levels and says so
    // (generated/fab_defaults_m3e.g.dart:136).
    property bool padded: root.expressive || root.control.Theme.tapTargetSize === Theme.Padded
    // The smallest tap target: minSize of _InputPadding (button_style_button.dart:606-617),
    // with kMinInteractiveDimension (constants.dart:27)
    readonly property real minimumTapWidth: root.padded ? Math.max(0, root.control.Theme.minInteractiveDimension + root.densityAdjustment.x) : 0
    readonly property real minimumTapHeight: root.padded ? Math.max(0, root.control.Theme.minInteractiveDimension + root.densityAdjustment.y) : 0

    // The size of the control (button_style_button.dart:727-730)
    readonly property real implicitWidth: Math.max(root.containerWidth, root.minimumTapWidth)
    readonly property real implicitHeight: Math.max(root.containerHeight, root.minimumTapHeight)

    // What the container is moved in from each side of the control: it is centered
    // (button_style_button.dart:760), and fills a control that was given a size
    readonly property real horizontalInset: Math.abs(root.control.width - root.implicitWidth) < 0.01 ? (root.implicitWidth - root.containerWidth) / 2 : 0
    readonly property real verticalInset: Math.abs(root.control.height - root.implicitHeight) < 0.01 ? (root.implicitHeight - root.containerHeight) / 2 : 0
}
