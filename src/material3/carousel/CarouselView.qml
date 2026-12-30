// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its CarouselView (carousel.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQml.Models
import Material3

// A row of items that is scrolled, and whose items change their length as they come in and go
// out: the source's CarouselView (carousel.dart:144), an extra type of this style
// (docs/decisions/0015):
//
//     CarouselView {
//         width: parent.width
//         height: 200
//         itemExtent: 330
//         shrinkExtent: 200
//         onTapped: index => page.open(index)
//
//         Image { source: "one.jpg"; fillMode: Image.PreserveAspectCrop }
//         Image { source: "two.jpg"; fillMode: Image.PreserveAspectCrop }
//     }
//
// or, with a model, of which only the items that are seen are made:
//
//     CarouselView {
//         width: parent.width
//         height: 200
//         flexWeights: [1, 7, 1]
//         itemSnapping: true
//         model: pictures
//
//         delegate: Image {
//             required property url picture
//             source: picture
//             fillMode: Image.PreserveAspectCrop
//         }
//     }
//
// The items are the children declared in it, those of a Repeater among them, or come from model
// and delegate, which win. The carousel has no size of its own. It gives each item its size, its
// place, its visible and its clip: an app binds none of them. An item is as long as it is seen, so
// one that goes out gets narrower, and what is in it is laid out anew: a text does not wrap
// (Text.NoWrap), a picture is cut (Image.PreserveAspectCrop). While it is made, an item of the
// model has no parent yet.
//
// One of the two says how long the items are, the source's constructors:
// - itemExtent: every item has this length, at most that of the carousel, and only the first and
//   the last one seen are shorter, but not shorter than shrinkExtent, 0 by default
//   (carousel.dart:146, 881-887). Infinity is one item at a time.
// - flexWeights: as many items as there are numbers are seen at rest, each as long as its number
//   is a part of all of them: [1, 7, 1] is a large item with a small one on either side
//   (carousel.dart:211). It wins over itemExtent. With consumeMaxWeight, the default, every
//   item can be scrolled to the largest weight, the first and the last one too, with an empty
//   place beside them; without it the carousel ends when the last item is seen in full.
//   shrinkExtent is at most the length of the smallest weight.
//
// orientation is the source's scrollDirection, Qt.Horizontal by default. The first item is at the
// left, in a mirrored layout at the right, and with reverse at the other end. initialItem is the
// item that is shown first, with weights the one on the largest weight; with consumeMaxWeight
// false it is the one at the edge, as in the source (carousel.dart:1763-1765). infinite goes round
// without an end, and leadingItem is a place in the list all the same. An item that is declared
// cannot be seen twice at a time: with infinite, a carousel whose items do not fill it needs a
// model, or it shows an empty surface at the second place.
//
// itemSnapping: when a finger has left it comes to rest on an item, with the source's spring for
// Theme.platform.
// leadingItem is the first item that is seen (its onIndexChanged is onLeadingItemChanged), and
// animateToItem(index) goes to one, in 300 ms or the milliseconds given as the second argument.
//
// tapped(index) is the source's onTap. With enableSplash, the default, the ink of the tap lies over
// the item, which hears nothing itself (carousel.dart:660-673); without it the item hears first,
// so that a button in it works, and what it does not take is a tap on the item
// (carousel.dart:674-676). The ink of a finger's tap begins after 100 ms or with the lift, and not
// at all in a scroll, for the tap competes with it (ink/TapDown.qml).
//
// Around an item padding is free, 4 on every side (carousel.dart:632), or topPadding, leftPadding,
// rightPadding and bottomPadding. Its surface is backgroundColor, surface by default (line 634),
// with the corners radius, 28 (line 639), and the shadow of elevation, 0 (line 635). The item is
// cut to it; without itemClip (Clip.none) it is not, and may reach out. overlayColor is the color
// of the ink, onSurface, at 8 % while hovered and 10 % while focused and pressed (lines 645-655).
//
// Who moves it under the finger: flickable, as in TabBarView. By itself it has Qt's drag. An app
// whose scroller moves it instead sets its interactive to false, writes its contentX or contentY
// and binds both of these; it lets go as contentTaken() is emitted. From the other end (mirrored or
// with reverse) that place runs from 0 down:
//
// - dragging: whether a finger drags it now
// - moving: whether it moves, under the finger or on from there
//
// A mouse does not drag it, as in the source; a wheel and a trackpad scroll it.
//
// The keyboard goes with Tab from item to item among those that are seen, and with the arrows to
// the one beside; Return, Enter and Space tap. Like in the source the focus does not scroll. For
// assistive technology each item is a button that says the texts in it, or the
// Accessible.name the app gives the item.
//
// The corners are cut out of one picture of all items that are seen (a ShaderEffectSource of the
// carousel's size), not of one each. With the radius 0 there is none. The picture begins on a
// pixel of the screen wherever the carousel is, so that a text is as sharp as without it. It is
// drawn anew when an item is, and when the carousel comes to lie at another part of a pixel.
//
// With Theme.styleVariant Theme.Material3Expressive the carousel is the same: the source has no
// other form for it, and Compose Material 3 gives its own one, which is built in another way,
// nothing by the motion scheme (docs/expressive.md).
//
// Known deviations from the source: the items of a model get the padding, the surface and the ink
// too, where CarouselView.builder leaves all of that to the app (carousel.dart:706); without them
// it is padding 0, radius 0, a transparent backgroundColor and enableSplash false. A finger on
// a carousel that comes to rest holds it from its first move on, not from the moment it is down.
// With itemSnapping a finger, a second one, a pen and two fingers on a touchpad differ from the
// source as in a TabBarView: after a touchpad it takes the item nearest to where the momentum of
// the system ends, where the source drops that momentum. Where the system tells of a scroll's
// phases, as macOS does, a touchpad does not pull it past its ends then, where the source's goes a
// part of the way. With an app's own dragging or moving such fingers can still leave it past an
// end, where it follows nobody until its place is written, unless the Flickable is not
// interactive. With more or fewer items an infinite carousel keeps the one that leads, where the
// source counts anew and shows others.
// Without enableSplash a control in an item takes a press in a corner that is cut away, for Qt
// clips input to rectangles; the item itself and its tap do not. What is in an item ends on a whole
// pixel at the straight edges, where Qt cuts it, and its surface shows in the part that is left.
// Qt Quick's software renderer draws no shader: the items are cut to rectangles there. Texts in
// an item are found by a screen reader beside the button that says them.
//
// Not ported: shape other than the radius, shadowColor, the clips hardEdge and
// antiAliasWithSaveLayer, CarouselViewTheme, another curve of animateToItem(), PageStorageKey, and
// CarouselController as an object of its own.
CarouselFlow {
    id: control

    // The items, its children
    default property alias items: contents.data
    // Instead of them
    property var model
    property Component delegate

    property real padding: 4 // carousel.dart:632
    property color backgroundColor: control.Theme.colorScheme.surface // carousel.dart:634
    property real elevation: Elevations.level0 // carousel.dart:635

    // What scrolls
    readonly property Flickable flickable: view

    // For the pictures of the items: whether they are cut out of the picture of all of them
    readonly property bool cutsItems: control.itemClip && control.radius > 0 && control.GraphicsInfo.api !== GraphicsInfo.Software
    readonly property ShaderEffectSource picture: picture

    // The rows of the model once more for each time a row is seen again
    property list<DelegateModel> moreRows

    // The rows for that time: 0 is the first
    function rowsFor(copy: int): DelegateModel {
        while (control.moreRows.length < copy)
            control.moreRows.push(rowsComponent.createObject(control) as DelegateModel);
        return copy === 0 ? rows : control.moreRows[copy - 1];
    }

    leftPadding: control.padding
    topPadding: control.padding
    rightPadding: control.padding
    bottomPadding: control.padding
    radius: Shapes.extraLarge // carousel.dart:639
    overlayColor: control.Theme.colorScheme.onSurface // carousel.dart:645-655

    view: view
    pin: pin
    pictures: pictures
    contents: contents
    buttons: buttons
    mirrored: control.LayoutMirroring.enabled
    macOS: control.Theme.platform === Theme.MacOS
    iOS: control.Theme.platform === Theme.IOS
    rows: control.model !== undefined && control.model !== null && control.delegate !== null ? rows.items.count : -1

    onItemNeeded: (row, copy) => control.give(control.rowsFor(copy).items.create(row))
    onItemReleased: item => item.DelegateModel.inPersistedItems = false
    onModelChanged: control.rowsMoved()
    onDelegateChanged: control.rowsMoved()

    DelegateModel {
        id: rows

        model: control.model
        delegate: control.delegate
        items.onChanged: control.rowsMoved()
    }

    Component {
        id: rowsComponent

        DelegateModel {
            model: control.model
            delegate: control.delegate
        }
    }

    Flickable {
        id: view

        // Its size is that of the carousel (carouselflow.cpp)
        clip: true
        flickableDirection: control.orientation === Qt.Vertical ? Flickable.VerticalFlick : Flickable.HorizontalFlick
        // Two fingers on a touchpad do not pull it past its ends where it snaps. How far they would
        // is in parts of maximumFlickVelocity: with 0 that is no number, and the Flickable keeps it
        // as its place (Qt 6.11.3: qquickflickable.cpp:1359, 1375).
        boundsBehavior: (control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS) && !(control.panned && control.itemSnapping) ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds
        // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
        acceptedButtons: Qt.NoButton

        Item {
            id: pin

            Item {
                id: pictures
            }

            Item {
                id: contents
            }

            // What a button does not take, in a corner that is cut away or beside the items, is no
            // press on an item either: the source's items hear nothing under the ink. A drag is
            // still the Flickable's.
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                visible: control.enableSplash
            }

            Item {
                id: buttons

                // Under the items it hears what they do not take
                z: control.enableSplash ? 1 : -1
            }
        }
    }

    // It comes to rest on an item (carouselflow.h) and does not run on
    Binding {
        view.maximumFlickVelocity: 0
        when: control.itemSnapping
    }

    ShaderEffectSource {
        id: picture

        visible: false
        sourceItem: control.cutsItems ? contents : null
        hideSource: control.cutsItems
        // So that a pixel of it is a pixel of the screen (carouselflow.h)
        sourceRect: control.pictureRect
        textureSize: control.pictureTexture
    }
}
