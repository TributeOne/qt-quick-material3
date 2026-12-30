// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// widget Icon (widgets/icon.dart), restricted to what the Material Icons fonts need, with
// the default color of the Material library's ThemeData (the package material_ui 1.14.0,
// https://github.com/flutter/packages).
// Copyright 2014 The Flutter Authors (the framework), Copyright 2013 The Flutter Authors
// (material_ui). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// An icon of the Material Icons fonts, by its name: the identifier of the constant in the
// source's class Icons, Icons.play_arrow is "play_arrow". It is drawn in a square of size
// by size and takes no input. The fonts are those of Material Design icons
// (https://github.com/google/material-design-icons), one per style; the name decides
// which one draws it.
//
// With Theme.iconSet: Theme.MaterialSymbolsRounded the same names are drawn with the round
// symbols of the same repository: outlined, whatever style the name has, and filled with the
// suffix _filled ("home_filled"), for what is selected for example (decision 0038).
//
// Without a name it is an empty square (flutter: widgets/icon.dart:286-291). So it is with
// a name that does not exist, which is also warned about once.
//
// For assistive technology the icon is nothing unless it gets a name, as with the source's
// semanticLabel (flutter: widgets/icon.dart:348-350): set Accessible.name, and a role,
// on the Icon.
Item {
    id: root

    property string name

    // The side of the square. IconThemeData.fallback (flutter:
    // widgets/icon_theme_data.dart:52), which Material's ThemeData does not change
    // (theme_data.dart:622-624). Not scaled with the system's text size (flutter:
    // widgets/icon.dart:267, widgets/icon_theme_data.dart:60): it is a size in pixels of
    // the scene, like every other length.
    property real size: 24

    // ThemeData.iconTheme (theme_data.dart:622-624): kDefaultIconLightColor
    // (constants.dart:63) on dark, kDefaultIconDarkColor (constants.dart:69) on light.
    // Not a role of the color scheme, in Material 3 either. An icon theme nearer to the icon
    // comes first, and the icon's own color before both (flutter: widgets/icon.dart:294).
    property color color: root.themeColor.a > 0 ? root.themeColor : root.Theme.dark ? "#ffffffff" : "#dd000000"

    // The color of the icon theme around the icon, which a list tile sets for the icons in
    // it; transparent: none. Not for apps, which set color.
    property color themeColor: "transparent"

    // Whether Material Symbols Rounded draw the icon. Not for apps, which set Theme.iconSet.
    readonly property bool rounded: root.Theme.iconSet === Theme.MaterialSymbolsRounded

    // Whether name is the name of an icon
    readonly property bool valid: IconData.contains(root.name, root.rounded)

    function warnIfUnknown() {
        // not by valid: its binding may not have followed the new name yet
        if (root.name !== "" && !IconData.contains(root.name, root.Theme.iconSet === Theme.MaterialSymbolsRounded))
            IconData.warnUnknownName(root, root.name);
    }

    // SizedBox(width: iconSize, height: iconSize) (flutter: widgets/icon.dart:351-353)
    implicitWidth: root.size
    implicitHeight: root.size

    onNameChanged: root.warnIfUnknown()
    onRoundedChanged: root.warnIfUnknown()
    Component.onCompleted: root.warnIfUnknown()

    Text {
        id: glyph

        // Center (flutter: widgets/icon.dart:354). A font's line is as high as its size
        // (ascent 1 em, descent 0), which is the source's "height: 1.0" (flutter:
        // widgets/icon.dart:322-324): the glyph's square is the item's.
        anchors.centerIn: parent
        // ExcludeSemantics (flutter: widgets/icon.dart:350): the character means nothing
        Accessible.ignored: true
        // String.fromCharCode(icon.codePoint) (flutter: widgets/icon.dart:331), with the
        // code point the icon has in its font here
        text: IconData.glyph(root.name, root.rounded)
        textFormat: Text.PlainText
        color: root.color
        // fontFamily: icon.fontFamily (flutter: widgets/icon.dart:317): the font that has
        // the icon's glyph
        font.family: IconData.fontFamily(root.name, root.rounded)
        // fontSize: iconSize (flutter: widgets/icon.dart:316). A size in pixels, not in
        // points: Qt has whole pixels only here.
        font.pixelSize: Math.max(1, Math.round(root.size))
        visible: root.valid && root.size >= 1

        // Icons with matchTextDirection are mirrored about their center in a right-to-left
        // layout (flutter: widgets/icon.dart:334-346). The direction is the item's layout
        // mirroring, its own or inherited (LayoutMirroring.childrenInherit).
        transform: Scale {
            origin.x: glyph.width / 2
            xScale: root.LayoutMirroring.enabled && IconData.matchTextDirection(root.name) ? -1 : 1
        }
    }
}
