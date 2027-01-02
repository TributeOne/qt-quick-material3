// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the render object of its chips, _RenderChip,
// lays out and paints (chip.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// The content of a chip: the label, the slot of the avatar with the scrim and the check mark
// of a selected chip, and the delete icon. Not for apps: a helper of RawChip,
// which assigns it as its contentItem and gives it its state, its colors and where its
// container lies. The reference C below is chip.dart.
//
// The places are those of ChipLayout (chiplayout.h), in the coordinates of the chip's
// container, which lies at containerX and containerY in this item; what moves is ChipMotion's
// (chipmotion.h). This item only draws:
// - The label, one line that does not wrap (C:1426-1433), in labelColor, which changes at
//   once with the chip's state (C:1356-1361).
// - The avatar, an item of any kind, in the middle of its slot, a square of the content's
//   height (C:1434-1438, 1861-1862). It becomes a child of the slot. An Icon gets the size and
//   the color of the chip's icon theme, 18 and iconColor (C:1362-1364), as an icon in a list
//   tile gets the tile's color; an item of another kind keeps its size.
// - Over the avatar of a selected chip that shows its check mark a scrim, #191919 at 0x60 of
//   0xff, in the slot's circle (C:51, 2152-2165).
// - The check mark: two strokes in a square of three quarters of the slot, an eighth in
//   (C:2166-2171), from (0.15, 0.45) over (0.4, 0.7) to (0.85, 0.25) of that square, as wide
//   as 2 in a slot of 24 (C:42, 2119-2149), with the butt caps and the miter joins of a Paint
//   (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:1490, 1525, 1535). The first
//   stroke is drawn in the first half of the check mark's way, the second in the other.
// - The delete icon of a chip that can be deleted, by its name, 18 (filter_chip.dart:261,
//   chip.dart:1270-1274) in deleteIconColor, in the middle of its slot, a square of the
//   content's height after the label (C:1256-1274, 1298-1301, 1875-1882). It is drawn while
//   its drawer is not closed (C:1790, 2284-2286), and fades in and out over the 150 ms in
//   which the drawer opens and closes (C:1439-1443; chipmotion.h). The button it belongs to is
//   not here (ChipDeleteButton.qml).
// - All of it through a layer whose opacity is 0x61 of 0xff while the chip is disabled, the
//   label through one, the delete icon through one and the avatar with its scrim and its
//   check mark through another (C:41, 2089-2101, 2177-2253). A layer is only needed where
//   things lie over each other: the slot has one while it is translucent and holds an avatar
//   under a check mark.
//
// Known deviations from the source: the source fades a label out that does not fit (C:1427),
// here it ends in an ellipsis, as a tab's (tabs/TabButton.qml). An avatar that is given or
// taken away while the chip is shown appears and goes at once, where the source fades it in
// and out over 150 ms (C:1434-1438); its slot opens and closes as in the source. The scrim of
// a disabled chip covers the slot's whole circle, where the source's, blended into the
// avatar's layer, covers only what the avatar painted (C:2156-2158, 2198-2204). An Icon as the
// avatar is set to 18, also one that was given another size.
Item {
    id: root

    property string text
    property font font
    // The height of the label's line
    property real lineHeight: 20

    // The chip's state, and whether it is one that can be selected (chipmotion.h)
    property alias selectable: motion.selectable
    property bool selected: false
    property bool interactive: true
    property bool mirrored: false

    // The source's avatar, an item of any kind, and whether a selected chip shows the check
    // mark (C:1448-1449)
    property Item avatar: null
    property bool showCheckmark: true

    // Whether the chip can be deleted, and the name of its delete icon
    property bool deletable: false
    property string deleteIcon: "clear"

    property color labelColor: "#00000000"
    // The color of the chip's icon theme, for an Icon as the avatar
    property color iconColor: "#00000000"
    property color checkmarkColor: "#00000000"
    property color deleteIconColor: "#00000000"

    // Where the chip's container lies in this item, and the width it may have while that is
    // less than it wants
    property real containerX: 0
    property real containerY: 0
    property real availableWidth: Number.POSITIVE_INFINITY

    // The inputs of the layout (chiplayout.h): the chip's padding, the vertical adjustment of
    // the density and the label's scaled font size by 14
    property real leftPadding: 8
    property real topPadding: 8
    property real rightPadding: 8
    property real bottomPadding: 8
    property real densityDy: 0
    property real fontSizeRatio: 1

    // The size the container wants
    readonly property real containerWidth: layout.implicitWidth
    readonly property real containerHeight: layout.implicitHeight

    // The parts, for measuring and tests: the line of the label, the square of the check
    // mark, the circle of the scrim and the square of the delete icon, null while they are
    // not drawn, which is while they are not there
    readonly property Item labelItem: label
    readonly property Item checkmarkItem: checkmarkSlot.item as Item
    readonly property Item scrimItem: scrimSlot.item as Item
    readonly property Item deleteIconItem: deleteSlot.item as Item

    // In the coordinates of the container: the box of the delete icon, and the strip in which
    // a tap is the delete button's, as high as the chip (chiplayout.h)
    readonly property rect deleteIconRect: Qt.rect(layout.deleteX + (layout.contentSize - root.deleteIconSize) / 2, layout.deleteY + (layout.contentSize - root.deleteIconSize) / 2, root.deleteIconSize, root.deleteIconSize)
    readonly property real deleteButtonX: layout.deleteButtonX
    readonly property real deleteButtonWidth: layout.deleteButtonWidth
    // Icon(Icons.clear, size: 18) (filter_chip.dart:261)
    readonly property real deleteIconSize: 18

    // isDrawingCheckmark (C:1789), and the scrim with it over an avatar (C:2153-2154)
    readonly property bool checkmarkShown: root.showCheckmark && motion.checkmarkDrawn
    readonly property bool scrimShown: root.checkmarkShown && root.avatar !== null

    // What is drawn at the moment, for tests: whether something is on its way, the opacity
    // of the content's layers, the scrim's color and the check mark's stroke in its square
    readonly property bool moving: motion.moving
    readonly property real contentOpacity: motion.contentOpacity
    readonly property real deleteIconOpacity: motion.deleteIconOpacity
    // selectionScrimTween of the check mark's value (C:51, 2084-2087, 2157)
    readonly property color scrimColor: root.lerpColor("#00000000", "#60191919", motion.checkmarkValue)
    readonly property real checkmarkStrokeWidth: 2 * layout.contentSize / 24 // C:42, 2122
    // the check color, on the way back from transparent to it by the check mark's value
    // (C:2113-2117)
    readonly property color checkmarkStrokeColor: root.lerpColor("#00000000", root.checkmarkColor, motion.checkmarkFade)
    readonly property list<point> checkmarkPoints: root.checkmarkShown && motion.checkmarkProgress > 0 ? root.checkPoints(motion.checkmarkProgress, layout.checkmarkSize) : []
    // What the stroke along them covers, the shape that is filled (checkbox/checkmarkoutline.h)
    readonly property list<point> checkmarkOutline: CheckMarkOutline.of(root.checkmarkPoints, root.checkmarkStrokeWidth / 2)

    // The avatar the content has made a child of the slot, to let go of it when it is replaced
    property Item adoptedAvatar: null

    // Color.lerp: each component, the alpha too, on its own, not premultiplied (flutter
    // 3.47.9: engine/src/flutter/lib/ui/painting.dart:424-456)
    function lerpColor(a: color, b: color, t: real): color {
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
    }

    // _paintCheck (C:2131-2148) in a square of size: from start to mid while t is below 0.5,
    // then from mid towards end
    function checkPoints(t: real, size: real): list<point> {
        const start = Qt.point(size * 0.15, size * 0.45); // C:2134
        const mid = Qt.point(size * 0.4, size * 0.7); // C:2135
        const end = Qt.point(size * 0.85, size * 0.25); // C:2136
        if (t < 0.5) {
            const strokeT = t * 2;
            return [start, Qt.point(start.x + (mid.x - start.x) * strokeT, start.y + (mid.y - start.y) * strokeT)];
        }
        const strokeT = (t - 0.5) * 2;
        return [start, mid, Qt.point(mid.x + (end.x - mid.x) * strokeT, mid.y + (end.y - mid.y) * strokeT)];
    }

    // IconTheme.merge around the avatar (C:1362-1364). Bound here and not by a Binding. By
    // itself, since Qt compiles no function with another one in it (see defaults in
    // IconButton.qml).
    function styleIcon(icon: Icon): void {
        icon.size = 18; // generated/filter_chip_defaults_m3.g.dart:96
        icon.themeColor = Qt.binding(() => root.iconColor);
    }

    function adoptAvatar(): void {
        const adopted = root.adoptedAvatar;
        const item = root.avatar;
        if (adopted === item)
            return;
        if (adopted !== null) {
            if (adopted.parent === slot) {
                adopted.anchors.centerIn = undefined;
                adopted.parent = null;
            }
            const gone = adopted as Icon;
            if (gone !== null)
                gone.themeColor = "transparent";
        }
        if (item !== null) {
            item.parent = slot;
            // the Stack of the slot's AnimatedSwitcher centers it (flutter 3.47.9:
            // widgets/animated_switcher.dart:231-236), at half pixels too
            item.anchors.alignWhenCentered = false;
            item.anchors.centerIn = slot;
            const icon = item as Icon;
            if (icon !== null)
                root.styleIcon(icon);
        }
        root.adoptedAvatar = item;
    }

    onAvatarChanged: root.adoptAvatar()
    Component.onCompleted: root.adoptAvatar()

    ChipMotion {
        id: motion

        selected: root.selected
        hasAvatar: root.avatar !== null
        deletable: root.deletable
        enabled: root.interactive
    }

    ChipLayout {
        id: layout

        labelWidth: label.implicitWidth
        labelHeight: root.lineHeight
        hasLabel: root.text !== ""
        availableWidth: root.availableWidth
        hasAvatar: root.avatar !== null
        showCheckmark: root.showCheckmark
        avatarDrawer: motion.avatarDrawer
        deleteDrawer: motion.deleteDrawer
        leftPadding: root.leftPadding
        topPadding: root.topPadding
        rightPadding: root.rightPadding
        bottomPadding: root.bottomPadding
        fontSizeRatio: root.fontSizeRatio
        densityDy: root.densityDy
        mirrored: root.mirrored
    }

    // The slot of the avatar: the avatar, the scrim and the check mark, through one layer
    // (C:2177-2209)
    Item {
        id: slot

        x: root.containerX + layout.avatarX
        y: root.containerY + layout.avatarY
        width: layout.contentSize
        height: layout.contentSize
        // with Material 3 Expressive it fades with its slot (chipmotion.h)
        opacity: motion.leadingOpacity
        layer.enabled: slot.opacity < 1 && root.scrimShown

        // The scrim and the check mark are made while they are drawn, which is until the
        // check mark of a chip that is no longer selected has faded (C:1789, 2113-2117):
        // most chips of a list are not selected, and some never show a check mark.

        // in the avatar's border, a circle (C:2155-2165; filter_chip.dart:119)
        Loader {
            id: scrimSlot

            anchors.fill: parent
            z: 1
            active: root.scrimShown

            sourceComponent: Rectangle {
                id: scrim

                radius: scrim.width / 2
                color: root.scrimColor
            }
        }

        Loader {
            id: checkmarkSlot

            x: layout.checkmarkX - layout.avatarX
            y: layout.checkmarkY - layout.avatarY
            z: 2
            width: layout.checkmarkSize
            height: layout.checkmarkSize
            active: root.checkmarkShown

            sourceComponent: Item {
                // it means nothing by itself: the control tells that it is selected
                Accessible.ignored: true

                // The stroke of the check mark with Paint's defaults, butt caps and miter
                // joins (C:2119-2122), drawn as the filled outline of that stroke and not
                // as a stroke of the shape, whose ends Qt does not smooth
                // (checkbox/checkmarkoutline.h)
                Shape {
                    anchors.fill: parent
                    visible: root.checkmarkPoints.length > 0
                    // The renderer that draws the mark with antialiased edges, as the
                    // source's is drawn
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        fillColor: root.checkmarkStrokeColor
                        strokeColor: "transparent"
                        strokeWidth: -1

                        PathPolyline {
                            path: root.checkmarkOutline
                        }
                    }
                }
            }
        }
    }

    // The delete icon in the middle of its slot (the Stack of the slot's AnimatedSwitcher,
    // flutter 3.47.9: widgets/animated_switcher.dart:231-236), at half pixels too. Made
    // while it is drawn: most chips cannot be deleted.
    Loader {
        id: deleteSlot

        x: root.containerX + root.deleteIconRect.x
        y: root.containerY + root.deleteIconRect.y
        active: motion.deleteIconShown
        // through its layer (C:2225-2249)
        opacity: motion.contentOpacity

        sourceComponent: Icon {
            name: root.deleteIcon
            size: root.deleteIconSize
            // IconTheme around the icon (C:1298-1301)
            color: root.deleteIconColor
            // FadeTransition of the AnimatedSwitcher (C:1439-1443)
            opacity: motion.deleteIconOpacity
        }
    }

    // The line of the label and nothing else: as high as its line, the glyphs placed by
    // TextLeading, aligned to its own top (controls/Label.qml). Its implicit width is the
    // width of the one line, and the layout gives it that or the room it has.
    Text {
        id: label

        x: root.containerX + layout.labelX
        y: root.containerY + layout.labelY
        width: layout.labelRoom
        height: label.lineHeight
        // through its layer (C:2225-2249)
        opacity: motion.contentOpacity
        // the control has the name
        Accessible.ignored: true
        text: root.text
        textFormat: Text.PlainText
        // maxLines 1 and softWrap false (C:1429-1430)
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        maximumLineCount: 1
        // TextAlign.start (C:1428), by the layout and not by the letters. Qt turns the side
        // round itself where the text inherits the mirroring.
        horizontalAlignment: root.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        font: root.font
        color: root.labelColor
        lineHeightMode: Text.FixedHeight
        // a fixed line height has to be above 0, also while there is no line
        lineHeight: Math.max(1, root.lineHeight)
        topPadding: TextLeading.topPadding(label.font, label.lineHeight, Text.AlignTop)
        bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, Text.AlignTop)
    }
}
