// SPDX-License-Identifier: BSD-3-Clause

// What the scenes search_anchor/* have in common: the anchor 16 from the edges, its view opened
// when the scene is created, and closed again from its end for the states closing-<ms>. text is
// the state of an anchor that has a text, with the button that clears it.
//
// The part container is the view's surface, input the editable line of its header, cursor the
// cursor in it, hint the hint's, back and clear the icons of the buttons, divider the line below
// the header and title_<i> the three suggestions. On its way the line is not measured, and the last
// row of icon.open-0100, which is below the scene, is not either, as in the original's scene.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // An item at the lower right corner in the place of the bar
    property Item iconButton: null
    readonly property bool iconAnchor: scene.iconButton !== null
    readonly property bool settled: scene.sceneState === "open" || scene.sceneState === "text"
    readonly property SearchBar header: anchor.headerItem as SearchBar
    readonly property ListView list: anchor.suggestionsItem as ListView

    parts: {
        const measured = {
            container: surface(anchor.viewItem)
        };
        if (scene.header === null)
            return measured;
        measured.back = icon((scene.header.leading as IconButton)?.iconItem ?? null);
        measured.input = text(scene.header.inputItem);
        for (const child of scene.header.children) {
            const caret = (child as TextFieldCursor)?.caretItem ?? null;
            if (caret !== null && caret.visible)
                measured.cursor = surface(caret);
        }
        if (scene.sceneState !== "text")
            measured.hint = text(scene.header.hintItem);
        else
            measured.clear = icon((scene.header.trailing[0] as IconButton)?.iconItem ?? null);
        if (scene.settled)
            measured.divider = surface((anchor.dividerItem as Divider).lineItem);
        // The list makes its rows after the scene's first evaluation of its parts, and tells of a
        // new child before itemAtIndex() knows it: the rows themselves say which they are
        for (const child of scene.list.contentItem.children) {
            const row = child as Suggestion;
            const below = scene.iconAnchor && scene.sceneState === "open-0100" && row?.index === 2;
            if (row !== null && !below)
                measured["title_" + row.index] = text(row.titleItem);
        }
        return measured;
    }

    component Suggestion: ListTile {
        required property int index

        title: "Suggestion " + (index + 1)
        width: ListView.view.width
    }

    Component.onCompleted: {
        anchor.openView();
        if (!scene.sceneState.startsWith("closing-"))
            return;
        // The way shut begins at the end of the way open: the view is opened once more without
        // a transition, which is at its end at once
        const popup = anchor.popup;
        const exit = popup.exit;
        popup.enter = null;
        popup.exit = null;
        anchor.closeView();
        anchor.openView();
        popup.exit = exit;
        anchor.closeView();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SearchAnchor {
        id: anchor

        x: scene.iconAnchor ? parent.width - 16 - width : 16
        y: scene.iconAnchor ? parent.height - 16 - height : 16
        width: scene.iconAnchor ? implicitWidth : parent.width - 32
        child: scene.iconButton
        suggestions: 3
        text: scene.sceneState === "text" ? "Input text" : ""
        viewHintText: "Search"

        delegate: Suggestion {}
    }
}
