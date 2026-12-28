// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The title of a step and its subtitle below it (stepper.dart:754-777, referred to as S). Not for
// apps. The texts wrap at the width of the item and are cut nowhere, as a Text of the source is.
Item {
    id: root

    required property StepLook look
    property string title
    property string subtitle
    property bool mirrored: false

    readonly property Item titleItem: titleText
    readonly property Item subtitleItem: subtitleText.visible ? subtitleText : null

    implicitWidth: Math.max(titleText.implicitWidth, subtitleText.visible ? subtitleText.implicitWidth : 0)
    // 2 between them (S:767)
    implicitHeight: titleText.height + (subtitleText.visible ? 2 + subtitleText.height : 0)

    Label {
        id: titleText

        Accessible.ignored: true
        // from the start on, and as wide as it is (CrossAxisAlignment.start, S:756)
        x: root.mirrored ? parent.width - width : 0
        width: Math.min(implicitWidth, parent.width)
        text: root.title
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        horizontalAlignment: root.mirrored && !titleText.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        font: root.Theme.textTheme.bodyLarge.font // S:714
        lineHeight: root.Theme.textTheme.bodyLarge.pixelLineHeight
        color: root.look.titleColor
    }

    Label {
        id: subtitleText

        Accessible.ignored: true
        x: root.mirrored ? parent.width - width : 0
        y: titleText.height + 2
        width: Math.min(implicitWidth, parent.width)
        visible: root.subtitle !== ""
        text: root.subtitle
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        horizontalAlignment: root.mirrored && !subtitleText.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        font: root.Theme.textTheme.bodySmall.font // S:730
        lineHeight: root.Theme.textTheme.bodySmall.pixelLineHeight
        // that of the title: both are onSurface, or the color of a disabled step or an error
        color: root.look.titleColor
    }
}
