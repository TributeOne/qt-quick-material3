// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its CircleAvatar (circle_avatar.dart), with what the
// Flutter framework 3.47.9 (https://github.com/flutter/flutter) does for it: the
// AnimatedContainer (widgets/implicit_animations.dart) with its constraints and its
// decorations (painting/box_decoration.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound

import QtQuick
import Material3

// A circle that stands for a person: the initials, or an image cut to the circle. The
// source's CircleAvatar (circle_avatar.dart:73), an extra type of this style
// (docs/decisions/0015):
//
//     CircleAvatar {
//         text: qsTr("AH")
//         foregroundImage: account.pictureUrl
//     }
//
// text is the source's child where that is a Text, the initials; child is one of any other
// kind, the one item declared in it, an Icon for example, which gets foregroundColor and its
// own 24 (circle_avatar.dart:267-268). Either lies in the middle, and child wins over text. The
// text is never larger than its style's size: Theme.textScale is 1 in the avatar
// (circle_avatar.dart:264-266), so that it does not grow out of the circle.
//
// backgroundColor is primaryContainer and foregroundColor onPrimaryContainer
// (circle_avatar.dart:211-218). Each is that also where an app sets the other one: with
// Material 3 the source chooses no color by the brightness of the other (lines 219-229 are for
// Material 2). The text style is titleMedium (circle_avatar.dart:213-215).
//
// backgroundImage and foregroundImage are the source's two images, each the URL of anything
// that Qt Quick's Image loads: a file, a resource, the network, an image provider. A relative
// URL counts from the document the avatar is in, as an Image's does. An image is decoded at its
// full size, as in the source, so an app gives small pictures. An image
// covers the avatar's box, cut off where it is longer (BoxFit.cover), and is cut to the
// circle. From below: the color, the background image, the text or the child, the foreground
// image (circle_avatar.dart:240-272). So whatever lies below shows until an image has loaded,
// and stays where it does not load: the background image is what the foreground image falls
// back to, and the text or the color what both do. backgroundImageError() and
// foregroundImageError() tell that an image could not be loaded.
//
// radius is half of the avatar's size, 20 without one (circle_avatar.dart:184-205). In its
// place minRadius and maxRadius say between what it may lie, 0 and no end by default; a radius
// that is set wins over both. NaN, their default, is none. They give the implicit size:
// - with maxRadius twice that, since the avatar takes all the room it may have;
// - with minRadius alone twice that, or the size of the text or the child where it is larger.
// A width and a height that an app or a layout sets win over them, as the room that the parent
// gives does in the source. The circle is then as large as the shorter side, in the middle
// (flutter: painting/box_decoration.dart:436-438).
//
// A change of the color, of the radius, of minRadius and maxRadius and of an image takes 200 ms,
// linearly (circle_avatar.dart:239, constants.dart:39, flutter:
// widgets/implicit_animations.dart:288), all of it in one go that starts again with every
// change (flutter: widgets/implicit_animations.dart:387-407). So a new image fades over the one
// before, and the first background image fades in. A foreground image where there was none
// appears at once, and one that is taken away goes at once; neither starts anything, so a
// change on its way goes on (flutter: widgets/implicit_animations.dart:421-441). The color of the
// text and of an icon, and a size that an app sets, change at once.
// While the avatar is hidden the time passes too, as it does in the source for one that is
// offstage or whose ticker is muted (flutter: scheduler/ticker.dart:62-64).
//
// As the leading of a ListTile it has the size it has there in the source. The slot of a chip's
// avatar takes an item in the size it has and does not stretch it: give the avatar the size of
// the slot, which is its parent there.
//
//     FilterChip {
//         text: qsTr("Ada")
//
//         avatar: CircleAvatar {
//             width: parent?.width ?? 0
//             height: width
//             text: qsTr("A")
//         }
//     }
//
// It takes no press. For assistive technology the text is a text, and an image is nothing, as
// in the source: say who it is in the name of what the avatar stands in.
//
// With Theme.styleVariant Theme.Material3Expressive it is the same: neither the source nor
// Compose Material 3 has another form for it (docs/expressive.md).
//
// Parts, for measuring and tests: background is the circle, labelItem the lines of the text,
// null while it is not shown, backgroundImageItem and foregroundImageItem hold the images,
// null while there is none.
//
// Known deviations from the source: while a translucent image fades over another, a little more
// of the lower one is seen (CircleAvatarImages.qml). A radius that goes to or from a maxRadius
// without an end changes at once; the source asserts that this does not happen (flutter:
// rendering/box.dart:499-503). A child larger than the avatar keeps its size and reaches out,
// where the source makes it smaller. A child has the font and the color it brings, but for the
// color of an Icon: the source gives them to every text in it (circle_avatar.dart:267-271). text
// is there for initials.
//
// Not ported: an image of another kind than what a URL names, and what an error was, which
// Qt Quick prints and does not hand on.
Item {
    id: control

    // An item in place of the text
    default property Item child: null
    property string text

    property color backgroundColor: control.Theme.colorScheme.primaryContainer // circle_avatar.dart:218
    property color foregroundColor: control.Theme.colorScheme.onPrimaryContainer // circle_avatar.dart:212

    property url backgroundImage
    property url foregroundImage

    // circle_avatar.dart:150, 166, 182; NaN is the source's null
    property real radius: NaN
    property real minRadius: NaN
    property real maxRadius: NaN

    readonly property Item background: circle
    readonly property Item labelItem: holder.labelled ? label : null
    readonly property Item backgroundImageItem: (backgroundImages.item as CircleAvatarImages)?.count > 0 ? backgroundImages.item as Item : null
    readonly property Item foregroundImageItem: (foregroundImages.item as CircleAvatarImages)?.count > 0 ? foregroundImages.item as Item : null

    // The image could not be loaded: the source's onBackgroundImageError and
    // onForegroundImageError (circle_avatar.dart:132, 136)
    signal backgroundImageError
    signal foregroundImageError

    // The least and the greatest side with the content: Center takes all the room of a
    // bounded side and is as large as its child on one without an end (flutter:
    // rendering/shifted_box.dart:478-497)
    implicitWidth: isFinite(motion.maxDiameter) ? motion.maxDiameter : Math.max(motion.minDiameter, control.child?.width ?? (holder.labelled ? label.implicitWidth : 0))
    implicitHeight: isFinite(motion.maxDiameter) ? motion.maxDiameter : Math.max(motion.minDiameter, control.child?.height ?? (holder.labelled ? label.implicitHeight : 0))

    onChildChanged: holder.adopt()
    onForegroundColorChanged: holder.tint(control.child as Icon)

    Component.onCompleted: {
        motion.jump();
        motion.ready = true;
    }

    // The AnimatedContainer: what it shows now, and the way there from what it showed when the
    // last change came
    QtObject {
        id: motion

        property bool ready: false

        // What is asked for (circle_avatar.dart:184-205)
        readonly property color targetColor: control.backgroundColor
        readonly property bool sized: !isNaN(control.radius) || !isNaN(control.minRadius) || !isNaN(control.maxRadius)
        readonly property real targetMin: 2 * (!motion.sized ? 20 : !isNaN(control.radius) ? control.radius : !isNaN(control.minRadius) ? control.minRadius : 0)
        readonly property real targetMax: 2 * (!motion.sized ? 20 : !isNaN(control.radius) ? control.radius : !isNaN(control.maxRadius) ? control.maxRadius : Infinity)
        readonly property string targetBackground: motion.urlOf(control.backgroundImage)
        readonly property string targetForeground: motion.urlOf(control.foregroundImage)

        // What is shown
        property color color
        property real minDiameter: 40
        property real maxDiameter: 40

        property color beginColor
        property real beginMin: 40
        property real beginMax: 40
        property color endColor
        property real endMin: 40
        property real endMax: 40

        property real progress: 1

        // From the document the avatar is declared in, not from this one; none stays none
        function urlOf(image: url): string {
            return image.toString() === "" ? "" : Qt.resolvedUrl(image, control).toString();
        }

        function lerp(a: real, b: real, t: real): real {
            return isFinite(a) && isFinite(b) ? a + (b - a) * t : b;
        }

        function update(): void {
            const a = motion.beginColor;
            const b = motion.endColor;
            const t = motion.progress;
            // Color.lerp: each component on its own, not premultiplied (flutter 3.47.9:
            // engine/src/flutter/lib/ui/painting.dart:424-456)
            motion.color = Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
            motion.minDiameter = motion.lerp(motion.beginMin, motion.endMin, t);
            motion.maxDiameter = motion.lerp(motion.beginMax, motion.endMax, t);
        }

        function aim(): void {
            motion.endColor = motion.targetColor;
            motion.endMin = motion.targetMin;
            motion.endMax = motion.targetMax;
        }

        // The images are made with the first one: most avatars have one or none. Those of the
        // background stay, so that one that is taken away can fade out.
        function makeImages(): void {
            backgroundImages.active = backgroundImages.active || motion.targetBackground !== "";
            foregroundImages.active = motion.targetForeground !== "";
        }

        // Without a way: the first look
        function jump(): void {
            motion.aim();
            motion.progress = 1;
            motion.update();
            motion.makeImages();
            (backgroundImages.item as CircleAvatarImages)?.jump(motion.targetBackground);
            (foregroundImages.item as CircleAvatarImages)?.jump(motion.targetForeground);
        }

        function start(): void {
            if (!motion.ready) {
                motion.jump();
                return;
            }
            motion.beginColor = motion.color;
            motion.beginMin = motion.minDiameter;
            motion.beginMax = motion.maxDiameter;
            motion.aim();
            motion.makeImages();
            (backgroundImages.item as CircleAvatarImages)?.turnTo(motion.targetBackground);
            (foregroundImages.item as CircleAvatarImages)?.turnTo(motion.targetForeground);
            motion.progress = 0;
            way.restart();
        }

        // null to an image and an image to null start nothing and stop nothing (flutter:
        // widgets/implicit_animations.dart:421-441)
        function turnForeground(): void {
            const images = foregroundImages.item as CircleAvatarImages;
            if (motion.targetForeground !== "" && images?.count > 0) {
                motion.start();
                return;
            }
            motion.makeImages();
            (foregroundImages.item as CircleAvatarImages)?.jump(motion.targetForeground);
        }

        onProgressChanged: motion.update()
        onTargetColorChanged: motion.start()
        onTargetMinChanged: motion.start()
        onTargetMaxChanged: motion.start()
        onTargetBackgroundChanged: motion.start()
        onTargetForegroundChanged: motion.turnForeground()
    }

    NumberAnimation {
        id: way

        target: motion
        property: "progress"
        from: 0
        to: 1
        duration: 200 // circle_avatar.dart:239, constants.dart:39
    }

    Rectangle {
        id: circle

        x: (control.width - circle.width) / 2
        y: (control.height - circle.height) / 2
        width: Math.min(control.width, control.height)
        height: circle.width
        radius: circle.width / 2
        antialiasing: true
        color: motion.color
    }

    Loader {
        id: backgroundImages

        anchors.fill: parent
        active: false

        sourceComponent: CircleAvatarImages {
            progress: motion.progress
            onFailed: control.backgroundImageError()
        }
    }

    Item {
        id: holder

        readonly property bool labelled: control.child === null && control.text !== ""
        property Item adopted: null

        function adopt(): void {
            const gone = holder.adopted;
            const item = control.child;
            holder.adopted = item;
            if (gone && gone !== item && gone.parent === holder) {
                gone.anchors.centerIn = undefined;
                gone.parent = null;
                const icon = gone as Icon;
                if (icon !== null)
                    icon.themeColor = "transparent";
            }
            if (item) {
                item.parent = holder;
                item.anchors.alignWhenCentered = false;
                item.anchors.centerIn = holder;
                holder.tint(item as Icon);
            }
        }

        // theme.iconTheme.copyWith(color: ...) (circle_avatar.dart:268)
        function tint(icon: Icon): void {
            if (icon !== null)
                icon.themeColor = control.foregroundColor;
        }

        anchors.fill: parent
        // MediaQuery.withNoTextScaling (circle_avatar.dart:266)
        Theme.textScale: 1

        // As large as its lines, within the avatar's box, and cut off there (Center, flutter:
        // rendering/shifted_box.dart:478-497; DefaultTextStyle: TextOverflow.clip and
        // softWrap, flutter: widgets/text.dart:67-68)
        Text {
            id: label

            readonly property textStyle textStyle: holder.Theme.textTheme.titleMedium // circle_avatar.dart:214

            x: (holder.width - label.width) / 2
            y: (holder.height - label.height) / 2
            width: Math.min(holder.width, label.implicitWidth)
            height: Math.min(holder.height, label.implicitHeight)
            visible: holder.labelled
            clip: label.implicitHeight > label.height
            Accessible.role: Accessible.StaticText
            Accessible.name: control.text
            Accessible.ignored: !holder.labelled
            text: control.text
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignLeft
            color: control.foregroundColor
            font: label.textStyle.font
            lineHeightMode: Text.FixedHeight
            lineHeight: label.textStyle.pixelLineHeight
            topPadding: TextLeading.topPadding(label.font, label.lineHeight, Text.AlignTop)
            bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, Text.AlignTop)
        }
    }

    Loader {
        id: foregroundImages

        anchors.fill: parent
        active: false

        sourceComponent: CircleAvatarImages {
            progress: motion.progress
            fades: false
            onFailed: control.foregroundImageError()
        }
    }
}
