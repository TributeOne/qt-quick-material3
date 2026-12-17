// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Cupertino library (the package cupertino_ui 1.1.8,
// https://github.com/flutter/packages): its toolbar of a selection
// (text_selection_toolbar.dart) with the buttons the adaptive toolbar gives it (material_ui
// 1.13.0's adaptive_text_selection_toolbar.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): where it stands
// (widgets/text_selection_toolbar_layout_delegate.dart) and its fade (widgets/
// text_selection.dart).
// Copyright 2013 The Flutter Authors (cupertino_ui, material_ui), Copyright 2014 The Flutter
// Authors (the framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// The toolbar of a selection on iOS with Theme.StyleControls when no tool shows the system's
// edit menu (Theme.selectionMenu, decision 0024): the inside of TextSelectionHandles and not
// for apps. It is the fallback, a port of what the source draws and does, as the source shows
// it where the system's menu is not there (material_ui: text_field.dart:928-935).
//
// Short references: text_selection_toolbar.dart of cupertino_ui; "layout delegate" is flutter:
// widgets/text_selection_toolbar_layout_delegate.dart.
//
// Where. Inside the window less 8 on every side (kToolbarScreenPadding, :74-111), the anchors'
// x kept 26 from the window's sides (_kArrowScreenPadding, :23-24, :88-99): its arrow's tip 8
// above anchorAbove (_kToolbarContentDistance, :20-21) where the toolbar fits there, else 8 below
// anchorBelow, and the toolbar centered on the anchor within the padding (layout delegate
// :57-86). The anchor that lays it out is the padded one, so the toolbar stands 8 to the right of
// the arrow's tip where it is not pushed in, as in the source (:100-111, :256-265).
//
// Look. A rounded rectangle of radius 8 (:17-18) with an arrow of 14 by 7 (:22-23) to the anchor,
// in 0xFFF6F6F6 or 0xFF222222 by the brightness (:33-36); in the light a shadow of black at 0.2
// with a blur of 15 around the rectangle and the arrow's height (:76-82, :335-346). The buttons
// in a row, all as high as the highest less the arrow's height above and below (:197-212,
// :783-799), with a divider of one physical pixel in 0xFFD6D6D6 or 0xFF424242 (:37-40,
// :560-563) after each that is not the last.
//
// Pages. The buttons that do not fit the window's width less 16 go to further pages
// (:822-899): a chevron after the last button of a page that has a next one, and before the
// first of a page that has one before it. A chevron or a swipe across the buttons turns the
// page: the buttons fade out and in again in 125 ms each and the size changes in 125 ms,
// decelerating (:32, :420-505). A new set of buttons begins on the first page (:473-482).
// The row runs from left to right in either direction of the text, as the source lays it out.
Item {
    id: root

    // Where the window is, and the two anchors, in the parent's coordinates
    property rect bounds
    property point anchorAbove
    property point anchorBelow
    // The texts of the buttons, in their order
    property list<string> labels
    // The selection is in view; else the toolbar fades out (flutter:
    // widgets/text_selection.dart:1588)
    property bool inView: true
    // The editor whose selection it is: a press on the toolbar is no press outside its field
    // (pressoutside.h)
    property Item selectionOf: null

    // The page shown, and the one it turns to
    property int page: 0
    property int nextPage: -1

    // The parts, for measurement and tests: the rounded rectangle without the arrow, and the
    // buttons by their index among labels while they are shown
    readonly property Item containerItem: body
    readonly property bool above: root.fitsAbove

    // _kToolbarBorderRadius, _kToolbarContentDistance, _kToolbarArrowSize, _kArrowScreenPadding,
    // kToolbarScreenPadding (:17-24, :74)
    readonly property real radius: 8
    readonly property real distance: 8
    readonly property size arrowSize: Qt.size(14, 7)
    readonly property real arrowScreenPadding: 26
    readonly property real screenPadding: 8
    readonly property real dividerWidth: 1 / root.Screen.devicePixelRatio

    // The anchors in the padded window (:84-111)
    readonly property real paddedWidth: Math.max(0, root.bounds.width - 2 * root.screenPadding)
    readonly property point adjustedAbove: Qt.point(root.clampX(root.anchorAbove.x - root.bounds.x), root.anchorAbove.y - root.bounds.y - root.distance - root.screenPadding)
    readonly property point adjustedBelow: Qt.point(root.clampX(root.anchorBelow.x - root.bounds.x), root.anchorBelow.y - root.bounds.y + root.distance - root.screenPadding)

    // The height of the buttons with the arrow's room above and below (:783-799), and the
    // toolbar's without one of them (:233-245)
    readonly property real itemsHeight: {
        let height = Math.max(back.implicitHeight, next.implicitHeight);
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as CupertinoTextSelectionToolbarButton;
            if (button)
                height = Math.max(height, button.implicitHeight);
        }
        return height;
    }
    readonly property real shapeHeight: root.itemsHeight - root.arrowSize.height
    // _isAbove and the layout delegate's fitsAbove: the same test (:217, layout delegate :68)
    readonly property bool fitsAbove: root.adjustedAbove.y >= root.shapeHeight

    // The row of the page shown (:807-899): x of every button (-1: not shown), the chevrons'
    // and the width
    readonly property var layout: root.computeLayout(root.page, root.naturalWidths, root.paddedWidth, back.implicitWidth, next.implicitWidth, root.dividerWidth)
    // the width every button wants
    readonly property var naturalWidths: {
        const widths = [];
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as CupertinoTextSelectionToolbarButton;
            widths.push(button ? button.implicitWidth : 0);
        }
        return widths;
    }

    signal triggered(int index)

    function clampX(x: real): real {
        return Math.max(root.arrowScreenPadding, Math.min(x, root.bounds.width - root.arrowScreenPadding));
    }

    function computeLayout(page: int, naturals: var, maxWidth: real, backWidth: real, nextWidth: real, divider: real): var {
        const count = naturals.length;
        const xs = [];
        const widths = [];
        let position = 0;
        let width = 0;
        let current = 0;
        for (let i = 0; i < count; ++i) {
            xs.push(-1);
            widths.push(0);
            if (current > page)
                continue;
            // the last button may fill the first page without the next chevron (:843-848)
            let pagination = current === 0 ? (i === count - 1 ? 0 : nextWidth) : backWidth + nextWidth;
            let w = Math.min(naturals[i], Math.max(0, maxWidth - pagination));
            if (position + pagination + w > maxWidth) {
                current += 1;
                position = backWidth + divider;
                pagination = backWidth + nextWidth;
                w = Math.min(naturals[i], Math.max(0, maxWidth - pagination));
            }
            if (current === page) {
                xs[i] = position;
                widths[i] = w;
            }
            position += w + divider;
            if (current === page)
                width = position;
        }
        let nextX = -1;
        if (current > 0) {
            if (page !== current) {
                nextX = width;
                width += nextWidth;
            }
        } else {
            width -= divider;
        }
        return {
            "xs": xs,
            "widths": widths,
            "width": Math.max(width, root.arrowSize.width + 2 * root.radius),
            "nextX": nextX,
            "backX": page > 0 ? 0 : -1,
            "hasNext": page !== current,
            "hasPrevious": page > 0
        };
    }

    function buttonAt(index: int): CupertinoTextSelectionToolbarButton {
        const button = buttons.itemAt(index) as CupertinoTextSelectionToolbarButton;
        return button && button.visible ? button : null;
    }

    readonly property Item backItem: root.layout.backX >= 0 ? back : null
    readonly property Item nextItem: root.layout.nextX >= 0 ? next : null

    function turn(to: int) {
        if (to < 0 || (to > root.page && !root.layout.hasNext))
            return;
        root.nextPage = to;
        fade.from = items.opacity;
        fade.to = 0;
        fade.restart();
    }

    // A new set of buttons begins on the first page, shown (:473-482)
    onLabelsChanged: {
        fade.stop();
        root.nextPage = -1;
        root.page = 0;
        items.opacity = 1;
    }

    // layout delegate :57-86, in the padded window
    x: root.bounds.x + root.screenPadding + root.centerOn((root.fitsAbove ? root.adjustedAbove : root.adjustedBelow).x, root.width, root.paddedWidth)
    y: root.bounds.y + root.screenPadding + (root.fitsAbove ? Math.max(0, root.adjustedAbove.y - root.shapeHeight) : root.adjustedBelow.y)
    width: root.layout.width
    height: root.shapeHeight
    // It fades in when it comes and out and in with the selection's place, in 150 ms, linearly
    // (flutter: widgets/text_selection.dart:1588, :1937-1960)
    opacity: 0

    function centerOn(position: real, width: real, max: real): real {
        if (position - width / 2 < 0)
            return 0;
        if (position + width / 2 > max)
            return max - width;
        return position - width / 2;
    }

    // The AnimatedSize of 125 ms, decelerating (:497-499)
    Behavior on width {
        enabled: root.opacity > 0

        NumberAnimation {
            duration: 125
            easing.type: Easing.OutQuad
        }
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 150
        }
    }

    Component.onCompleted: root.opacity = Qt.binding(() => root.inView ? 1 : 0)

    // The buttons fade out, the page turns, they fade in (:420-456)
    NumberAnimation {
        id: fade

        target: items
        property: "opacity"
        duration: 125 * Math.abs(fade.to - fade.from)

        onFinished: {
            if (fade.to === 0) {
                if (root.nextPage >= 0)
                    root.page = root.nextPage;
                root.nextPage = -1;
                fade.from = 0;
                fade.to = 1;
                fade.restart();
            }
        }
    }

    // The shadow below, in the light only (:76-82, :335-346): the rectangle with the arrow's
    // height added at its bottom
    ShaderEffect {
        id: shadow

        readonly property real margin: 30
        readonly property real shadowTop: root.fitsAbove ? 0 : root.arrowSize.height
        readonly property size itemSize: Qt.size(shadow.width, shadow.height)
        readonly property point shapeOrigin: Qt.point(shadow.margin, shadow.margin)
        readonly property size shapeSize: Qt.size(root.width, root.shapeHeight)
        readonly property size radii: Qt.size(root.radius, root.radius)
        readonly property color shadowColor: Qt.rgba(0, 0, 0, 0.2)
        readonly property color borderColor: "transparent"
        // the sigma of the blur radius 15 (flutter 3.47.9: engine/src/flutter/lib/ui/
        // painting.dart:8712-8719)
        readonly property real shadowSigma: 15 * 0.57735 + 0.5
        readonly property real shadowSpread: 0
        readonly property real shadowOuter: 0
        readonly property real hasPicture: 0
        readonly property real borderWidth: 0
        readonly property Item picture: nothing

        visible: !root.Theme.dark
        x: -shadow.margin
        y: shadow.shadowTop - shadow.margin
        width: root.width + 2 * shadow.margin
        height: root.shapeHeight + 2 * shadow.margin
        fragmentShader: "qrc:/qt/qml/Material3/textfield/cupertinoshape.frag.qsb"
    }

    // No picture for the shader
    Item {
        id: nothing

        width: 1
        height: 1
        visible: false
        layer.enabled: true
    }

    // The rounded rectangle with its arrow (:247-310)
    Shape {
        id: shape

        readonly property color fill: root.Theme.dark ? "#ff222222" : "#fff6f6f6"
        readonly property real bodyTop: root.fitsAbove ? 0 : root.arrowSize.height
        readonly property real bodyBottom: shape.bodyTop + root.shapeHeight - root.arrowSize.height
        // the tip at the anchor, kept from the corners (:261-270)
        readonly property real tipX: Math.max(root.radius + root.arrowSize.width / 2, Math.min(root.bounds.x + (root.fitsAbove ? root.adjustedAbove.x : root.adjustedBelow.x) - root.x, root.width - root.arrowSize.width / 2 - root.radius))
        readonly property real r: root.radius

        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: shape.fill
            strokeColor: "transparent"
            startX: shape.r
            startY: shape.bodyTop

            // the top, with the arrow up when the toolbar is below
            PathLine {
                x: root.fitsAbove ? shape.r : shape.tipX - root.arrowSize.width / 2
                y: shape.bodyTop
            }

            PathLine {
                x: root.fitsAbove ? shape.r : shape.tipX
                y: root.fitsAbove ? shape.bodyTop : 0
            }

            PathLine {
                x: root.fitsAbove ? shape.r : shape.tipX + root.arrowSize.width / 2
                y: shape.bodyTop
            }

            PathLine {
                x: root.width - shape.r
                y: shape.bodyTop
            }

            PathArc {
                x: root.width
                y: shape.bodyTop + shape.r
                radiusX: shape.r
                radiusY: shape.r
            }

            PathLine {
                x: root.width
                y: shape.bodyBottom - shape.r
            }

            PathArc {
                x: root.width - shape.r
                y: shape.bodyBottom
                radiusX: shape.r
                radiusY: shape.r
            }

            // the bottom, with the arrow down when the toolbar is above
            PathLine {
                x: root.fitsAbove ? shape.tipX + root.arrowSize.width / 2 : shape.r
                y: shape.bodyBottom
            }

            PathLine {
                x: root.fitsAbove ? shape.tipX : shape.r
                y: root.fitsAbove ? shape.bodyBottom + root.arrowSize.height : shape.bodyBottom
            }

            PathLine {
                x: root.fitsAbove ? shape.tipX - root.arrowSize.width / 2 : shape.r
                y: shape.bodyBottom
            }

            PathLine {
                x: shape.r
                y: shape.bodyBottom
            }

            PathArc {
                x: 0
                y: shape.bodyBottom - shape.r
                radiusX: shape.r
                radiusY: shape.r
            }

            PathLine {
                x: 0
                y: shape.bodyTop + shape.r
            }

            PathArc {
                x: shape.r
                y: shape.bodyTop
                radiusX: shape.r
                radiusY: shape.r
            }
        }
    }

    // The rectangle without the arrow, which cuts the buttons and alone takes presses (:313-329)
    Item {
        id: body

        y: shape.bodyTop
        width: root.width
        height: root.shapeHeight - root.arrowSize.height
        clip: true

        Item {
            id: items

            // the buttons' room reaches the arrow's height above and below the rectangle
            y: -root.arrowSize.height
            width: root.layout.width
            height: root.itemsHeight

            // a swipe across the buttons turns the page by its direction (:419-428)
            DragHandler {
                id: swipe

                target: null
                yAxis.enabled: false

                onActiveChanged: {
                    if (swipe.active)
                        return;
                    const velocity = swipe.centroid.velocity.x;
                    if (velocity > 0 && root.layout.hasPrevious)
                        root.turn(root.page - 1);
                    else if (velocity < 0 && root.layout.hasNext)
                        root.turn(root.page + 1);
                }
            }

            Repeater {
                id: buttons

                model: root.labels.length

                CupertinoTextSelectionToolbarButton {
                    id: button

                    required property int index

                    visible: (root.layout.xs[button.index] ?? -1) >= 0
                    text: root.labels[button.index] ?? ""
                    x: root.layout.xs[button.index] ?? 0
                    width: root.layout.widths[button.index] ?? 0
                    height: root.itemsHeight

                    onClicked: root.triggered(button.index)

                    // the divider after it, but after the last button (:552-565)
                    Rectangle {
                        visible: button.index < root.labels.length - 1
                        x: button.width
                        width: root.dividerWidth
                        height: button.height
                        color: root.Theme.dark ? "#ff424242" : "#ffd6d6d6"
                    }
                }
            }

            CupertinoTextSelectionToolbarButton {
                id: back

                chevron: -1
                visible: root.layout.backX >= 0
                height: root.itemsHeight

                onClicked: root.turn(root.page - 1)

                Rectangle {
                    x: back.width
                    width: root.dividerWidth
                    height: back.height
                    color: root.Theme.dark ? "#ff424242" : "#ffd6d6d6"
                }
            }

            CupertinoTextSelectionToolbarButton {
                id: next

                chevron: 1
                visible: root.layout.nextX >= 0
                x: root.layout.nextX
                height: root.itemsHeight

                onClicked: root.turn(root.page + 1)
            }
        }
    }
}
