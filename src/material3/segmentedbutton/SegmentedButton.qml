// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its SegmentedButton (segmented_button.dart:135) with
// the Material 3 defaults (generated/segmented_button_defaults_m3.g.dart) and its render
// object (segmented_button.dart:789).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A row of segments of which one or more are selected: the source's SegmentedButton. The
// segments are ButtonSegment declarations, its children; the selection is a list of their
// indices, which the app owns:
//
//     SegmentedButton {
//         id: range
//
//         selected: [0]
//         onSelectionChanged: selection => range.selected = selection
//
//         ButtonSegment { label: qsTr("Day") }
//         ButtonSegment { label: qsTr("Week") }
//         ButtonSegment { label: qsTr("Month") }
//     }
//
// The references SB and DEF below are segmented_button.dart and
// generated/segmented_button_defaults_m3.g.dart.
//
// The selection (SB:503-526): a tap on a segment asks for a new selection with
// selectionChanged(), and only when it differs from selected. Without
// multiSelectionEnabled the tapped segment replaces the selection; with it, the tap
// toggles the segment. A tap that would leave nothing selected does nothing unless
// emptySelectionAllowed, which also lets a tap take away the only selected segment. The
// button never changes selected itself: the app assigns what it was asked for, or not.
// enabled: false is the source's onSelectionChanged of null (SB:467): every segment is
// disabled. What the source asserts (SB:162-164: at least one segment, a selection that is
// not empty unless allowed, at most one selected unless multiSelectionEnabled) is not
// checked; the button shows what it is given.
//
// A segment without a label shows its icon in the label's place, alone in the middle, or
// after the check while it is selected (SB:580-586); such segments and segments with a
// label can be in one button.
//
// The layout (SB:970-1032): every segment is as wide as the widest segment would be by
// itself, a TextButton with its label and its icon, and as high as the tallest of them at
// that width; the button is their number times that width. A width given to the button
// is split into equal segments, also where it is narrower than their content: their labels
// then wrap, and all segments grow. A height given to the button is the segments' height.
// In a mirrored layout the first segment is on the right (SB:1070-1075).
//
// The look (SB:1080-1182): the segments (see SegmentedButtonSegment.qml) are drawn inside
// the stadium of the outline, which is 40 high, changed by the density, in the middle of
// the tap target; between two segments a divider of 1 in the color of the outline, centered
// on their boundary and as high as the outline. The outline is the color scheme's outline,
// onSurface at 0.12 while the button is disabled (DEF:83-88). The source draws the outline
// over the segments; here it is the background below them, which draws the same, since
// nothing of a segment reaches the stroke: the source clips every segment to the stadium
// inside the outline (SB:1082-1103). The fill and the state layer of a segment are drawn
// in that shape already; a label or an icon that reaches out of it, the lines of a label in
// a button given a height lower than they need, has the segments drawn through a clip to the
// stadium, which is there only while something reaches out.
//
// Focus and keyboard: each enabled segment is a focus stop of its own, which Space, Return
// and Enter select; the arrow keys do nothing. The focus shows on the segment as on a
// TextButton. For assistive technology each segment is a button, selected while it is
// selected (SB:651-657), named by its label with its segment's tooltip as description, or,
// without a label, named by the tooltip.
//
// A segment with a tooltip shows it in a Tooltip around the segment's button (SB:63,
// 647-648), which a mouse resting on the segment or a long press of a finger shows
// (Tooltip.qml).
//
// Parts, read-only, for measuring and tests: background is the container, the outline as
// drawn (an Outline); itemAt(i) is the button of segment i, with its own parts
// (background, labelItem, iconItem), dividerAt(i) the divider between the segments i and
// i + 1. The button itself is the tap target; contentItem holds the segments.
//
// Not ported: style (ButtonStyle) and styleFrom, the themes, the segments' value
// (the index is used), iconAlignment, the vertical direction,
// expandedInsets (an app gives the button a width), the outline in two colors where some
// segments are disabled (the outline then has the enabled color, SB:1162-1181; a divider
// between two disabled segments has the disabled one), the semantic flag of a group of
// which one is selected (SB:654, which Qt's accessibility has no counterpart of), and the
// splash InkSparkle. Known deviations from the source: those of TextButton (see
// TextButton.qml).
T.Control {
    id: root

    // The segments, in their order (SB:173)
    default property list<ButtonSegment> segments

    // The indices of the selected segments (SB:190). The app owns the selection: the button
    // only asks for a change (selectionChanged)
    property list<int> selected

    // Whether more than one segment can be selected (SB:213, default false at :155)
    property bool multiSelectionEnabled: false

    // Whether nothing may be selected (SB:225, default false at :156)
    property bool emptySelectionAllowed: false

    // Whether a selected segment shows the selected icon in place of its own icon (SB:449,
    // default true at :159)
    property bool showSelectedIcon: true

    // The selected icon, by its name as Icon has it: the source's selectedIcon (SB:458),
    // Icons.check by default (DEF:95)
    property string selectedIconName: "check"

    // Asked for when a tap changes the selection: the source's onSelectionChanged (SB:200,
    // called at :522-524). selection is the new list of indices.
    signal selectionChanged(list<int> selection)

    // The button of segment index, for measuring and tests; null outside
    function itemAt(index: int): Item {
        return index >= 0 && index < segmentRepeater.count ? segmentRepeater.itemAt(index) : null;
    }

    // The divider between the segments index and index + 1, for measuring and tests; null
    // outside
    function dividerAt(index: int): Item {
        return index >= 0 && index < dividerRepeater.count ? dividerRepeater.itemAt(index) : null;
    }

    implicitWidth: root.leftPadding + root.rightPadding + root.segments.length * layout.widestSegment()
    implicitHeight: root.topPadding + root.bottomPadding + layout.tallestSegment()
    // The outline in the middle of the tap target (SB:1082-1084)
    topInset: layout.tapTargetPadding / 2
    bottomInset: layout.tapTargetPadding / 2
    // textStyle (DEF:18)
    font: root.Theme.textTheme.labelLarge.font

    // BorderSide of DEF:83-88 on the StadiumBorder of DEF:89, the enabled one or, while the
    // button is disabled, the disabled one (SB:666-672, 717); the disabled one too where
    // every segment is disabled (SB:1166-1168)
    background: Outline {
        radius: Shapes.full
        strokeWidth: 1 // flutter: painting/borders.dart:71
        color: root.enabled && layout.anyEnabled ? layout.enabledSide : layout.disabledSide
    }

    contentItem: Item {
        id: layout

        // The values the source takes for the padding of the tap target (SB:673-703): the
        // density of the theme, the font size of labelLarge, the padding of the style,
        // which the defaults do not set (EdgeInsets.zero, SB:677-678), and TextButton's
        // minimum height of 40 (SB:689). The font size is the style's number, which the text
        // scale leaves as it is (SB:683-684, decision 0026).
        readonly property point density: root.Theme.visualDensity.baseSizeAdjustment
        readonly property real fontSize: root.Theme.textTheme.labelLarge.fontSize
        readonly property real buttonHeight: Math.max(layout.fontSize + 2 * layout.density.y, 40 + layout.density.y)
        // The room above and below the outline (SB:697-703), with kMinInteractiveDimension
        // (constants.dart:27)
        readonly property real tapTargetPadding: root.Theme.tapTargetSize === Theme.Padded ? Math.max(0, root.Theme.minInteractiveDimension + layout.density.y - layout.buttonHeight) : 0

        readonly property int count: root.segments.length
        readonly property real segmentWidth: layout.count > 0 ? layout.width / layout.count : 0

        // The sides (DEF:83-88)
        readonly property color enabledSide: root.Theme.colorScheme.outline
        readonly property color disabledSide: Qt.rgba(root.Theme.colorScheme.onSurface.r, root.Theme.colorScheme.onSurface.g, root.Theme.colorScheme.onSurface.b, 0.12)
        readonly property bool anyEnabled: layout.enabledCount() > 0

        // The widest segment by its content (SB:978-981)
        function widestSegment(): real {
            let widest = 0;
            for (let i = 0; i < segmentRepeater.count; ++i) {
                const item = segmentRepeater.itemAt(i);
                if (item)
                    widest = Math.max(widest, item.implicitWidth);
            }
            return widest;
        }

        // The tallest segment at the width it has (SB:984-989)
        function tallestSegment(): real {
            let tallest = 0;
            for (let i = 0; i < segmentRepeater.count; ++i) {
                const item = segmentRepeater.itemAt(i);
                if (item)
                    tallest = Math.max(tallest, item.implicitHeight);
            }
            return tallest;
        }

        function enabledCount(): int {
            let enabled = 0;
            for (let i = 0; i < root.segments.length; ++i) {
                if (root.segments[i].enabled)
                    ++enabled;
            }
            return enabled;
        }

        function isSelected(index: int): bool {
            return root.selected.indexOf(index) >= 0;
        }

        // The place of segment index from the left: the first one on the left, or on the
        // right in a mirrored layout (SB:1070-1075)
        function visualIndex(index: int): int {
            return root.mirrored ? layout.count - 1 - index : index;
        }

        // The divider between index and index + 1: enabled side unless both are disabled
        // (SB:1138-1141), the disabled one while the button is (SB:717)
        function dividerColor(index: int): color {
            if (!root.enabled || index + 1 >= root.segments.length)
                return layout.disabledSide;
            return root.segments[index].enabled || root.segments[index + 1].enabled ? layout.enabledSide : layout.disabledSide;
        }

        function sameSet(a: list<int>, b: list<int>): bool {
            if (a.length !== b.length)
                return false;
            for (let i = 0; i < a.length; ++i) {
                if (b.indexOf(a[i]) < 0)
                    return false;
            }
            return true;
        }

        // A tap on segment index (SB:503-526)
        function press(index: int) {
            if (!root.enabled)
                return;
            const current = root.selected;
            const tapped = layout.isSelected(index);
            const onlySelectedSegment = current.length === 1 && tapped;
            if (!root.emptySelectionAllowed && onlySelectedSegment)
                return;
            const toggle = root.multiSelectionEnabled || (root.emptySelectionAllowed && onlySelectedSegment);
            const updated = [];
            if (toggle) {
                for (let i = 0; i < current.length; ++i) {
                    if (current[i] !== index)
                        updated.push(current[i]);
                }
                if (!tapped)
                    updated.push(index);
            } else {
                updated.push(index);
            }
            if (!layout.sameSet(updated, current))
                root.selectionChanged(updated);
        }

        // The stadium inside the outline, which the source clips every segment to
        // (SB:1082-1103): the outline's box, in the middle of the tap target, taken in by
        // the stroke's inset of 1 (flutter: painting/borders.dart:303,
        // painting/stadium_border.dart:86-91), with the radius of half its height
        readonly property rect clipRect: Qt.rect(1, layout.tapTargetPadding / 2 + 1, Math.max(0, layout.width - 2), Math.max(0, layout.height - layout.tapTargetPadding - 2))
        readonly property real clipRadius: Math.min(layout.clipRect.width, layout.clipRect.height) / 2

        // Whether a label or an icon reaches out of that stadium. The fill and the state
        // layer of a segment never do (see SegmentedButtonSegment.qml), so the clip only
        // cuts something then, and is drawn only then.
        readonly property bool contentOverflows: {
            for (let i = 0; i < segmentRepeater.count; ++i) {
                const item = segmentRepeater.itemAt(i) as SegmentedButtonSegment;
                if (!item || !item.contentItem)
                    continue;
                const parts = [item.labelItem, item.iconItem];
                for (const part of parts) {
                    if (!part || !part.visible || part.width <= 0 || part.height <= 0)
                        continue;
                    const place = layout.placeOf(part);
                    const left = place.x;
                    const top = place.y;
                    if (!layout.inClip(left, top) || !layout.inClip(left + part.width, top) || !layout.inClip(left, top + part.height) || !layout.inClip(left + part.width, top + part.height))
                        return true;
                }
            }
            return false;
        }

        // The place of a part of a segment in the segments' box, which has the layout's
        // coordinates: the places of the part and of every item above it added up, at any
        // depth (the icon in a label's place is inside a Loader). Reading them makes the
        // binding of contentOverflows follow each; none of them is transformed.
        function placeOf(part: Item): point {
            let x = 0;
            let y = 0;
            for (let at = part; at && at !== segmentBox; at = at.parent) {
                x += at.x;
                y += at.y;
            }
            return Qt.point(x, y);
        }

        // Whether the point is inside the stadium of clipRect; a rectangle is inside when
        // its four corners are, since the stadium is convex
        function inClip(x: real, y: real): bool {
            const area = layout.clipRect;
            const radius = layout.clipRadius;
            const cx = Math.max(area.x + radius, Math.min(x, area.x + area.width - radius));
            const cy = Math.max(area.y + radius, Math.min(y, area.y + area.height - radius));
            return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= radius * radius + 0.0001;
        }

        // The segments, which the clip below draws in place of themselves while it cuts
        // something
        Item {
            id: segmentBox

            anchors.fill: parent

            Repeater {
                id: segmentRepeater

                model: root.segments

                delegate: SegmentedButtonSegment {
                    id: segmentItem

                    required property ButtonSegment modelData
                    required property int index

                    objectName: segmentItem.modelData.buttonObjectName
                    segment: segmentItem.modelData
                    x: layout.visualIndex(segmentItem.index) * layout.segmentWidth
                    width: layout.segmentWidth
                    height: layout.height
                    selected: layout.isSelected(segmentItem.index)
                    showSelectedIcon: root.showSelectedIcon
                    selectedIcon: root.selectedIconName
                    leftEnd: layout.visualIndex(segmentItem.index) === 0
                    rightEnd: layout.visualIndex(segmentItem.index) === layout.count - 1
                    // half the tap target's padding and the outline's stroke (SB:1082-1088)
                    verticalInset: layout.tapTargetPadding / 2 + 1
                    // the direction of the whole button (SB:533, 720)
                    LayoutMirroring.enabled: root.mirrored
                    onClicked: layout.press(segmentItem.index)
                }
            }
        }

        // The clip of SB:1082-1103 while a label or an icon reaches out of the stadium: the
        // segments taken as a picture of the stadium's box and drawn cut to the stadium,
        // antialiased as the source's clipPath. Below the dividers, which the source draws
        // unclipped.
        ShaderEffectSource {
            id: clipPicture

            visible: false
            sourceItem: layout.contentOverflows ? segmentBox : null
            hideSource: layout.contentOverflows
            sourceRect: layout.clipRect
            textureSize: Qt.size(Math.ceil(layout.clipRect.width * root.Screen.devicePixelRatio), Math.ceil(layout.clipRect.height * root.Screen.devicePixelRatio))
            smooth: true
        }

        ShaderEffect {
            id: clip

            // one unit around the stadium for its antialiased edge
            readonly property real margin: 1
            readonly property size itemSize: Qt.size(clip.width, clip.height)
            readonly property point shapeOrigin: Qt.point(clip.margin, clip.margin)
            readonly property size shapeSize: Qt.size(layout.clipRect.width, layout.clipRect.height)
            readonly property size radii: Qt.size(layout.clipRadius, layout.clipRadius)
            readonly property color shadowColor: "#00000000"
            readonly property color borderColor: "#00000000"
            readonly property real shadowSigma: 0
            readonly property real shadowSpread: 0
            readonly property real shadowOuter: 0
            readonly property real hasPicture: 1
            readonly property real borderWidth: 0
            readonly property ShaderEffectSource picture: clipPicture

            objectName: "segmentClip"
            visible: layout.contentOverflows
            x: layout.clipRect.x - clip.margin
            y: layout.clipRect.y - clip.margin
            width: layout.clipRect.width + 2 * clip.margin
            height: layout.clipRect.height + 2 * clip.margin
            // a picture clipped to a rounded rectangle (the module's shader of the
            // Cupertino magnifier and toolbar)
            fragmentShader: "qrc:/qt/qml/Material3/textfield/cupertinoshape.frag.qsb"
        }

        // The dividers, over the segments (SB:1137-1145): a line of the side's width (1)
        // on the boundary, from the outline's top to its bottom, with butt ends
        Repeater {
            id: dividerRepeater

            model: Math.max(0, layout.count - 1)

            delegate: Rectangle {
                id: divider

                required property int index

                // the left edge of the later segment, or in a mirrored layout of the earlier
                x: (root.mirrored ? layout.count - 1 - divider.index : divider.index + 1) * layout.segmentWidth - divider.width / 2
                y: layout.tapTargetPadding / 2
                z: 1
                width: 1 // flutter: painting/borders.dart:71
                height: Math.max(0, layout.height - layout.tapTargetPadding)
                color: layout.dividerColor(divider.index)
                // The source's paints are antialiased (flutter 3.47.9:
                // engine/src/flutter/lib/ui/painting.dart:1381-1387): a line on a boundary
                // between two pixels is half in each
                antialiasing: true
            }
        }
    }
}
