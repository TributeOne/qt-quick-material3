// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its Tab (tabs.dart:118) with the InkWell, the colors
// and the semantics its TabBar puts around it (tabs.dart:251-356, 2066-2206) and the Material 3
// defaults (generated/tabs_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's TabButton, one tab of a TabBar: the source's Tab. The references TB and DEF
// below are tabs.dart and generated/tabs_defaults_m3.g.dart.
//
// From Qt: text is the label, icon.name the icon, by its name as Icon has it; either may be
// missing. checked is whether it is the chosen tab; clicked() and toggled() as with every
// button. The icon is above the text, 2 between them (DEF:86).
//
// The size (TB:203-230, 2183-2184): 46 high with a text or an icon, 72 with both, and the
// weight of the indicator, 2, below; as wide as the label and 16 at each side
// (constants.dart:54). The TabBar gives all tabs the height of the highest, with the label in
// the middle (TB:2069-2076), and equal widths, or in a bar that scrolls each its implicitWidth
// (TB:2203-2205). A text that does
// not fit ends in an ellipsis.
//
// The colors (DEF:31-37, 110-116, TB:273-313): primary in a primary bar and onSurface in a
// secondary one for the chosen tab, onSurfaceVariant for the others. They run over with the
// indicator when the choice changes. The ink fills the tab, the 2 below included
// (TB:2165-2184): hover, focus and press as in DEF:43-68 and 122-147.
//
// For assistive technology it is a tab, selected while it is chosen, with the text as name and
// its place as description, "Tab 1 of 3" (material_localizations.dart:1172-1176); the source
// merges the two into one label (TB:2185-2202). Pressing it chooses it: Qt gives the role of a
// tab no such action, the style does. A handler of the app's own for
// Accessible.onPressAction runs as well.
//
// Parts, read-only, for measuring and tests: labelItem is the line of the text and iconItem the
// square of the icon (null where there is none), background the tab's ink, the whole tab
// (ink/ControlInk.qml). It is made when the tab is hovered, focused or pressed for the first time:
// until then background is null, also for an app that reads it. A background an app assigns
// stays, and there is no ink then; null is no such background, an empty Item is.
//
// Known deviations from the source: the source fades a text out that does not fit (TB:196).
// The focused state is the focus the keyboard gave, and Return and Enter click without a press
// image, as with the buttons (IconButton.qml). The source has no disabled tab: one that is
// disabled here takes no input and looks as before.
//
// Not ported: Tab.child, iconMargin and height, the colors and styles an app gives a TabBar.
T.TabButton {
    id: control

    // The parts, for measuring and tests
    readonly property Item labelItem: look.labelItem
    readonly property Item iconItem: look.iconItem

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: implicitContentHeight + topPadding + bottomPadding

    // kTabLabelPadding (constants.dart:54)
    leftPadding: 16
    rightPadding: 16
    topPadding: 0
    bottomPadding: 2 // indicatorWeight (TB:1064, 2184)
    // labelStyle and unselectedLabelStyle (DEF:34, 40)
    font: control.Theme.textTheme.titleSmall.font

    Accessible.role: Accessible.PageTab
    Accessible.name: control.text
    Accessible.description: control.TabBar.tabBar === null ? "" : qsTr("Tab %1 of %2").arg(control.TabBar.index + 1).arg(control.TabBar.tabBar.count) // material_localizations.dart:1172-1176
    Accessible.selected: control.checked
    Accessible.onPressAction: control.click()
    // iOS alone is told by Qt that it is selected, the other platforms that it is checked, as
    // with a segment, and the template writes its own over both when assistive technology is
    // switched on: see segmentedbutton/SegmentedButtonSegment.qml
    Accessible.checkable: look.checkable
    Accessible.checked: look.checkable && control.checked
    Accessible.onCheckableChanged: look.tellChecked()
    Accessible.onCheckedChanged: look.tellChecked()
    onCheckedChanged: look.tellChecked()

    // The keyboard gives the focus, a tap or a click does not: the source's InkWell takes none
    // (ink_well.dart). So a text field keeps it, and the on-screen keyboard stays. The template
    // takes it on every platform but macOS (Qt 6.11.3: qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    onVisualFocusChanged: {
        if (control.visualFocus && look.strip !== null)
            look.strip.reveal(control);
    }
    // A word still being composed is in a text field's text before the tab changes
    // (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }

    // Return and Enter click it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // DirectionalFocusIntent (see TabBar.qml)
    Keys.onLeftPressed: event => event.accepted = look.strip !== null && look.strip.focusBeside(control, -1)
    Keys.onRightPressed: event => event.accepted = look.strip !== null && look.strip.focusBeside(control, 1)

    // The label, its layout and colors, and what is made when it is needed (tabstrip.h)
    contentItem: TabLook {
        id: look

        function tellChecked(): void {
            const checked = look.checkable && control.checked;
            if (control.Accessible.checkable !== look.checkable)
                control.Accessible.checkable = look.checkable;
            if (control.Accessible.checked !== checked)
                control.Accessible.checked = checked;
        }

        objectName: "look"
        tab: control
        // in this form Qt compiles it (see defaults in IconButton.qml)
        strip: {
            const bar = control.TabBar.tabBar as TabBar;
            return bar === null ? null : bar.strip;
        }
        text: label
        iconName: control.icon.name
        checked: control.checked
        colorScheme: control.Theme.colorScheme
        onCheckableChanged: look.tellChecked()

        // placed, and as wide as its text or the room, by the TabLook
        Text {
            id: label

            height: label.lineHeight
            // the control has the name
            Accessible.ignored: true
            text: control.text
            textFormat: Text.PlainText
            // one line: softWrap false (TB:196)
            elide: Text.ElideRight
            maximumLineCount: 1
            // TextAlign.start, by the layout and not by the letters. Qt turns the side round
            // itself where the text inherits the mirroring.
            horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            font: control.font
            color: look.color
            lineHeightMode: Text.FixedHeight
            lineHeight: TextLeading.pixelLineHeight(control.font.pixelSize, control.Theme.textTheme.titleSmall.lineHeight)
            topPadding: TextLeading.topPadding(label.font, label.lineHeight, Text.AlignTop)
            bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, Text.AlignTop)
        }
    }
}
