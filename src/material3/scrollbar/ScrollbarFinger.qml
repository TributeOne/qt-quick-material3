// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// The place beside a scroll bar where a finger takes the thumb: 48 by 48 around its middle.
// ScrollbarInput (scrollbarinput.h) makes it with itself. Not for apps.
//
// What lies below gets the press and a tap: a handler has the touch passively until its drag
// begins. With no distance to wait for, as the source's recognizer (flutter 3.47.9:
// widgets/scrollbar.dart:2025), it is ahead of the Flickable. Where a finger goes more across
// the bar than along it the drag does not begin (Qt 6.11.3: qquickdraghandler.cpp).
Item {
    id: root

    property bool vertical: true

    // Places in the scene, because the item goes along with the thumb
    signal pressed(point place)
    signal dragged(point place)
    signal released

    DragHandler {
        id: drag

        target: null
        acceptedDevices: PointerDevice.TouchScreen
        dragThreshold: 0
        xAxis.enabled: !root.vertical
        yAxis.enabled: root.vertical
        onGrabChanged: (transition, point) => {
            if (transition === PointerDevice.GrabPassive)
                root.pressed(point.scenePosition);
            else if (!drag.active && (transition === PointerDevice.UngrabPassive || transition === PointerDevice.CancelGrabPassive))
                root.released();
        }
        onActiveChanged: {
            if (drag.active)
                root.dragged(drag.centroid.scenePosition);
            else
                root.released();
        }
        onCentroidChanged: {
            if (drag.active)
                root.dragged(drag.centroid.scenePosition);
        }
    }
}
