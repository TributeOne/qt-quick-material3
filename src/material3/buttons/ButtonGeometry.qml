// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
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
// OutlinedButton, IconButton and FloatingActionButton, which bind their implicit size, their
// insets and their paddings to it.
//
// The source builds a button as tap target > constraints > container > padding > content
// (button_style_button.dart:624-643, 563-573):
// - The container is at least the minimum size of the style, changed by the visual
//   density (:501-508, theme_data.dart:3454-3468), and at least its content with the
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
QtObject {
    id: root

    required property T.Control control

    // ButtonStyle.minimumSize
    property real minimumWidth: 0
    property real minimumHeight: 0

    // ButtonStyle.padding, before the density: start and end follow the control's
    // mirroring
    property real paddingStart: 0
    property real paddingEnd: 0
    property real paddingTop: 0
    property real paddingBottom: 0

    // ButtonStyle.visualDensity as what it adds to a size (VisualDensity.baseSizeAdjustment)
    property point densityAdjustment: root.control.Theme.visualDensity.baseSizeAdjustment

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

    // The smallest tap target: minSize of _InputPadding (button_style_button.dart:606-617),
    // with kMinInteractiveDimension (constants.dart:27)
    readonly property bool padded: root.control.Theme.tapTargetSize === Theme.Padded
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
