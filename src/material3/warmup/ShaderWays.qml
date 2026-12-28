// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// What ShaderWarmup draws, not for apps: one item for each way of drawing that the style
// has, where possible the style's own part. A way is what makes a pipeline another one for the
// graphics API: the shaders, the blending, the format that is drawn into. tools/pipelines tells
// which ways are missing.
Item {
    id: root

    component Ways: Item {
        id: ways

        width: 64
        height: 64

        // a plain rectangle, opaque: no blending
        Rectangle {
            id: square

            width: 8
            height: 8
            color: ways.Theme.colorScheme.primary
        }

        // the same, translucent
        Rectangle {
            width: 8
            height: 8
            color: ways.Theme.colorScheme.primary
            opacity: 0.5
        }

        // smooth edges, and turned: drawn by itself, not with others in one go
        Rectangle {
            width: 8
            height: 8
            rotation: 45
            antialiasing: true
            color: ways.Theme.colorScheme.primary
        }

        // the circle of the surface (smooth edges), its shadow, the arc (a line of Qt's
        // renderer for curves) and its head (a filled shape of it)
        RefreshProgressIndicator {
            value: 0.5
            Accessible.ignored: true
        }

        Outline {
            width: 16
            height: 16
        }

        // the highlights and the ripple are one way
        StateLayer {
            width: 16
            height: 16
            color: ways.Theme.colorScheme.primary
            hovered: true
        }

        Label {
            text: "a"
            Accessible.ignored: true
        }

        // the lens of a selection's magnifier: its shader, and the picture of what it shows,
        // which is a way of its own. Shown here: it is hidden until a finger is at its line.
        TextMagnifier {
            shown: true
            source: square
            backdrop: ways.Theme.colorScheme.surface
        }

        // the lens of iOS: its shader, which also draws the shadow of the iOS toolbars and clips
        // the segments of a SegmentedButton, and in the layer with what it shows the picture of
        // an item, a way of its own there. Shown here: it is transparent until it comes.
        CupertinoTextMagnifier {
            shown: true
            progress: 1
            sources: [square]
            backdrop: ways.Theme.colorScheme.surface
        }

        // an item of a CarouselView, cut to its corners out of a picture of all of them: its shader
        // (CarouselItemPicture.qml)
        ShaderEffect {
            readonly property real radius: 4
            readonly property size itemSize: Qt.size(16, 16)
            readonly property point shapeOrigin: Qt.point(0, 0)
            readonly property size shapeSize: Qt.size(16, 16)
            readonly property point pictureOrigin: Qt.point(0, 0)
            readonly property size pictureSize: Qt.size(16, 16)
            readonly property ShaderEffectSource picture: ShaderEffectSource {
                sourceItem: square
            }

            width: 16
            height: 16
            fragmentShader: "qrc:/qt/qml/Material3/carousel/carouselitem.frag.qsb"
        }

        // a shape filled with a picture, as the image of a CircleAvatar. Of a layer, which is
        // there with the first picture: an image is loaded beside the program.
        Shape {
            width: 16
            height: 16
            preferredRendererType: Shape.CurveRenderer

            Rectangle {
                id: filling

                width: 16
                height: 16
                visible: false
                color: ways.Theme.colorScheme.primary
                layer.enabled: true
            }

            ShapePath {
                fillItem: filling
                strokeColor: "transparent"
                strokeWidth: -1

                PathRectangle {
                    width: 16
                    height: 16
                    radius: 8
                }
            }
        }

        // Another size than its font's, as the label of a text field on its way: drawn by
        // itself. In another color, or Qt draws both texts in one go and by themselves.
        Label {
            text: "a"
            scale: 0.75
            color: ways.Theme.colorScheme.primary
            Accessible.ignored: true
        }
    }

    Ways {}

    // Everything once more in a layer, as a popup that fades; the picture of the layer is a way
    // too
    Ways {
        layer.enabled: true
        opacity: 0.5
    }

    // and another one when nothing of it is translucent, as at the end of a fade
    Rectangle {
        width: 8
        height: 8
        color: root.Theme.colorScheme.primary
        layer.enabled: true
    }
}
