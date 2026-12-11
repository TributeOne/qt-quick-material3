// SPDX-License-Identifier: BSD-3-Clause

// The root of every scene file of the comparison tool. The capture program
// creates one instance per state, sizes it to the scene's box from index.json
// and sets the first three properties before the scene completes.
//
//   sceneState  The state to show: "enabled", "disabled", "hovered",
//               "focused", "pressed-0150", "released-0050" or a name of the
//               scene's own. The program drives the pointer and the focus; the
//               scene reacts itself to "disabled" and to its own names.
//               (Item already has a property called state, hence the name.)
//   platform    "ios", "macos", "android" or "linux".
//   theme       "light" or "dark".
//   target      The item that is hovered, focused and pressed, at its center.
//               Optional when the scene has no such state.
//   parts       The parts the measure file lists, by name:
//                 parts: ({
//                     container: surface(button.background),
//                     label: text(button.contentItem),
//                     icon: icon(image)
//                 })
//               A part is the item's whole box, mapped to the scene. A text
//               part also reports its baseline: the box's top plus the item's
//               baselineOffset.
//
// A scene fills its whole box with an opaque background itself.
//
// The picture is what the window shows in the scene's box, so a popup the
// scene opens is in it, and a part may be an item inside a popup; but only a
// popup inside the window (Popup.Item), one that opens a window of its own is
// missing from the picture. Times in state names are animation time, which
// Animation types, Animators, Behaviors, Transitions and Timer follow; delays
// that Qt takes from the wall clock (a tooltip's delay, press and hold) do
// not, so no state can depend on them.

import QtQuick

Item {
    id: root

    property var parts: ({})
    property string platform: "macos"
    property string sceneState: "enabled"
    property Item target: null
    property string theme: "light"

    function icon(item) {
        return {
            kind: "icon",
            item: item
        };
    }

    // Called by the capture program after the last frame of a state.
    function measure() {
        const measured = {};
        for (const name in root.parts) {
            const part = root.parts[name];
            if (!part || !part.item)
                throw new Error("part \"" + name + "\" has no item");
            const box = part.item.mapToItem(root, Qt.rect(0, 0, part.item.width, part.item.height));
            measured[name] = {
                kind: part.kind,
                rect: [box.x, box.y, box.width, box.height]
            };
            if (part.kind === "text")
                measured[name].baseline = box.y + part.item.baselineOffset;
        }
        return measured;
    }

    function surface(item) {
        return {
            kind: "surface",
            item: item
        };
    }

    function text(item) {
        return {
            kind: "text",
            item: item
        };
    }
}
