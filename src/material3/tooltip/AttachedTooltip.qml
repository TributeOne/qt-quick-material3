// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its Tooltip (tooltip.dart:121), and from the
// Flutter framework 3.47.9 (https://github.com/flutter/flutter): the RawTooltip it is built
// on (widgets/raw_tooltip.dart:237).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The tooltip of a part of the style that has one, an IconButton's for example, and nothing
// an app uses. It costs next to nothing until a pointer comes: without a message there is
// only this object, with one there are the watchers on the target, and the Tooltip, a popup
// with all it holds, is made when a mouse enters the target or a finger comes down on it.
// It takes over that pointer (Tooltip.qml), so the first time is like every other. A list
// that scrolls makes many buttons, and most of them never show their tooltip.
QtObject {
    id: root

    required property Item target
    property string message
    property bool excludeFromSemantics: false
    // Where the tooltip lies (Tooltip.qml); a NavigationDestination's has other values
    property real verticalOffset: TooltipMotion.verticalOffset
    property bool preferBelow: true

    // null until it was needed
    property Tooltip tooltip: null
    property TooltipWatchers watchers: null

    readonly property Component watchersComponent: Component {
        TooltipWatchers {
            target: root.target
            message: root.message
            describes: !root.excludeFromSemantics
            onMouseOverChanged: root.need()
            onTouchActiveChanged: root.need()
        }
    }

    readonly property Component tooltipComponent: Component {
        Tooltip {
            target: root.target
            message: root.message
            excludeFromSemantics: root.excludeFromSemantics
            verticalOffset: root.verticalOffset
            preferBelow: root.preferBelow
            watchers: root.watchers
        }
    }

    function need(): void {
        if (root.tooltip === null)
            root.tooltip = root.tooltipComponent.createObject(root.target) as Tooltip;
    }

    function watch(): void {
        if (root.message !== "" && root.watchers === null)
            root.watchers = root.watchersComponent.createObject(root) as TooltipWatchers;
    }

    onMessageChanged: root.watch()
    Component.onCompleted: root.watch()
}
