// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the content of the search view of its SearchAnchor,
// _ViewContent, and the rectangle its route gives it (search_anchor.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: the layout of the expanded search bars of Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/SearchBar.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// What a search view shows, not for apps: its surface with the header, the divider and the
// suggestions, in the forms of both levels. SearchAnchor.qml has it in its popup, says which form
// it is and how far on its way, and explains both; the short references are explained there too.
// The popup has the rectangle place in the window and this item its size.
Item {
    id: root

    required property bool expressive
    required property bool fullScreen
    // The window, the anchor in it, and what the system covers: left, top, right and bottom as x,
    // y, width and height
    required property size room
    required property rect anchorRect
    required property rect safeArea
    // The bar the view opens from, null for another anchor
    required property SearchBar bar

    // Material 3: the route's value, the value along the curve, and which one that is
    required property real progress
    required property real curved
    required property bool backwards
    // Material 3 Expressive: the way of the field, the place of the suggestions in shares of their
    // height, and their opacity
    required property real value
    required property real slide
    required property bool unfolded
    required property real contentOpacity

    required property color backgroundColor
    required property real elevation
    required property color sideColor
    required property real sideWidth
    required property real radius
    required property real viewPadding
    required property SearchBarConstraints constraints
    required property bool shrinkWrap
    required property real headerHeight
    required property color dividerColor
    required property var suggestions
    required property Component delegate
    required property Component viewBuilder
    required property Item leading
    required property list<Item> trailing
    required property int enterKeyType

    readonly property alias header: header
    readonly property Item surfaceItem: surface
    readonly property Item dividerItem: root.expressive ? null : divider
    readonly property Item listItem: loader.item as Item

    // The rectangle in the window
    readonly property rect place: root.expressive ? expressiveForm.place : form.place

    signal closeRequested
    signal edited
    signal submitted

    // The height of the surface of the suggestions of Material 3 Expressive's docked view at a value
    // of the spring: it unrolls with it (SB:3478-3483)
    function listHeightAt(value: real): real {
        const total = expressiveForm.lerp(expressiveForm.fieldHeight, expressiveForm.maxTotal, Math.max(0, value));
        return Math.max(0, Math.min(content.height, expressiveForm.maxList, total - expressiveForm.fieldHeight - expressiveForm.gap));
    }

    // The view of Material 3
    QtObject {
        id: form

        readonly property rect end: SearchViewMotion.dockedRect(root.anchorRect, root.room, Qt.size(root.constraints.minWidth, root.constraints.minHeight), Qt.size(root.constraints.maxWidth, root.constraints.maxHeight), 2 / 3, root.LayoutMirroring.enabled)
        readonly property rect rect: SearchViewMotion.between(root.anchorRect, form.end, root.curved)
        // the room inside the padding (1238-1241), within the window (1222-1237)
        readonly property real width: Math.max(0, Math.min(form.rect.width, root.room.width) - 2 * root.viewPadding)
        readonly property real maxHeight: Math.max(0, Math.min(form.rect.height, root.room.height) - 2 * root.viewPadding)
        readonly property real minHeight: Math.min(root.constraints.minHeight, form.rect.height)
        // 1304-1307
        readonly property bool listed: !root.shrinkWrap || form.minHeight > 0 || root.fullScreen || content.height > 0
        readonly property real height: !root.shrinkWrap ? form.maxHeight : Math.min(form.maxHeight, Math.max(form.minHeight - 2 * root.viewPadding, header.height + (form.listed ? divider.height + content.height : 0)))
        // A view in full screen has the size of the window all the way and only its place changes
        // (1221-1237)
        readonly property rect place: root.fullScreen ? Qt.rect(root.anchorRect.x * (1 - root.curved), root.anchorRect.y * (1 - root.curved), root.room.width, root.room.height) : Qt.rect(form.rect.x + root.viewPadding, form.rect.y + root.viewPadding, form.width, form.height)
        // What is in it has the width it ends with (1248-1254)
        readonly property real contentWidth: root.fullScreen ? root.room.width : Math.max(0, Math.min(form.end.width, root.room.width) - 2 * root.viewPadding)
        // lerpDouble(0, top, curved) (914-916)
        readonly property real top: root.fullScreen ? root.safeArea.y * root.curved : 0
    }

    // The views of Material 3 Expressive
    QtObject {
        id: expressiveForm

        readonly property real share: Math.max(0, Math.min(1, root.value))
        // SB:3626-3627; 56: SearchBarTokens.ContainerHeight (SB:1760)
        readonly property real fieldHeight: !isNaN(root.headerHeight) ? root.headerHeight : root.bar !== null ? root.anchorRect.height : 56
        // Where the field begins: on the bar, in the middle of another anchor
        readonly property rect start: Qt.rect(root.anchorRect.x, root.anchorRect.y + (root.anchorRect.height - expressiveForm.fieldHeight) / 2, root.anchorRect.width, expressiveForm.fieldHeight)
        // Where a docked field ends. A bar's width is the field's (SB:3487); that of another
        // anchor is a search view's. Where the smallest view does not fit above the edge of the
        // window or the keyboard, it moves up until it does, but not into the safe area
        readonly property real bottom: Math.max(root.safeArea.height, ViewInsets.bottom)
        readonly property real minTotal: Math.max(expressiveForm.fieldHeight, Math.min(root.constraints.minHeight, expressiveForm.maxTotal))
        readonly property rect moved: SearchViewMotion.dockedRect(expressiveForm.start, Qt.size(root.room.width, root.room.height - expressiveForm.bottom), Qt.size(root.bar !== null ? 0 : root.constraints.minWidth, expressiveForm.minTotal), Qt.size(root.constraints.maxWidth, expressiveForm.minTotal), 0, root.LayoutMirroring.enabled)
        readonly property rect docked: Qt.rect(expressiveForm.moved.x, Math.max(expressiveForm.moved.y, Math.min(expressiveForm.start.y, root.safeArea.y)), expressiveForm.moved.width, expressiveForm.fieldHeight)
        // 8 at both sides (SB:646, 3913-3914), within the safe area
        readonly property rect end: root.fullScreen ? Qt.rect(root.safeArea.x + 8, 0, Math.max(0, root.room.width - root.safeArea.x - root.safeArea.width - 16), expressiveForm.fieldHeight) : expressiveForm.docked
        // The width and the middle follow the spring beyond its end (SB:3656-3657, 3725-3730)
        readonly property real width: Math.max(0, expressiveForm.lerp(expressiveForm.start.width, expressiveForm.end.width, root.value))
        readonly property real x: expressiveForm.lerp(expressiveForm.start.x + expressiveForm.start.width / 2, expressiveForm.end.x + expressiveForm.end.width / 2, root.value) - expressiveForm.width / 2
        // its top does not (SB:3662-3670, 3733, 3746): 4 below the safe area (SB:3907-3908)
        readonly property real y: expressiveForm.lerp(expressiveForm.start.y, root.fullScreen ? root.safeArea.y + 4 : expressiveForm.end.y, expressiveForm.share)

        // The suggestions of a docked view: 2 below the field (SB:1792), above the keyboard and
        // the edge of the window, and with the field at most half of the window's height
        // (SB:3467-3473, 3918)
        readonly property real gap: 2
        readonly property real listTop: expressiveForm.end.y + expressiveForm.fieldHeight + expressiveForm.gap
        readonly property real maxTotal: Math.min(root.room.height / 2, root.constraints.maxHeight)
        readonly property real maxList: Math.max(0, Math.min(expressiveForm.maxTotal - expressiveForm.fieldHeight - expressiveForm.gap, root.room.height - expressiveForm.bottom - expressiveForm.listTop))
        readonly property real listHeight: !root.unfolded ? 0 : root.listHeightAt(root.value)

        readonly property rect place: root.fullScreen ? Qt.rect(0, 0, root.room.width, root.room.height) : Qt.rect(expressiveForm.x, expressiveForm.y, expressiveForm.width, expressiveForm.fieldHeight + (expressiveForm.listHeight > 0 ? expressiveForm.gap + expressiveForm.listHeight : 0))

        function lerp(from: real, to: real, share: real): real {
            return from + (to - from) * share;
        }
    }

    // The height the suggestions need
    QtObject {
        id: content

        readonly property ListView list: loader.item as ListView
        readonly property real height: content.list !== null ? content.list.contentHeight : (loader.item as Item)?.implicitHeight ?? 0
    }

    // The view fades as one picture with its shadow (918-924): a layer of an item that is larger
    // by room for the shadow (ElevationShadow.qml: at most 7/3 of the elevation), as in Menu.qml
    Item {
        id: picture

        readonly property real room: Math.ceil(root.elevation * 7 / 3)

        x: -picture.room
        y: -picture.room
        // whole pixels, or the layer would be stretched
        width: Math.ceil(root.width) + 2 * picture.room
        height: Math.ceil(root.height) + 2 * picture.room
        opacity: root.expressive ? 1 : SearchViewMotion.viewOpacity(root.progress, root.backwards)
        layer.enabled: picture.opacity > 0 && picture.opacity < 1

        // Over the page or the suggestions, and before them in the order of the items
        Item {
            id: fieldPlace

            z: 1
        }

        // The Material (1242-1247); the page or the surface of the suggestions
        Item {
            id: surface

            x: picture.room
            y: picture.room + (root.expressive && !root.fullScreen ? root.height - surface.height : 0)
            width: root.width
            height: root.expressive && !root.fullScreen ? expressiveForm.listHeight : root.height
            // SB:3738-3742
            opacity: root.expressive && root.fullScreen ? expressiveForm.share : 1

            ElevationShadow {
                anchors.fill: parent
                visible: root.elevation > 0
                radius: root.radius
                elevation: root.elevation
                color: root.Theme.colorScheme.shadow
            }

            Rectangle {
                anchors.fill: parent
                radius: root.radius
                color: root.backgroundColor
            }
        }

        // Clip.antiAlias (1243): what is in the view is cut to the surface, its corners by rounded
        Item {
            id: cut

            x: surface.x
            y: surface.y
            width: surface.width
            height: surface.height
            clip: true

            // The Column (1255-1259)
            Item {
                id: column

                width: root.expressive ? cut.width : form.contentWidth
                height: cut.height
                opacity: root.expressive ? 1 : SearchViewMotion.iconsOpacity(root.curved, root.backwards)

                // The header (1261-1303), before the suggestions also for the Tab key and assistive
                // technology. In the view of Material 3 it is in the column and is cut and fades with
                // it, in those of the other level it is the field that goes its own way.
                SearchBar {
                    id: header

                    property Item backButton: null
                    readonly property IconButton clearButton: IconButton {
                        icon.name: "close"
                        tooltip: qsTr("Clear text") // material_localizations.dart:1080
                        onClicked: header.clear()
                    }
                    readonly property bool empty: header.length === 0 && header.preeditText === ""

                    // 1150-1155
                    function takeLeading(): void {
                        if (root.leading === null && header.backButton === null)
                            header.backButton = backComponent.createObject(header) as Item;
                        header.leading = root.leading !== null ? root.leading : header.backButton;
                    }

                    parent: root.expressive ? fieldPlace : column
                    z: 1
                    x: root.expressive ? surface.x + (root.fullScreen ? expressiveForm.x : 0) : root.fullScreen ? root.safeArea.x : 0
                    y: root.expressive ? picture.room + (root.fullScreen ? expressiveForm.y : 0) : form.top
                    width: root.expressive ? expressiveForm.width : Math.max(0, form.contentWidth - (root.fullScreen ? root.safeArea.x + root.safeArea.width : 0))
                    height: root.expressive ? expressiveForm.fieldHeight : header.implicitHeight
                    elevation: 0 // 1287
                    constraints.minWidth: 0
                    // 1268-1274
                    constraints.minHeight: !isNaN(root.headerHeight) ? root.headerHeight : root.fullScreen ? 72 : 56
                    constraints.maxHeight: !isNaN(root.headerHeight) ? root.headerHeight : Infinity
                    revealEnabled: false
                    EnterKey.type: root.enterKeyType

                    // Transparent (1281-1286); the field in its own color (SB:1916-1932, 3386): a pill in
                    // full screen (SB:3599, 1764), docked with the corners of a docked view
                    // (SB:1784-1785, SearchViewTokens.kt:34)
                    background: Rectangle {
                        visible: root.expressive
                        radius: root.fullScreen ? height / 2 : 28
                        color: root.bar?.backgroundColor ?? root.Theme.colorScheme.surfaceContainerHigh
                    }

                    // 1157-1166
                    trailing: root.trailing.length > 0 ? root.trailing : header.empty ? [] : [header.clearButton]

                    onTextEdited: root.edited()
                    onAccepted: root.submitted()
                    Component.onCompleted: header.takeLeading()
                }

                Divider {
                    id: divider

                    y: header.y + header.height
                    width: parent.width
                    height: 1 // 1218
                    visible: !root.expressive && form.listed
                    color: root.dividerColor
                    opacity: root.expressive ? 0 : SearchViewMotion.dividerOpacity(root.curved, root.backwards)
                    Accessible.ignored: true
                }

                Item {
                    id: listRoom

                    // full screen: 8 below the field (SB:3671-3673, 3923-3924), beside the
                    // safe area and above it and the keyboard (SB:1812, 3585-3586, 3615-3618)
                    readonly property bool page: root.expressive && root.fullScreen

                    x: listRoom.page ? root.safeArea.x : 0
                    y: listRoom.page ? expressiveForm.y + expressiveForm.fieldHeight + 8 : root.expressive ? root.slide : divider.y + divider.height
                    width: parent.width - (listRoom.page ? root.safeArea.x + root.safeArea.width : 0)
                    // as high as it can become where the surface has the height of the suggestions
                    height: listRoom.page ? Math.max(0, root.room.height - root.safeArea.y - 4 - expressiveForm.fieldHeight - 8 - expressiveForm.bottom) : root.expressive ? expressiveForm.maxList : Math.max(0, (root.shrinkWrap ? form.maxHeight : root.height) - listRoom.y)
                    opacity: root.expressive ? root.contentOpacity : SearchViewMotion.listOpacity(root.curved, root.backwards)

                    Loader {
                        id: loader

                        anchors.fill: parent
                        sourceComponent: root.viewBuilder !== null ? root.viewBuilder : listComponent
                    }
                }
            }
        }

        // The round corners of a docked view: what it shows taken as a picture and drawn cut to
        // the surface, as SegmentedButton.qml does it. The software renderer has no shaders.
        ShaderEffectSource {
            id: cutPicture

            // whole pixels, or the picture would be stretched
            readonly property real ratio: root.Screen.devicePixelRatio
            readonly property bool used: root.radius > 0 && root.GraphicsInfo.api !== GraphicsInfo.Software && cut.width >= 1 && cut.height >= 1
            readonly property real wholeWidth: Math.floor(cut.width * cutPicture.ratio) / cutPicture.ratio
            readonly property real wholeHeight: Math.floor(cut.height * cutPicture.ratio) / cutPicture.ratio

            visible: false
            sourceItem: cutPicture.used ? cut : null
            hideSource: cutPicture.used
            sourceRect: Qt.rect(0, 0, cutPicture.wholeWidth, cutPicture.wholeHeight)
            textureSize: Qt.size(Math.round(cutPicture.wholeWidth * cutPicture.ratio), Math.round(cutPicture.wholeHeight * cutPicture.ratio))
        }

        ShaderEffect {
            id: rounded

            // one unit around for the smooth edge
            readonly property real margin: 1
            readonly property size itemSize: Qt.size(rounded.width, rounded.height)
            readonly property point shapeOrigin: Qt.point(rounded.margin, rounded.margin)
            readonly property size shapeSize: Qt.size(cutPicture.wholeWidth, cutPicture.wholeHeight)
            readonly property real corner: Math.min(root.radius, cut.width / 2, cut.height / 2)
            readonly property size radii: Qt.size(rounded.corner, rounded.corner)
            readonly property color shadowColor: "#00000000"
            readonly property color borderColor: "#00000000"
            readonly property real shadowSigma: 0
            readonly property real shadowSpread: 0
            readonly property real shadowOuter: 0
            readonly property real hasPicture: 1
            readonly property real borderWidth: 0
            readonly property ShaderEffectSource picture: cutPicture

            visible: cutPicture.used
            x: cut.x - rounded.margin
            y: cut.y - rounded.margin
            width: cutPicture.wholeWidth + 2 * rounded.margin
            height: cutPicture.wholeHeight + 2 * rounded.margin
            fragmentShader: "qrc:/qt/qml/Material3/textfield/cupertinoshape.frag.qsb"
        }

        // The side, over what is in the view (material.dart:943-949)
        Rectangle {
            anchors.fill: surface
            visible: root.sideColor.a > 0 && root.sideWidth > 0
            radius: root.radius
            color: "#00000000"
            border.width: root.sideWidth
            border.color: root.sideColor
            border.pixelAligned: false
        }
    }

    onLeadingChanged: header.takeLeading()

    Component {
        id: backComponent

        BackButton {
            paddedTapTarget: false // 1151
            onClicked: root.closeRequested()
        }
    }

    // 1315-1327
    Component {
        id: listComponent

        ListView {
            id: list

            readonly property int platform: root.Theme.platform
            readonly property bool desktop: list.platform === Theme.MacOS || list.platform === Theme.Linux || list.platform === Theme.Windows
            readonly property var suggestions: root.suggestions

            // The source's list stays where it was scrolled to, as far as the new suggestions go
            // (1137-1146, 1319); a ListView goes to its beginning with a new model
            onSuggestionsChanged: {
                const at = list.contentY - list.originY;
                list.model = list.suggestions;
                list.forceLayout();
                if (at > 0)
                    list.contentY = list.originY + Math.max(0, Math.min(at, list.contentHeight + list.bottomMargin - list.height));
            }

            delegate: root.delegate
            clip: true // flutter 3.47.9: widgets/scroll_view.dart:129
            // the keyboard covers the end of the list, which scrolls above it (1319-1323); a view of
            // Material 3 Expressive ends above it. A list that fits can be pulled too (flutter
            // 3.47.9: widgets/scroll_view.dart:140-147)
            bottomMargin: root.expressive ? 0 : ViewInsets.bottom
            keyNavigationEnabled: false
            currentIndex: -1
            // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere (flutter
            // 3.47.9: widgets/scroll_configuration.dart:243-257)
            boundsBehavior: list.platform === Theme.IOS || list.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds
            // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
            acceptedButtons: Qt.NoButton

            // MaterialScrollBehavior gives a vertical list a Scrollbar on the desktop
            // (app.dart:800-812)
            T.ScrollBar.vertical: ScrollBar {
                policy: list.desktop ? T.ScrollBar.AsNeeded : T.ScrollBar.AlwaysOff
            }
        }
    }
}
