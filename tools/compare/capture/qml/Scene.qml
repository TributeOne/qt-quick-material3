// SPDX-License-Identifier: BSD-3-Clause

// The root of every scene file of the comparison tool. The capture program
// creates one instance per state, sizes it to the scene's box from index.json
// and sets the first three properties before the scene completes.
//
//   sceneState  The state to show: "enabled", "disabled", "hovered",
//               "focused", "hovered_focused", "pressed-0150", "released-0050"
//               or a name of the scene's own. The program drives the pointer
//               and the focus; the scene reacts itself to "disabled" and to
//               its own names.
//               (Item already has a property called state, hence the name.)
//   platform    "ios", "macos", "android" or "linux".
//   theme       "light" or "dark".
//   target      The item that is hovered, focused and pressed, at its center.
//               Optional when the scene has no such state.
//   pressPoint  Where the touch of "pressed-" and "released-" goes down
//               instead of the target's center: a point in the target's own
//               coordinates, from its top left corner, as in
//               pressPoint: Qt.point(24, 16). Null, the default, is the center.
//   pointerTarget
//               An item the mouse pointer rests on, at its center, in a state
//               of the scene's own that has no time point: the program moves
//               the pointer there once the state has settled and lets the
//               scene settle again. The item may be inside a popup. Null, the
//               default, is no pointer. Bound by state, as in
//               pointerTarget: sceneState === "item_hovered" ? secondItem : null
//   clipboard   Not declared here: a scene that needs the clipboard declares
//               it on its root, as in
//                 property string clipboard: "Clipboard text"
//               and the program puts that text there, or empties the
//               clipboard for an empty text, after the scene is created and
//               before its first frame; what reads the clipboard follows the
//               change. A scene without it finds the clipboard as the scene
//               before it left it. The program saves the clipboard when the
//               run starts and puts it back at its end; where it cannot save
//               it faithfully it leaves it alone and skips such scenes
//               (src/clipboardkeeper.h).
//   parts       The parts the measure file lists, by name:
//                 parts: ({
//                     container: surface(button.background),
//                     label: text(button.contentItem),
//                     icon: icon(image)
//                 })
//               A part is the item's whole box, mapped to the scene. A text
//               part also reports its baseline: the item's baselineOffset,
//               mapped to the scene like the box, so a scale on the way
//               scales it too. In a state with a time point the program
//               reports only what is inside the scene of a part's box (the
//               baseline stays), and a part outside the scene fails.
//
//               cursor(field) is the painted cursor of a field, or null: a scene lists
//               it only where there is one.
//
// A scene of a series (the program's --series, the motion of a scene as stop
// motion for tools/compose_reference) has no states. It uses these two:
//
//   triggered   False while the scene is made and in its first picture, which
//               is taken settled, as a state without a time point is; a
//               scene that still changes then fails. The program then sets
//               it to true, once, and the scene's motion begins with that
//               change: a value bound to it flips, as in
//                 checked: scene.triggered
//               A scene whose pictures all equal the first fails, unless its
//               track says "still": true. A scene whose track has a gesture
//               is not triggered this way: the program puts a finger down
//               on it after the settle time, moves it through the gesture's
//               points, takes the first picture with the finger down and
//               lifts it; the scene's motion begins with the lift, and
//               triggered stays false. The gesture is the track's, the scene
//               does not repeat it.
//   markers     The color every part is drawn in, by name, in the place of
//               parts:
//                 markers: ({
//                     thumb: "#FF00FF",
//                     track: "#00FFFF"
//                 })
//               The pictures are measured by these colors, on this side and
//               on the original's, so they are the colors of the scene's
//               track.json, and the scene draws each part in its color and
//               nothing else in it. The program writes them into series.json.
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

    property var markers: ({})
    property var parts: ({})
    property string platform: "macos"
    property Item pointerTarget: null
    property var pressPoint: null
    property string sceneState: "enabled"
    property Item target: null
    property string theme: "light"
    property bool triggered: false

    // The cursor of a text field of the style as a part, null where none is painted: beside a
    // selection, without the focus and while it is transparent, as in tools/golden/SCENES.md
    function cursor(field) {
        for (const child of field.children) {
            const caret = child["caretItem"] ?? null;
            if (caret !== null && caret.visible && caret.opacity > 0)
                return root.surface(caret);
        }
        return null;
    }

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
                measured[name].baseline = part.item.mapToItem(root, Qt.point(0, part.item.baselineOffset)).y;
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
