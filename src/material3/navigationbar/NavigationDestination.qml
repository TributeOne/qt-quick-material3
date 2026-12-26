// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its NavigationDestination (navigation_bar.dart:389)
// with what its NavigationBar builds around it (navigation_bar.dart:322-350, 541-1160), the
// Material 3 defaults (generated/navigation_bar_defaults_m3.g.dart) and the colors its
// InkResponse takes from the theme (ink_well.dart, theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: what of a destination fades and what changes its color on a
// way (the indicator, the label, the colors of the icon and the label), from Material's
// library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/NavigationBar.kt), see navigationmotion.h. Copyright
// 2021 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// One destination of a NavigationBar: the source's NavigationDestination, an extra type of
// this style (docs/decisions/0015) on the template TabButton. The references NB and DEF below
// are navigation_bar.dart and generated/navigation_bar_defaults_m3.g.dart.
//
// From Qt: text is the label (NB:430), icon.name the icon, by its name as Icon has it
// (NB:407); checked is whether it is the chosen destination; enabled (NB:443), clicked() and
// toggled() as with every button. selectedIcon is the name of the icon while it is chosen;
// empty, the same icon (NB:419, 471-474). tooltip is the message of the tooltip, bound to
// text; an empty one has none (NB:432-438, 620).
//
// The layout (NB:916-1160): the destination fills its share of the bar. In it the icon box,
// the indicator's 64 x 32 (NB:31-32, 480-501), has the icon of 24 (DEF:35) in its middle and
// the label 4 below it (DEF:66), in labelMedium (DEF:54) at a text scale of at most 1.3
// (NB:33, 527-533). The label is as wide as its text, at
// most as wide as the destination, and wraps then into more lines (TextWidthBasis.parent);
// both are in the middle of the destination's width. With the label shown the icon box and the
// label together are in the middle of the height, without it the icon box alone; the label
// that is not shown is transparent and keeps its place below the icon. Which is shown follows
// the bar's labelBehavior; with NavigationBar.OnlyShowSelected the two move between the places
// (navigationmotion.h).
//
// The indicator is a stadium in the bar's indicatorColor, secondaryContainer (DEF:46, 49),
// behind the icon of the chosen destination. When the choice changes it grows in its width
// from 0.4 of it, from its middle, in 500 ms along Curves.easeInOutCubicEmphasized (NB:329,
// 863-885), and shrinks the same way back; it is drawn from the first moment after the change
// until 100 ms after the choice left it (navigationmotion.h).
//
// The colors (DEF:32-43, 52-63): the icon onSecondaryContainer while chosen, else
// onSurfaceVariant; the label onSurface while chosen, else onSurfaceVariant; both
// onSurfaceVariant at 0.38 while disabled. They change at once when the choice does
// (NB:494-499, 519-523).
//
// The ink (NB:645-666): a tap anywhere on the destination is its press, but the ink is in the
// icon box only, clipped to the indicator's stadium: the InkResponse's getRectCallback is the
// box of the icon, and containedInkWell clips the splash to it. It has the colors of an
// InkResponse without overlayColor: hover the theme's hoverColor, black or white at 0.04, focus
// its focusColor at 0.12 (ink_well.dart:1076-1078; theme_data.dart:563-564), no highlight while
// pressed (highlightColor transparent, NB:653), and the ripple in the theme's splashColor
// (ink_well.dart:1132-1135, theme_data.dart:598). It is drawn over the indicator and under the
// icon, as ink on the bar's Material is. A disabled destination has none (onTap null,
// NB:627). The ripple of a finger begins 100 ms after it went down, or with its lift when that
// comes first: the tap competes with the tooltip's long press until the tap recognizer's
// deadline (see inkPress below); that of a mouse begins at once. Space, Return and Enter, the
// source's ActivateIntent, start a ripple from the middle of the destination at once
// (ink_well.dart:921-926, 1253-1259), and so does the press of assistive technology, whose tap
// is a tap down in the middle (flutter 3.47.9: widgets/gesture_detector.dart:1730-1747).
// Return, Enter and that press confirm it at once, as the source does.
//
// The tooltip (NB:620, 1060-1085): a mouse resting on the destination or a long press of a
// finger shows the message 42 above the destination's middle (verticalOffset 42, preferBelow
// false), as Tooltip does it; it is not told to assistive technology.
//
// For assistive technology it is a tab (SemanticsRole.tab, NB:326), selected while it is
// chosen (NB:327), with the label as name and its place as description, "Tab 1 of 3"
// (NB:1048-1052, material_localizations.dart:1172-1176); the source merges the two into one
// label (NB:324). Pressing it chooses it, as with TabButton (see there): Qt gives the role of
// a tab no such action, the style does.
//
// Parts, read-only, for measuring and tests: indicatorItem, the indicator as drawn (null while
// it is not drawn; it is scaled in its width by a transform, so its own box is the whole
// 64 x 32), iconItem the square of the icon, labelItem the lines of the label. background is
// null: the destination draws its ink in the icon box.
//
// Known deviations from the source: the focused state is the focus the keyboard gave. Space
// presses the destination while it is held, as with the buttons (IconButton.qml): its ripple
// is confirmed when the key is released, where the source confirms it at once.
//
// Not ported: the source's destination of any widget (icon and selectedIcon here are icon
// names), NavigationIndicator as a type of its own.
T.TabButton {
    id: control

    // The name of the icon while it is chosen (NB:419); empty: the same icon
    property string selectedIcon
    // The message of the tooltip (NB:438); empty: no tooltip
    property string tooltip: control.text

    // The parts, for measuring and tests
    readonly property Item indicatorItem: motion.indicatorShown ? indicator : null
    readonly property Item iconItem: iconPart
    readonly property Item labelItem: label

    implicitWidth: Math.max(motion.indicatorWidth, label.implicitWidth)
    implicitHeight: inner.bar === null ? 80 : inner.bar.barHeight

    padding: 0
    // DEF:54, its text scale at most 1.3 (_kMaxLabelTextScaleFactor, NB:33, 527-533)
    font: control.Theme.textTheme.labelMedium.clampTextScale(1.3).font

    Accessible.role: Accessible.PageTab
    Accessible.name: control.text
    Accessible.description: control.TabBar.tabBar === null ? "" : qsTr("Tab %1 of %2").arg(control.TabBar.index + 1).arg(control.TabBar.tabBar.count) // material_localizations.dart:1172-1176
    Accessible.selected: control.checked
    Accessible.onPressAction: {
        if (control.enabled)
            control.click();
    }
    // iOS alone is told by Qt that it is selected, the other platforms that it is checked,
    // and the template writes its own over both when assistive technology is switched on
    // (accessibility/TellsChecked.qml)
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.checked)
    Accessible.onCheckedChanged: tellsChecked.keep(control.checked)

    // The keyboard gives the focus, a tap or a click does not: the source's InkResponse takes
    // none (ink_well.dart). So a text field keeps it, and the on-screen keyboard stays. The
    // template takes it on every platform but macOS (Qt 6.11.3: qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before the choice changes
    // (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }
    // What the bar chose while it and its destinations were made is shown at once
    // (navigationmotion.h)
    Component.onCompleted: motion.completed()

    // Return and Enter click it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // DirectionalFocusIntent (flutter 3.47.9: widgets/app.dart:1277-1282), by the places: left
    // is the one before in a bar from left to right. The bar's mirroring places them.
    Keys.onLeftPressed: event => event.accepted = inner.focusBeside(inner.barMirrored ? 1 : -1)
    Keys.onRightPressed: event => event.accepted = inner.focusBeside(inner.barMirrored ? -1 : 1)

    // What the destination asks its bar, not for apps
    QtObject {
        id: inner

        // The bar it is in, null outside of one
        readonly property NavigationBar bar: control.TabBar.tabBar as NavigationBar
        readonly property bool barMirrored: inner.bar === null ? control.mirrored : inner.bar.mirrored

        // Gives the focus to the next enabled destination in the direction of the index; false
        // where there is none
        function focusBeside(step: int): bool {
            const bar = control.TabBar.tabBar;
            if (bar === null)
                return false;
            for (let index = control.TabBar.index + step; index >= 0 && index < bar.count; index += step) {
                const item = bar.itemAt(index);
                if (item !== null && item.enabled) {
                    item.forceActiveFocus(Qt.TabFocusReason);
                    return true;
                }
            }
            return false;
        }
    }

    TellsChecked {
        id: tellsChecked

        objectName: "tellsChecked"
        control: control
        selected: control.checked
    }

    // The selection and the indicator's fade (navigationmotion.h)
    NavigationMotion {
        id: motion

        selected: control.checked
        labelBehavior: inner.bar === null ? NavigationBar.AlwaysShow : inner.bar.labelBehavior
    }

    // The hover of a mouse, never that of a finger; the control's own hovered is not used
    HoverSensor {
        id: sensor
    }

    // NB:1076-1082
    AttachedTooltip {
        target: control
        message: control.tooltip
        verticalOffset: 42
        preferBelow: false
        excludeFromSemantics: true
    }

    // The press the ink shows: the source's tap down. The InkResponse's GestureDetector calls
    // handleTapDown on it (ink_well.dart:1471), which starts the splash (ink_well.dart:1212-1214,
    // 1249-1271). A finger's tap down is late: the tooltip around the destination puts a long
    // press for fingers, not for a mouse, into the same gesture arena (flutter 3.47.9:
    // widgets/raw_tooltip.dart:632-650, its device kinds at 634-641), so the arena is not
    // decided at the press, and the tap recognizer tells of the tap down at its deadline
    // (gestures/tap.dart:212, didExceedDeadline and _checkDown at 343-345 and 370-376),
    // kPressTimeout, 100 ms (gestures/constants.dart:14). A finger lifted before the deadline
    // sweeps the arena (gestures/binding.dart:542), whose first member, the tap, wins
    // (gestures/arena.dart:157-177) and tells of the tap down and the tap together
    // (gestures/tap.dart:348-354, 370-385). A mouse has the tap down at once; the keys and
    // the press of assistive technology press the destination in its middle, where the template
    // puts their press, and start the splash at once (ink_well.dart:921-926).
    QtObject {
        id: inkPress

        // Whether the ink shows the press
        property bool down: false
        // A finger was lifted before the deadline: the tap down comes with the release
        property bool pending: false
        // Space pressed the control, not a pointer
        property bool key: false
    }

    SequentialAnimation {
        id: pressTimeout

        PauseAnimation {
            duration: 100 // kPressTimeout (flutter 3.47.9: gestures/constants.dart:14)
        }

        ScriptAction {
            script: inkPress.down = true
        }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat)
            inkPress.key = true;
        event.accepted = false;
    }

    // Only a release is a tap (StateLayer.confirm)
    Connections {
        function onDownChanged() {
            if (control.down) {
                if (PointerWatch.finger && !inkPress.key)
                    pressTimeout.restart();
                else
                    inkPress.down = true;
                return;
            }
            inkPress.pending = pressTimeout.running;
            pressTimeout.stop();
            inkPress.key = false;
            inkPress.down = false;
            pressLayer.cancel();
        }

        function onReleased() {
            if (inkPress.pending) {
                inkPress.pending = false;
                inkPress.down = true;
                inkPress.down = false;
            }
            pressLayer.confirm();
        }

        function onCanceled() {
            inkPress.pending = false;
        }

        target: control
    }

    background: null

    // _NavigationDestinationLayoutDelegate (NB:1125-1160) with the value of the layout
    // (NB:972-1009)
    contentItem: Item {
        id: layout

        // The label with its padding of 4 at the top (DEF:66)
        readonly property real labelHeight: 4 + label.height
        readonly property real iconBoxY: layout.height / 2 - (iconBox.height / 2 + motion.layoutValue * layout.labelHeight / 2)

        // The icon's Stack (NB:480-501): as large as the indicator
        Item {
            id: iconBox

            x: (layout.width - iconBox.width) / 2
            y: layout.iconBoxY
            width: motion.indicatorWidth
            height: motion.indicatorHeight

            // NavigationIndicator (NB:858-913): scaled in x about its middle
            Rectangle {
                id: indicator

                anchors.fill: parent
                radius: Shapes.full // StadiumBorder (DEF:49)
                color: inner.bar === null ? control.Theme.colorScheme.secondaryContainer : inner.bar.indicatorColor
                visible: motion.indicatorShown
                // 1; with Material 3 Expressive it fades (navigationmotion.h)
                opacity: motion.indicatorOpacity
                // The source's paints are antialiased (flutter 3.47.9:
                // engine/src/flutter/lib/ui/painting.dart:1381-1387)
                antialiasing: true
                transform: Scale {
                    origin.x: indicator.width / 2
                    xScale: motion.indicatorScale
                }
            }

            // Hover and focus (ink_well.dart:1076-1078)
            StateLayer {
                anchors.fill: parent
                radius: Shapes.full
                enabled: control.enabled
                // theme_data.dart:563-564
                color: control.Theme.dark ? "#ffffff" : "#000000"
                hoverOpacity: 0.04 // theme_data.dart:564
                focusOpacity: 0.12 // theme_data.dart:563
                hovered: sensor.hovered
                focused: control.visualFocus
            }

            // The press: no highlight (NB:653), the ripple in splashColor (theme_data.dart:598;
            // ink_well.dart:1132-1135); its alpha is the opacity
            StateLayer {
                id: pressLayer

                objectName: "pressLayer"
                anchors.fill: parent
                radius: Shapes.full
                enabled: control.enabled
                color: "#00000000"
                rippleColor: control.Theme.dark ? "#40cccccc" : "#66c8c8c8"
                pressedOpacity: 1
                pressed: inkPress.down
                pressX: control.pressX - layout.x - iconBox.x
                pressY: control.pressY - layout.y - iconBox.y
            }

            Icon {
                id: iconPart

                x: (iconBox.width - iconPart.width) / 2
                y: (iconBox.height - iconPart.height) / 2
                size: 24 // DEF:35
                name: motion.forwardOrCompleted && control.selectedIcon !== "" ? control.selectedIcon : control.icon.name
                // DEF:36-40; with Material 3 Expressive on its way between the two
                // (navigationmotion.h)
                color: !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurfaceVariant.r, control.Theme.colorScheme.onSurfaceVariant.g, control.Theme.colorScheme.onSurfaceVariant.b, 0.38) : motion.blends ? motion.blend(control.Theme.colorScheme.onSurfaceVariant, control.Theme.colorScheme.onSecondaryContainer) : motion.forwardOrCompleted ? control.Theme.colorScheme.onSecondaryContainer : control.Theme.colorScheme.onSurfaceVariant
            }
        }

        // The label (NB:503-536), below the icon box; faded with the layout's value (NB:963)
        Text {
            id: label

            x: (layout.width - label.width) / 2
            y: iconBox.y + iconBox.height + 4
            width: Math.min(label.implicitWidth, layout.width)
            height: label.lineCount * label.lineHeight
            // in whole 255ths, as RenderAnimatedOpacity draws (flutter 3.47.9:
            // rendering/proxy_box.dart:1054, engine/src/flutter/lib/ui/painting.dart:505-507)
            opacity: Math.round(motion.labelValue * 255) / 255
            // the control has the name
            Accessible.ignored: true
            text: control.text
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            // TextAlign.start. Qt turns the side round itself where the text inherits the
            // mirroring.
            horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            font: control.font
            // DEF:56-60; with Material 3 Expressive on its way between the two
            color: !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurfaceVariant.r, control.Theme.colorScheme.onSurfaceVariant.g, control.Theme.colorScheme.onSurfaceVariant.b, 0.38) : motion.blends ? motion.blend(control.Theme.colorScheme.onSurfaceVariant, control.Theme.colorScheme.onSurface) : motion.forwardOrCompleted ? control.Theme.colorScheme.onSurface : control.Theme.colorScheme.onSurfaceVariant
            lineHeightMode: Text.FixedHeight
            // NB:527-533
            lineHeight: control.Theme.textTheme.labelMedium.clampTextScale(1.3).pixelLineHeight
            topPadding: TextLeading.topPadding(label.font, label.lineHeight, Text.AlignTop)
            bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, Text.AlignTop)
        }
    }
}
