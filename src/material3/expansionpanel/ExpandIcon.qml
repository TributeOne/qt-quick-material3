// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ExpandIcon (expand_icon.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The arrow of an ExpansionPanel, which turns by half a turn while the panel opens. Not for apps:
// the source uses it in its ExpansionPanelList alone. It is an IconButton (EI:193-202), and so has
// what that has with either level of the theme. EI is expand_icon.dart.
//
// The panel gives the turn (ExpansionPanelMotion) and the color, which is no color of the color
// scheme: black at 54 %, or white at 60 % (EI:176-179; ExpansionPanelList.qml).
IconButton {
    id: root

    property bool expanded: false
    // How far the arrow has turned, 0.5 for half a turn (EI:124-127)
    property real turns: 0
    // The color of the press, where the app has given one: the highlight and the ripple have it as
    // it is, and not at a tenth (icon_button.dart:745)
    property bool hasHighlightColor: false
    property color highlightColor: "#00000000"

    icon.name: "expand_more" // EI:201
    iconSize: 24 // EI:39
    // _kExpandIconPadding (expansion_panel.dart:23, 416)
    topPadding: 12
    leftPadding: 12
    rightPadding: 12
    bottomPadding: 12

    // expandedIconTapHint and collapsedIconTapHint (material_localizations.dart:1280, 1283), the
    // label that the source puts around the button (expansion_panel.dart:426-432)
    text: root.expanded ? qsTr("Collapse") : qsTr("Expand")

    // The content and not iconItem in it, which is transformed about its lower left corner
    // (ButtonContent). The glyph is in the middle of the content, and so turns about its own.
    Binding {
        property: "rotation"
        target: root.contentItem
        value: 360 * root.turns
    }

    Binding {
        property: "pressedOverlayColor"
        target: root.background
        value: Qt.rgba(root.highlightColor.r, root.highlightColor.g, root.highlightColor.b, 1)
        when: root.hasHighlightColor
    }

    Binding {
        property: "pressedOpacity"
        target: root.background
        value: root.highlightColor.a
        when: root.hasHighlightColor
    }
}
