// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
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

    // Whether anything is watched: not where the target's Theme turns the tooltips off
    // (Theme.tooltips). Then no pointer shows a tooltip and none is made for one; the
    // description stays.
    readonly property bool watching: root.target?.Theme.tooltips ?? true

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
        enabled: root.watching && root.message !== ""
    }

    readonly property bool mouseOver: sensor.hovered

    // Where a finger is watched: in the target, or in its nearest ancestor that gets the
    // touches when the target is disabled, and that does nothing with one more child. Nowhere
    // while there is nothing to watch for, or nothing is watched.
    readonly property Item touchHost: {
        if (!root.watching || root.message === "" || !root.touches)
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
    // that scrolls hidden targets (a closed row's buttons) does not run it. A target
    // watched in itself is its own size; one watched in an ancestor is followed there
    // (Followed).
    readonly property rect touchRect: {
        if (!root.target || !root.touchHost || !root.target.visible)
            return Qt.rect(0, 0, 0, 0);
        if (root.touchHost === root.target)
            return Qt.rect(0, 0, root.target.width, root.target.height);
        return root.followed?.place ?? Qt.rect(0, 0, 0, 0);
    }

    // Whether a shown target is watched in an ancestor, and so followed there
    readonly property bool following: root.target !== null && root.touchHost !== null && root.touchHost !== root.target && root.target.visible

    // The place of a shown target in the ancestor it is watched in, read through every
    // item in between: mapFromItem() does not tell when one of them moves. An object of
    // its own, there only while the target is followed and made anew for another target or
    // another ancestor: Qt goes on waking a binding for every x and y it has once read,
    // also when it reads them no more (Qt 6.11.3: the bindable properties, unlike those
    // with a change signal only). A binding that stayed would run on every frame of a
    // scroll for each target that was once watched in an ancestor of the list, a page's
    // rows after the page was disabled for a while.
    component Followed: QtObject {
        id: one

        required property Item target
        required property Item host

        readonly property rect place: {
            let moved = 0;
            for (let item = one.target; item && item !== one.host; item = item.parent)
                moved += item.x + item.y;
            return one.host.mapFromItem(one.target, Qt.rect(0, 0, one.target.width, one.target.height));
        }
    }

    // The one that follows now, set as it is made and taken away with it
    property Followed followed: null

    readonly property Instantiator follower: Instantiator {
        model: root.following ? [
            {
                "target": root.target,
                "host": root.touchHost
            }
        ] : []
        delegate: Followed {
            required property var modelData

            target: modelData.target
            host: modelData.host
        }
        onObjectAdded: (index, object) => root.followed = object as Followed
        onObjectRemoved: (index, object) => {
            if (root.followed === object)
                root.followed = null;
        }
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
            enabled: root.watching && root.message !== "" && root.touches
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
