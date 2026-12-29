// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its toolbar of a selection for a finger
// (text_selection_toolbar.dart) with the buttons the adaptive toolbar gives it
// (adaptive_text_selection_toolbar.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): where it stands
// (widgets/text_selection_toolbar_layout_delegate.dart) and its fade (widgets/
// text_selection.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The toolbar of a selection on Android and iOS with Theme.StyleControls: the inside
// of TextSelectionHandles and not for apps. It lies in the same place as the handles, above
// them (flutter: widgets/text_selection.dart:1654-1659).
//
// Short references: text_selection_toolbar.dart unless named otherwise; "layout delegate" is
// flutter: widgets/text_selection_toolbar_layout_delegate.dart.
//
// Where. 8 above the selection's top (anchorAbove) when the bar of 44 fits there with 8 to
// spare to the window's edge, else 20 below its bottom (anchorBelow, kHandleSize - 2), centered
// on the anchor and at least 8 from the window's sides (:24-25, :76, :84-110; layout delegate
// :57-86). The anchors and the window are in the parent's coordinates.
//
// The buttons that fit the window's width less 16 are in a row; where they do not, the rest wait
// behind a "more" button at the end (:452-506): opened, it shows them in a column with a back
// button below them, or above them where the toolbar is below its anchor (:580-630), with the
// trailing edge where the row's was (:287-318). The change of size is animated over 140 ms,
// linearly, and shows the middle of the new size meanwhile (:181-184, the AnimatedSize).
Item {
    id: root

    // Where the window is, and the two anchors, in the parent's coordinates
    property rect bounds
    property point anchorAbove
    property point anchorBelow
    // The texts of the buttons, in their order
    property list<string> labels
    property bool mirrored: false
    // The selection is in view; else the toolbar fades out
    // (flutter: widgets/text_selection.dart:1588)
    property bool inView: true
    // The editor whose selection it is: a press on the toolbar is no press outside its field
    // (pressoutside.h)
    property Item selectionOf: null

    // The parts, for measurement and tests: the container (the Material), the buttons by their
    // index among labels while they are shown, and the "more" or back button
    readonly property Item containerItem: container
    readonly property Item overflowItem: root.lastFits >= 0 ? overflow : null

    // _kToolbarHeight, _kToolbarContentDistance (:24-25); kToolbarScreenPadding (cupertino's
    // text_selection_toolbar.dart, 8)
    readonly property real toolbarHeight: 44
    readonly property real distance: 8
    readonly property real screenPadding: 8
    readonly property real radius: root.toolbarHeight / 2

    // The room inside the window's padding (:96-98)
    readonly property rect inner: Qt.rect(root.bounds.x + root.screenPadding, root.bounds.y + root.screenPadding, Math.max(0, root.bounds.width - 2 * root.screenPadding), Math.max(0, root.bounds.height - 2 * root.screenPadding))
    // :86-92
    readonly property real aboveY: root.anchorAbove.y - root.distance
    readonly property bool fitsAbove: root.toolbarHeight <= root.aboveY - root.distance - root.inner.y
    readonly property point anchor: root.fitsAbove ? Qt.point(root.anchorAbove.x, root.aboveY) : Qt.point(root.anchorBelow.x, root.anchorBelow.y + 20)

    property bool overflowOpen: false
    // The size change of the opening and closing is animated; a new set of buttons is not
    // (:147-160)
    property bool animates: false
    // The width of the row, kept for the trailing edge (:286-296)
    property real closedWidth: -1

    // The child before the first one that does not fit, counted with the "more" button as the
    // first child, or -1 when all fit (:452-488)
    readonly property int lastFits: {
        const max = root.inner.width;
        let width = overflow.width;
        let last = -1;
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as TextSelectionToolbarButton;
            if (!button)
                return -1;
            width += button.implicitWidth;
            if (width > max && last === -1)
                last = i;
        }
        // what overflows only by the "more" button fits without it (:480-487)
        if (last !== -1 && last === buttons.count - 1 && width - overflow.width <= max)
            return -1;
        return last;
    }
    readonly property bool open: root.overflowOpen && root.lastFits >= 0

    // What the content of the container is in size (:510-630)
    readonly property real rowWidth: {
        let width = root.lastFits >= 0 ? overflow.width : 0;
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as TextSelectionToolbarButton;
            if (button && root.paints(i, root.lastFits, false))
                width += button.implicitWidth;
        }
        return width;
    }
    readonly property real columnWidth: {
        let width = overflow.width;
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as TextSelectionToolbarButton;
            if (button && root.paints(i, root.lastFits, true))
                width = Math.max(width, button.implicitWidth);
        }
        return width;
    }
    readonly property real contentWidth: root.open ? root.columnWidth : root.rowWidth
    readonly property real contentHeight: {
        if (!root.open)
            return root.toolbarHeight;
        let height = overflow.height;
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as TextSelectionToolbarButton;
            if (button && root.paints(i, root.lastFits, true))
                height += button.implicitHeight;
        }
        return height;
    }

    signal triggered(int index)

    function buttonAt(index: int): TextSelectionToolbarButton {
        const button = buttons.itemAt(index) as TextSelectionToolbarButton;
        return button && button.visible ? button : null;
    }

    // Whether the button of an index is painted (:491-507): one after lastFits is in the column,
    // one up to it in the row
    function paints(index: int, lastFits: int, open: bool): bool {
        return lastFits === -1 || (index + 1 > lastFits) === open;
    }

    function toggleOverflow() {
        root.animates = true;
        root.overflowOpen = !root.overflowOpen;
    }

    // A new set of buttons closes the column, and its sizes are not animated (:147-169)
    onLabelsChanged: {
        root.animates = false;
        root.overflowOpen = false;
        root.closedWidth = -1;
        if (root.contentWidth > 0)
            root.closedWidth = root.contentWidth;
    }
    onContentWidthChanged: {
        if (!root.open && root.closedWidth < 0 && root.contentWidth > 0)
            root.closedWidth = root.contentWidth;
    }

    // the size of _TextSelectionToolbarTrailingEdgeAlign around the animated size (:298-309)
    width: root.closedWidth < 0 || frame.width > root.closedWidth ? frame.width : root.closedWidth
    height: frame.height
    // layout delegate :57-86
    x: root.inner.x + (root.anchor.x - root.inner.x - root.width / 2 < 0 ? 0 : root.anchor.x - root.inner.x + root.width / 2 > root.inner.width ? root.inner.width - root.width : root.anchor.x - root.inner.x - root.width / 2)
    y: root.fitsAbove ? Math.max(root.inner.y, root.anchor.y - root.height) : root.anchor.y
    // It fades in when it comes and out and in with the selection's place, in 150 ms, linearly
    // (flutter: widgets/text_selection.dart:1588, :1937-1960)
    opacity: 0
    // the field's direction, for the buttons' labels
    LayoutMirroring.enabled: root.mirrored
    LayoutMirroring.childrenInherit: true

    Behavior on opacity {
        NumberAnimation {
            duration: 150
        }
    }

    Component.onCompleted: {
        root.opacity = Qt.binding(() => root.inView ? 1 : 0);
        if (root.contentWidth > 0)
            root.closedWidth = root.contentWidth;
    }

    // The AnimatedSize: the new size at once inside, cut to the size on its way, in its middle
    // (:181-184)
    Item {
        id: frame

        x: root.mirrored ? 0 : root.width - frame.width
        width: root.contentWidth
        height: root.contentHeight
        clip: root.animates

        Behavior on width {
            enabled: root.animates

            NumberAnimation {
                duration: 140
            }
        }

        Behavior on height {
            enabled: root.animates

            NumberAnimation {
                duration: 140
            }
        }

        // _TextSelectionToolbarContainer (:744-784): rounded by half the toolbar's height,
        // elevation 1, white or 0xff424242 on the default color scheme, else its surface
        Item {
            x: (frame.width - root.contentWidth) / 2
            y: (frame.height - root.contentHeight) / 2
            width: root.contentWidth
            height: root.contentHeight

            ElevationShadow {
                anchors.fill: parent
                radius: root.radius
                elevation: 1
                color: root.Theme.colorScheme.shadow
            }

            Rectangle {
                id: container

                anchors.fill: parent
                radius: root.radius
                color: root.Theme.colorSchemeSeed.valid || "surface" in root.Theme.colorSchemeOverrides ? root.Theme.colorScheme.surface : root.Theme.dark ? "#ff424242" : "#ffffffff"
                antialiasing: true
            }

            Repeater {
                id: buttons

                model: root.labels.length

                TextSelectionToolbarButton {
                    id: button

                    required property int index
                    // what comes before it in the row or the column
                    readonly property real before: button.offset(button.index, root.lastFits, root.open)

                    function offset(index: int, lastFits: int, open: bool): real {
                        let sum = 0;
                        for (let i = 0; i < index; ++i) {
                            const other = buttons.itemAt(i) as TextSelectionToolbarButton;
                            if (other && root.paints(i, lastFits, open))
                                sum += open ? other.implicitHeight : other.implicitWidth;
                        }
                        return sum;
                    }

                    visible: root.paints(button.index, root.lastFits, root.open)
                    text: root.labels[button.index] ?? ""
                    position: button.index
                    count: root.labels.length
                    // In the row in their order from the start, the "more" button after them, each
                    // 44 high (:452-456, :510-577). In the column below each other, the back
                    // button above them where the toolbar is below its anchor, each as wide as
                    // the column (:580-666).
                    x: root.open ? 0 : root.mirrored ? root.rowWidth - button.before - button.width : button.before
                    y: root.open ? button.before + (root.fitsAbove ? 0 : overflow.height) : 0
                    width: root.open ? root.columnWidth : button.implicitWidth
                    height: root.open ? button.implicitHeight : root.toolbarHeight
                    // Clip.antiAlias of the container: a button at its ends is rounded there
                    topLeftRadius: (root.open ? button.y : button.x) < 0.01 ? root.radius : 0
                    bottomLeftRadius: root.open ? (button.y + button.height > root.contentHeight - 0.01 ? root.radius : 0) : button.topLeftRadius
                    topRightRadius: root.open ? button.topLeftRadius : button.x + button.width > root.contentWidth - 0.01 ? root.radius : 0
                    bottomRightRadius: root.open ? button.bottomLeftRadius : button.topRightRadius

                    onClicked: root.triggered(button.index)
                }
            }

            // The "more" and back button (:198-211, :786-815): an IconButton, 44 high in the row
            // at its end, below or above the column
            Item {
                id: overflow

                visible: root.lastFits >= 0
                x: root.open || root.mirrored ? 0 : root.rowWidth - overflow.width
                y: root.open && root.fitsAbove ? root.contentHeight - overflow.height : 0
                width: more.implicitWidth
                height: root.open ? more.implicitHeight : root.toolbarHeight

                IconButton {
                    id: more

                    anchors.centerIn: parent
                    // Icons.more_vert, Icons.arrow_back (:202)
                    icon.name: root.overflowOpen ? "arrow_back" : "more_vert"
                    // MaterialLocalizations' backButtonTooltip and moreButtonTooltip (:208-210;
                    // material_localizations.dart:1077, 1089)
                    tooltip: root.overflowOpen ? qsTr("Back") : qsTr("More")

                    onClicked: root.toggleOverflow()
                }
            }
        }
    }
}
