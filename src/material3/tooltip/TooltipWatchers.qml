// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its Tooltip (tooltip.dart:121), and from the
// Flutter framework 3.47.9 (https://github.com/flutter/flutter): the RawTooltip it is built
// on (widgets/raw_tooltip.dart:237).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The inside of Tooltip and AttachedTooltip, and nothing an app uses: what watches the
// pointers on a tooltip's target, and the message as the target's description for assistive
// technology. It is all that a target needs before its tooltip is shown for the first time.
QtObject {
    id: root

    property Item target: null
    property string message
    // a finger or a stylus is watched too (every triggerMode but Manual)
    property bool touches: true
    property bool describes: true

    // The finger or the stylus on the target
    readonly property bool touchActive: touch.active
    readonly property int touchPoint: touch.point.id
    readonly property real touchDistance: touch.distance

    signal touchCanceled

    // The mouse, the source's _ExclusiveMouseRegion around the child
    // (raw_tooltip.dart:876-878)
    readonly property HoverSensor hoverSensor: HoverSensor {
        id: sensor

        // not its child, which a layout would give a cell
        parent: null
        target: root.target
        enabled: root.message !== ""
    }

    readonly property bool mouseOver: sensor.hovered

    // Where a finger is watched: in the target, or in its nearest ancestor that gets the
    // touches when the target is disabled, and that does nothing with one more child. Nowhere
    // while there is nothing to watch for.
    readonly property Item touchHost: {
        if (root.message === "" || !root.touches)
            return null;
        let item = root.target;
        while (item && (!item.enabled || TooltipMotion.usesChildren(item)))
            item = item.parent;
        return item;
    }

    // The target in touchHost, and no more of it: a handler over the rest would take
    // the place of one that is not there for whoever asks what a press would reach (a
    // scroller that lets a drag begin at once on a blank spot). Nothing while the target
    // is hidden, also by an ancestor: its visible is then all the binding reads, so a list
    // that scrolls hidden targets (a closed row's buttons) does not run it.
    readonly property rect touchRect: {
        if (!root.target || !root.touchHost || !root.target.visible)
            return Qt.rect(0, 0, 0, 0);
        // read for the binding: mapFromItem() does not tell when an item in between moves
        let moved = 0;
        for (let item = root.target; item && item !== root.touchHost; item = item.parent)
            moved += item.x + item.y;
        return root.touchHost.mapFromItem(root.target, Qt.rect(0, 0, root.target.width, root.target.height));
    }

    // A finger or a stylus on the target, the source's Listener (raw_tooltip.dart:
    // 879-883), with a passive grab only, which leaves the press to the target. Its
    // item lies over the children of the target (or of touchHost) with no area, and the
    // handler's margin reaches from its middle to the target's edges: a child that takes
    // the press ends its delivery, and an item with an area would be what childAt finds.
    readonly property Item touchArea: Item {
        parent: root.touchHost
        z: 1
        x: root.touchRect.x + touch.reach
        y: root.touchRect.y + touch.reach
        width: root.touchRect.width - 2 * touch.reach
        height: root.touchRect.height - 2 * touch.reach
        // a hidden target has no finger on it, also where its ancestor is shown
        visible: root.target?.visible ?? false

        PointHandler {
            id: touch

            readonly property real reach: Math.min(root.touchRect.width, root.touchRect.height) / 2
            readonly property real distance: touch.active ? Math.hypot(touch.point.scenePosition.x - touch.point.scenePressPosition.x, touch.point.scenePosition.y - touch.point.scenePressPosition.y) : 0

            margin: touch.reach
            enabled: root.message !== "" && root.touches
            // The source's trigger devices: all but the mouse (raw_tooltip.dart:633-641)
            acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus | PointerDevice.Airbrush
            onCanceled: root.touchCanceled()
        }
    }

    // The message for assistive technology (tooltip.dart:601-604, 620)
    readonly property Binding description: Binding {
        target: root.target
        property: "Accessible.description"
        value: root.message
        when: root.target !== null && root.message !== "" && root.describes
    }
}
