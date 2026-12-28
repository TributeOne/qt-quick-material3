// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The way through a sequence of steps: the source's Stepper (stepper.dart:212), an extra type of
// this style (docs/decisions/0015), with its names. The steps are Step declarations, its
// children; the app owns the current one:
//
//     Stepper {
//         id: stepper
//
//         width: parent.width
//         onStepTapped: step => stepper.currentStep = step
//         onStepContinue: stepper.currentStep += 1
//         onStepCancel: stepper.currentStep -= 1
//         continueEnabled: stepper.currentStep < 1
//         cancelEnabled: stepper.currentStep > 0
//
//         Step {
//             title: qsTr("Address")
//             isActive: stepper.currentStep >= 0
//             content: TextField { labelText: qsTr("Street") }
//         }
//         Step {
//             title: qsTr("Payment")
//             isActive: stepper.currentStep >= 1
//             content: Label { text: qsTr("By invoice") }
//         }
//     }
//
// Short references in this file: S stepper.dart.
//
// type is Stepper.Vertical, the default (S:223), with every step below the one before and the
// content of the current step under its header, or Stepper.Horizontal, with the steps in one
// row on a surface and the content of the current one below that.
//
// The Stepper never changes currentStep itself: a tap on a step gives stepTapped(step), the
// buttons below the content give stepContinue() and stepCancel(), and the app does what they
// ask for, or not. A step that is Step.Disabled takes no tap; it can still be the current one.
// In the source a button without a callback is disabled (S:292, 297). A signal does not say
// whether anybody listens, so here the app says it: continueEnabled and cancelEnabled, both true
// by default.
//
// controls is a component in the place of the two buttons, the source's controlsBuilder: made
// for each step of a vertical Stepper when it is the current one for the first time, and once for
// a horizontal one, as wide as the content. An item with a property stepIndex, which may be a
// required one, gets the index of its step. It calls the signals itself:
//
//     controls: Row {
//         id: buttons
//
//         required property int stepIndex
//
//         FilledButton {
//             text: buttons.stepIndex === 2 ? qsTr("Send") : qsTr("Next")
//             onClicked: stepper.stepContinue()
//         }
//     }
//
// An item without any height, controls: Item {}, is no controls at all.
//
// Size and scrolling. The Stepper takes the width it is given. A vertical one is as high as its
// steps and does not scroll: it belongs into the Flickable of its page, as every other item of
// this style that is as high as its content (an ExpansionTile). The source's is a ListView that
// shrinks to its content (S:871-873), with physics for the one that lies in another list
// (S:266-267). A tap on a step scrolls the Flickables around it so
// that its header comes to the top of the view, in 200 ms, as in the source (S:885-889). The
// header of a horizontal one stands still, and the content below it scrolls where the Stepper is
// given less height than it wants (S:982-996).
//
// The room of a horizontal header is shared as in the source: every step has the width of its
// icon and its texts in one line, and the lines between them get the rest. Steps that do not fit
// run out of the header: it is the app's to have few and short ones, or a vertical Stepper.
//
// connectorColor and disabledConnectorColor are the two values the source's connectorColor
// resolves to, for a step that is active and for one that is not (S:486-492): of the lines and of
// the circles. Not set, which is the default (assign undefined to go back), the lines are primary
// and #bdbdbd, and the circles primary and onSurface at 0.38, in a dark theme secondary and
// surface. connectorThickness is that of the lines, 1. A Step can have its own.
//
// stepIconWidth and stepIconHeight are between 24 and 80 and equal, or 0, the default, which is 24
// (S:241-254). With a height a horizontal header is 2 of it high, or 2.5 when a step has a label
// (S:458-460, 977). stepIconMargin is the room on all four sides of an icon and in the
// horizontal header around the texts and at the ends of the lines too (S:933, 942); below 0, the
// default, it is 8 above and below the icon, 12 before the texts and 8 beside the lines.
//
// headerHorizontalPadding 24 and headerVerticalPadding 0 are the source's headerPadding, the four
// content paddings its contentPadding: 60 at the start, 24 at the end and 24 below in a vertical
// Stepper, 24 on every side in a horizontal one (S:128-134). The start is on the right in a
// mirrored layout. elevation, 2, is that of the horizontal header (S:973).
//
// Motion, all of it 200 ms: the content of a step opens and closes along fastOutSlowIn while it
// fades, the height below a horizontal header goes to that of another content, and colors
// change. The icon of a step whose state changes is another one at once; only a change between an
// error and another state that follows right upon another change is faded, as the source has it
// (steplook.h). In a Stepper that nobody sees, hidden or wholly scrolled out, all of it changes at
// once; a step that is out of the view of one that is in sight moves as the others, since what is
// below it moves with it.
//
// Keyboard: the headers are reached with the Tab key and clicked with Space, Return and Enter; a
// disabled one is left out. The focus of an item in a content that goes away goes to the header
// of the step it belongs to, and to none where that step is disabled.
//
// For assistive technology a header is a button whose name is what it shows, one below the other:
// the number or the exclamation mark, the label, the title; the subtitle is its description, and
// on iOS a part of the name. Which step is the current one is not told, as in the source; an app
// that wants to tell it binds Accessible.description of headerAt(). The texts of the two buttons
// are English, for the app to translate (docs/decisions/0018).
//
// Nothing has a fill but the header of a horizontal Stepper, which is the color scheme's surface:
// a vertical one shows what it lies on.
//
// Material 3 Expressive has no form of its own: the source keeps the buttons in their Material 3
// form and has nothing else (S:646-650), and Compose Material 3 has no stepper.
//
// Parts, for measuring and tests: headerAt(index), the button that is the header of a step, with
// its iconItem, titleItem, subtitleItem and labelItem; bodyAt(index), the box in which a content
// is seen, one for all steps in a horizontal Stepper; controlsItem, what is below the content of
// the current step; and background, the surface of a horizontal header, else null.
//
// Known deviations from the source: a content is as wide as its room, where the source has one
// that is narrower in the middle of a vertical Stepper; what is to stand elsewhere is laid out in
// it. A color of another theme is there at once, where the source's fades. The focus is shown
// when the keyboard gave it (visualFocus). What the source asserts is
// not checked: that currentStep is one of the steps (S:240), here none is open then; that the icon
// sizes are between 24 and 80 and equal (S:241-254); that no Stepper is in another one
// (S:1005-1015). And the number of the steps may change, which the source forbids (S:258, 443).
//
// Not ported: controller, physics and clipBehavior, since the Stepper is no scroller;
// margin (S:364), which the source takes and uses nowhere; the shadow, the border, the gradient
// and the index style of a StepStyle (Step's icon can have them); stepIconBuilder, whose place
// Step.icon has; a stepIconMargin with different sides.
StepperFrame {
    id: root

    // S:53-59
    enum StepperType {
        Vertical,
        Horizontal
    }

    default property list<Step> steps

    property int type: Stepper.Vertical

    // Whether the buttons of the default controls can be pressed
    property bool continueEnabled: true
    property bool cancelEnabled: true
    // What is in the place of the default controls; null: the buttons
    property Component controls: null

    property real elevation: 2 // S:973
    property real contentStartPadding: root.type === Stepper.Horizontal ? 24 : 60
    property real contentEndPadding: 24
    property real contentTopPadding: root.type === Stepper.Horizontal ? 24 : 0
    property real contentBottomPadding: 24

    readonly property Item background: (horizontalLoader.item as HorizontalSteps)?.surfaceItem ?? null
    readonly property Item controlsItem: root.type === Stepper.Horizontal ? (horizontalLoader.item as HorizontalSteps)?.controlsItem ?? null : (verticalLoader.item as VerticalSteps)?.controlsOf(root.currentStep) ?? null

    readonly property bool mirrored: root.LayoutMirroring.enabled

    // A tap on a step, by its index from 0 on
    signal stepTapped(int step)
    // The buttons below the content, or the app's own controls
    signal stepContinue
    signal stepCancel

    // The header of a step; null outside
    function headerAt(index: int): Item {
        return root.type === Stepper.Horizontal ? (horizontalLoader.item as HorizontalSteps)?.headerAt(index) ?? null : (verticalLoader.item as VerticalSteps)?.headerAt(index) ?? null;
    }

    // The box in which the content of a step is seen; null outside
    function bodyAt(index: int): Item {
        return root.type === Stepper.Horizontal ? (horizontalLoader.item as HorizontalSteps)?.bodyItem ?? null : (verticalLoader.item as VerticalSteps)?.bodyAt(index) ?? null;
    }

    colorScheme: root.Theme.colorScheme
    dark: root.Theme.dark

    // of the one that is there: a Loader keeps the size of an item that is gone
    implicitWidth: root.type === Stepper.Horizontal ? horizontalLoader.implicitWidth : verticalLoader.implicitWidth
    implicitHeight: root.type === Stepper.Horizontal ? horizontalLoader.implicitHeight : verticalLoader.implicitHeight

    Component {
        id: defaultControls

        StepControls {
            continueEnabled: root.continueEnabled
            cancelEnabled: root.cancelEnabled
            onContinued: root.stepContinue()
            onCanceled: root.stepCancel()
        }
    }

    // _buildVertical (S:870-902)
    component VerticalSteps: Item {
        id: vertical

        // An item of a Repeater is no property: this one changes when another item takes a place,
        // also where as many steps come as go
        property int revision: 0

        // The widest header, for a Stepper without a width
        readonly property real widest: {
            let widest = 0;
            for (let i = 0; i < stepRepeater.count; ++i)
                widest = Math.max(widest, vertical.stepAt(i)?.header.implicitWidth ?? 0);
            return widest;
        }

        function stepAt(index: int): VerticalStep {
            return vertical.revision >= 0 ? stepRepeater.itemAt(index) as VerticalStep : null;
        }

        function headerAt(index: int): Item {
            return vertical.stepAt(index)?.header ?? null;
        }

        function bodyAt(index: int): Item {
            return vertical.stepAt(index)?.body ?? null;
        }

        function controlsOf(index: int): Item {
            return index < stepRepeater.count ? vertical.stepAt(index)?.controlsItem ?? null : null;
        }

        implicitWidth: vertical.widest
        implicitHeight: column.implicitHeight

        Column {
            id: column

            width: parent.width

            Repeater {
                id: stepRepeater

                model: root.steps
                onItemAdded: ++vertical.revision

                VerticalStep {
                    width: column.width
                }
            }
        }
    }

    component VerticalStep: Item {
        id: verticalStep

        required property Step modelData
        required property int index

        readonly property StepHeader header: stepHeader
        readonly property StepBody body: stepBody
        readonly property Item controlsItem: verticalControls.content

        readonly property bool isCurrent: verticalStep.index === root.currentStep
        readonly property bool isLast: verticalStep.index === root.steps.length - 1
        // Whether it was the current one: the controls are made then
        property bool wasCurrent: false

        implicitHeight: stepHeader.height + stepBody.height

        onIsCurrentChanged: {
            if (verticalStep.isCurrent)
                verticalStep.wasCurrent = true;
        }
        Component.onCompleted: {
            if (verticalStep.isCurrent)
                verticalStep.wasCurrent = true;
        }

        StepHeader {
            id: stepHeader

            width: parent.width
            stepper: root
            step: verticalStep.modelData
            index: verticalStep.index
            previousActive: verticalStep.index > 0 && (root.steps[verticalStep.index - 1]?.isActive ?? false)
            isFirst: verticalStep.index === 0
            isLast: verticalStep.isLast
            onClicked: {
                root.scrollToTop(verticalStep);
                root.stepTapped(verticalStep.index);
            }
        }

        // The line beside the content, in the middle of the width of an icon, 24 from the start
        // whatever the padding of the header is (S:830-848)
        Rectangle {
            id: line

            readonly property real start: 24 + root.iconSideMargin + (root.iconWidth - line.width) / 2

            x: root.mirrored ? parent.width - line.start - line.width : line.start
            y: stepHeader.height
            width: root.connectorThickness
            height: stepBody.height
            visible: !verticalStep.isLast && line.height > 0
            antialiasing: true
            color: stepHeader.look.lineColor
        }

        StepBody {
            id: stepBody

            y: stepHeader.height
            width: parent.width
            height: implicitHeight
            open: verticalStep.isCurrent
            header: stepHeader
            panel: verticalPanel

            Item {
                id: verticalPanel

                readonly property real start: root.contentStartPadding + root.iconSideMargin // S:823-826
                readonly property real contentX: root.mirrored ? root.contentEndPadding : verticalPanel.start
                readonly property real contentWidth: Math.max(0, verticalPanel.width - verticalPanel.start - root.contentEndPadding)

                height: root.contentTopPadding + verticalContent.height + verticalControls.height + root.contentBottomPadding
                // It fades as one picture, as the source's. One that the graphics card may be
                // unable to hold is not made: what is in it fades piece by piece then.
                layer.enabled: verticalPanel.opacity > 0 && verticalPanel.opacity < 1 && verticalPanel.height * Screen.devicePixelRatio <= 4096

                StepSlot {
                    id: verticalContent

                    x: verticalPanel.contentX
                    y: root.contentTopPadding
                    width: verticalPanel.contentWidth
                    height: implicitHeight
                    content: verticalStep.modelData.content
                }

                StepSlot {
                    id: verticalControls

                    x: verticalPanel.contentX
                    y: verticalContent.y + verticalContent.height
                    width: verticalPanel.contentWidth
                    height: implicitHeight
                    stepIndex: verticalStep.index
                    component: verticalStep.wasCurrent ? root.controls ?? defaultControls : null
                }
            }
        }
    }

    // _buildHorizontal (S:904-999)
    component HorizontalSteps: Item {
        id: horizontal

        // As in VerticalSteps, for the steps and for their contents
        property int tabRevision: 0
        property int slotRevision: 0

        readonly property Item surfaceItem: surface
        readonly property Item bodyItem: contentBody
        readonly property Item controlsItem: horizontalControls.content

        readonly property bool anyLabel: {
            for (let i = 0; i < root.steps.length; ++i) {
                if (root.steps[i].label !== "")
                    return true;
            }
            return false;
        }
        // The height of the header without its padding (S:977): given by the icon's, or that of
        // the highest step
        readonly property real givenRowHeight: root.stepIconHeight > 0 ? root.stepIconHeight * (horizontal.anyLabel ? 2.5 : 2) : -1
        readonly property real rowHeight: {
            if (horizontal.givenRowHeight >= 0)
                return horizontal.givenRowHeight;
            let highest = 0;
            for (let i = 0; i < tabRepeater.count; ++i)
                highest = Math.max(highest, horizontal.tabAt(i)?.implicitHeight ?? 0);
            return highest;
        }
        // The steps have the width they want, and what is left is shared by the lines between them
        readonly property real tabsWidth: {
            let sum = 0;
            for (let i = 0; i < tabRepeater.count; ++i)
                sum += horizontal.tabAt(i)?.implicitWidth ?? 0;
            return sum;
        }
        readonly property int connectorCount: Math.max(0, root.steps.length - 1)
        readonly property real connectorMargin: root.stepIconMargin >= 0 ? root.stepIconMargin : 8 // S:942
        readonly property real connectorRoom: horizontal.connectorCount > 0 ? Math.max(0, (horizontal.width - 2 * root.headerHorizontalPadding - horizontal.tabsWidth) / horizontal.connectorCount) : 0

        // Where step index begins, from the start of the header
        function startOf(index: int): real {
            let start = root.headerHorizontalPadding;
            for (let i = 0; i < index; ++i)
                start += (horizontal.tabAt(i)?.implicitWidth ?? 0) + horizontal.connectorRoom;
            return start;
        }

        function tabAt(index: int): StepTab {
            return horizontal.tabRevision >= 0 ? tabRepeater.itemAt(index) as StepTab : null;
        }

        function headerAt(index: int): Item {
            return horizontal.tabAt(index);
        }

        implicitWidth: 2 * root.headerHorizontalPadding + horizontal.tabsWidth + horizontal.connectorCount * 2 * horizontal.connectorMargin
        implicitHeight: surface.height + flickable.contentHeight

        ElevationShadow {
            anchors.fill: surface
            elevation: surface.animatedElevation
            color: root.Theme.colorScheme.shadow // material.dart:460
        }

        // Material (S:972-973), whose color is the theme's canvasColor (material.dart:453-455,
        // theme_data.dart:548)
        Rectangle {
            id: surface

            property real animatedElevation: root.elevation

            width: parent.width
            height: 2 * root.headerVerticalPadding + horizontal.rowHeight
            color: root.Theme.colorScheme.surface

            Behavior on animatedElevation {
                NumberAnimation {
                    duration: 200 // constants.dart:39
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Easings.legacy // material.dart:544
                }
            }

            // Below what is on the surface, as the ink of the source
            Repeater {
                model: tabRepeater.count

                StepTabInk {
                    id: ink

                    required property int index

                    anchors.fill: parent
                    tab: horizontal.tabAt(ink.index)
                    tabRect: ink.tab ? Qt.rect(ink.tab.x, ink.tab.y, ink.tab.width, ink.tab.height) : Qt.rect(0, 0, 0, 0)
                }
            }

            Repeater {
                id: tabRepeater

                model: root.steps
                onItemAdded: ++horizontal.tabRevision

                StepTab {
                    id: tab

                    required property Step modelData
                    readonly property real start: horizontal.startOf(tab.index)

                    x: root.mirrored ? surface.width - tab.start - tab.width : tab.start
                    y: (surface.height - tab.height) / 2
                    width: implicitWidth
                    height: Math.min(implicitHeight, horizontal.rowHeight)
                    stepper: root
                    step: tab.modelData
                    anyLabel: horizontal.anyLabel
                    rowHeight: horizontal.givenRowHeight
                    onClicked: root.stepTapped(tab.index)

                    // The line to the next step (S:940-955), beside the step and no part of it
                    Rectangle {
                        id: connector

                        x: root.mirrored ? -horizontal.connectorRoom + horizontal.connectorMargin : tab.width + horizontal.connectorMargin
                        y: (tab.height - connector.height) / 2
                        width: Math.max(0, horizontal.connectorRoom - 2 * horizontal.connectorMargin)
                        height: tab.modelData.connectorThickness >= 0 ? tab.modelData.connectorThickness : root.connectorThickness
                        visible: tab.index < root.steps.length - 1
                        antialiasing: true
                        color: tab.look.ownLineColor
                    }
                }
            }
        }

        Flickable {
            id: flickable

            readonly property bool overflows: flickable.contentHeight > flickable.height

            y: surface.height
            width: parent.width
            height: Math.max(0, parent.height - surface.height)
            contentWidth: flickable.width
            contentHeight: root.contentTopPadding + contentBody.height + horizontalControls.height + root.contentBottomPadding
            clip: flickable.overflows
            flickableDirection: Flickable.AutoFlickIfNeeded
            // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
            acceptedButtons: Qt.NoButton
            // the scroll behavior of the platform, as in the style's dialogs
            boundsBehavior: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds

            StepBody {
                id: contentBody

                x: root.mirrored ? root.contentEndPadding : root.contentStartPadding
                y: root.contentTopPadding
                width: Math.max(0, flickable.width - root.contentStartPadding - root.contentEndPadding)
                height: implicitHeight
                resting: true
                open: true
                panel: horizontal.slotRevision >= 0 && root.currentStep < slotRepeater.count ? slotRepeater.itemAt(root.currentStep) : null

                Repeater {
                    id: slotRepeater

                    model: root.steps
                    onItemAdded: ++horizontal.slotRevision

                    // All contents stay, and one is seen (S:959-968)
                    StepSlot {
                        id: slot

                        required property Step modelData
                        required property int index

                        height: implicitHeight
                        visible: false
                        header: horizontal.tabAt(slot.index)
                        content: slot.modelData.content
                    }
                }
            }

            StepSlot {
                id: horizontalControls

                x: contentBody.x
                y: contentBody.y + contentBody.height
                width: contentBody.width
                height: implicitHeight
                stepIndex: root.currentStep
                component: root.controls ?? defaultControls
            }
        }
    }

    Loader {
        id: verticalLoader

        width: root.width
        active: root.type !== Stepper.Horizontal

        sourceComponent: VerticalSteps {}
    }

    Loader {
        id: horizontalLoader

        width: root.width
        height: root.height
        active: root.type === Stepper.Horizontal

        sourceComponent: HorizontalSteps {}
    }
}
