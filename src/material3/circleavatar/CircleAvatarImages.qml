// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the image of
// a BoxDecoration in a circle (painting/box_decoration.dart, painting/decoration_image.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// The image of an avatar, and while a new one fades in those before it. Not for apps: a helper
// of CircleAvatar. DI is painting/decoration_image.dart.
//
// Each image covers this item's box (BoxFit.cover, circle_avatar.dart:246, 256) from its middle
// (DI:55) and is cut to the circle as large as the shorter side, in the middle of the box
// (flutter: painting/box_decoration.dart:548-551). It is the fill of a circle that is drawn by
// Qt's renderer for curves, so its edge is smooth and it needs no layer and no mask. Qt Quick's
// software renderer has no such fill and draws nothing of it (Qt 6.11.3). It is
// smoothed with mipmaps (FilterQuality.medium, DI:61) and loaded beside the program, as every
// image of the source is.
//
// An image on its way has a weight, and the colors are added by the weights (DI:868-879): from
// one image to another A * (1 - t) + B * t. Here they are drawn over each other, each with
// the opacity that gives this sum for opaque images; of a translucent image on its way a
// little more of what is below it is seen. An image that has not loaded, or cannot be, is not
// drawn at all (DI:380-382). Of an image that moves the first picture is shown, where the source
// plays it. Its orientation is applied, and it is decoded at its full size.
Item {
    id: root

    // How far the way is
    property real progress: 1
    // Whether an image fades in from nothing and out to nothing: the source's decoration, which
    // is always there, does, its foregroundDecoration, which is there with an image only, does
    // not (circle_avatar.dart:240-260)
    property bool fades: true

    readonly property int count: layers.count

    // A circle with the radius 100 of 16 quadratic curves, whose control points are where the
    // tangents of the ends of each meet: within 0.02 % of the radius. Qt's renderer draws
    // quadratic curves only, and makes 8 of the circle of a PathRectangle, which reach 0.3 % too
    // far (seen with Qt 6.11.3): a quarter of a pixel at the radius 24 and the ratio 3. It is
    // scaled to the size of the avatar and not made for it, or every frame of a change of the
    // size would read the text again.
    readonly property string circlePath: "M 200 100 Q 200 119.8912 192.388 138.2683 Q 184.7759 156.6454 170.7107 170.7107 Q 156.6454 184.7759 138.2683 192.388 Q 119.8912 200 100 200 Q 80.1088 200 61.7317 192.388 Q 43.3546 184.7759 29.2893 170.7107 Q 15.2241 156.6454 7.612 138.2683 Q 0 119.8912 0 100 Q 0 80.1088 7.612 61.7317 Q 15.2241 43.3546 29.2893 29.2893 Q 43.3546 15.2241 61.7317 7.612 Q 80.1088 0 100 0 Q 119.8912 0 138.2683 7.612 Q 156.6454 15.2241 170.7107 29.2893 Q 184.7759 43.3546 192.388 61.7317 Q 200 80.1088 200 100 Z"

    // Whether the image that is asked for is drawn, for tests
    property bool drawn: false

    // The image that is asked for could not be loaded
    signal failed

    // Shows the image without a way; an empty source is none
    function jump(source: string): void {
        if (layers.count === 1 && layers.get(0).image === source) {
            layers.setProperty(0, "from", 1);
            layers.setProperty(0, "to", 1);
        } else {
            layers.clear();
            if (source !== "")
                layers.append({
                    image: source,
                    from: 1,
                    to: 1
                });
        }
        root.arrange();
    }

    // Goes from what is shown now to the image, on a way that starts now
    function turnTo(source: string): void {
        if (!root.fades && (source === "" || layers.count === 0)) {
            root.jump(source);
            return;
        }
        let found = false;
        for (let i = layers.count - 1; i >= 0; --i) {
            const layer = layers.get(i);
            const same = layer.image === source;
            const weight = layer.from + (layer.to - layer.from) * root.progress;
            if (weight === 0 && !same) {
                layers.remove(i);
                continue;
            }
            found = found || same;
            layers.setProperty(i, "from", weight);
            layers.setProperty(i, "to", same ? 1 : 0);
        }
        if (!found && source !== "")
            layers.append({
                image: source,
                from: 0,
                to: 1
            });
    }

    function arrange(): void {
        let drawn = false;
        // the weight of what is drawn above
        let above = 0;
        for (let i = repeater.count - 1; i >= 0; --i) {
            const layer = repeater.itemAt(i) as Layer;
            if (layer === null)
                continue;
            const weight = layer.loaded ? layer.from + (layer.to - layer.from) * root.progress : 0;
            layer.opacity = above < 1 ? Math.min(1, weight / (1 - above)) : 0;
            above += weight;
            drawn = drawn || (layer.loaded && layer.to === 1);
        }
        root.drawn = drawn;
    }

    // What has faded out
    function clean(): void {
        for (let i = layers.count - 1; i >= 0; --i) {
            if (layers.get(i).to === 0)
                layers.remove(i);
        }
    }

    onProgressChanged: {
        if (root.progress === 1)
            root.clean();
        root.arrange();
    }

    component Layer: Item {
        id: layer

        required property string image
        required property real from
        required property real to

        readonly property bool loaded: picture.status === Image.Ready

        anchors.fill: parent
        opacity: 0
        visible: layer.loaded && layer.opacity > 0

        onLoadedChanged: root.arrange()

        // Only the texture of the circle
        Image {
            id: picture

            anchors.fill: parent
            visible: false
            Accessible.ignored: true
            asynchronous: true
            // an orientation in the file, as a phone writes it, holds (flutter 3.47.9:
            // engine/src/flutter/lib/ui/painting/image_generator.cc:86-107, 155-188)
            autoTransform: true
            mipmap: true
            source: layer.image

            onStatusChanged: {
                if (picture.status === Image.Error && layer.to === 1)
                    root.failed();
            }
        }

        Shape {
            id: shape

            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            width: Math.min(layer.width, layer.height)
            height: shape.width
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                id: circle

                // The fill counts in the pixels of the texture, by the window's ratio and not by
                // the size of the image (seen with Qt 6.11.3). sourceSize has those pixels,
                // also of an image for a higher ratio ("@2x").
                readonly property real pictureWidth: picture.sourceSize.width / layer.Screen.devicePixelRatio
                readonly property real pictureHeight: picture.sourceSize.height / layer.Screen.devicePixelRatio
                // BoxFit.cover
                readonly property real factor: layer.loaded ? Math.max(layer.width / circle.pictureWidth, layer.height / circle.pictureHeight) : 1

                // nothing where the renderer has no fill of an item: Qt Quick's software
                // renderer, which would draw this color
                fillColor: "transparent"
                strokeColor: "transparent"
                strokeWidth: -1
                fillItem: picture
                fillTransform: Qt.matrix4x4(circle.factor, 0, 0, (shape.width - circle.pictureWidth * circle.factor) / 2, 0, circle.factor, 0, (shape.height - circle.pictureHeight * circle.factor) / 2, 0, 0, 1, 0, 0, 0, 0, 1)
                scale: Qt.size(shape.width / 200, shape.width / 200)

                PathSvg {
                    path: root.circlePath
                }
            }
        }
    }

    ListModel {
        id: layers
    }

    Repeater {
        id: repeater

        model: layers
        onItemAdded: root.arrange()

        delegate: Layer {}
    }
}
