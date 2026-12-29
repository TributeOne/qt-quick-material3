// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its FlexibleSpaceBar
// (flexible_space_bar.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The part of a SliverAppBar that expands, collapses and stretches: a title that gets smaller
// and a background that fades out while the bar collapses. An extra type of this style
// (docs/decisions/0015).
//
//     SliverAppBar {
//         scrollTarget: list
//         pinned: true
//         expandedHeight: 200
//         flexibleSpace: FlexibleSpaceBar {
//             title: qsTr("Album")
//             background: Image {
//                 source: "cover.png"
//                 fillMode: Image.PreserveAspectCrop
//             }
//         }
//     }
//
// A line without a file name below is one of flexible_space_bar.dart. Everything follows from
// settings, the extents of the bar, and from the height of this item, which is larger than
// maxExtent while the bar is stretched. How far the bar is collapsed, 0 to 1, is
// collapsedShare (:243-247).
//
// - title: a line, or more, in titleLarge (:323-327), expandedTitleScale times as large while
//   the bar is expanded and as large as it is when it is collapsed (:336-341), from its lower
//   start corner, or its lower middle while centerTitle is true, as on iOS and macOS
//   (:197-216). It keeps 16 from the lower edge, and 72 from the start edge where the bar has a
//   leading item and the title is not centered (:330-335); an app sets titleStartPadding,
//   titleEndPadding and titleBottomPadding, the source's titlePadding.
// - background: an item that the bar makes its child, as wide as the bar and as high as the
//   expanded bar. It fades out over the last 56 of the collapse (:249-258). collapseMode says
//   where it goes: Parallax, up by a quarter of the way (the default), Pin, up with the lower
//   edge, or None (:218-228).
// - stretchModes, for a bar that is pulled over its height (SliverAppBar.stretch):
//   ZoomBackground (the default), the background is as high as the bar (:261-265); FadeTitle,
//   the title is gone after 100 (:314-320).
//
// For assistive technology the title is a heading, as the source makes the flexible space one
// where the bar has no title of its own (app_bar.dart:1425-1427); it is one beside a title too.
// It is not told of while it is faded out. The background is never told to be gone (:273-276).
//
// Part, read-only, for measuring and tests: titleItem, the title's lines, null without one.
//
// Known deviation from the source: with extents that are the same the bar counts as collapsed;
// the source divides by nothing there and has no place for the title.
//
// Not ported: StretchMode.blurBackground, since the style draws no blur; a title that is no
// text; the top of titlePadding, which moves nothing.
Item {
    id: control

    enum CollapseMode {
        Parallax,
        Pin,
        None
    }

    enum StretchMode {
        ZoomBackground,
        FadeTitle
    }

    property string title
    property Item background: null
    // :197-206
    property bool centerTitle: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS
    property int collapseMode: FlexibleSpaceBar.Parallax
    property list<int> stretchModes: [FlexibleSpaceBar.ZoomBackground]
    // :97. Not below 1, which the source asserts
    property real expandedTitleScale: 1.5
    // :330-335
    property real titleStartPadding: !control.centerTitle && (control.settings?.hasLeading ?? true) ? 72 : 0
    property real titleEndPadding: 0
    property real titleBottomPadding: 16
    // The extents of the bar around this; without one it is as large as it gets
    property FlexibleSpaceBarSettings settings: null

    readonly property real minExtent: control.settings?.minExtent ?? control.height
    readonly property real maxExtent: control.settings?.maxExtent ?? control.height
    readonly property real currentExtent: control.settings?.currentExtent ?? control.height
    readonly property real deltaExtent: control.maxExtent - control.minExtent
    // 0 expanded, 1 collapsed to the toolbar (:239-247)
    readonly property real collapsedShare: control.deltaExtent > 0 ? Math.max(0, Math.min(1 - (control.currentExtent - control.minExtent) / control.deltaExtent, 1)) : 1
    readonly property Item titleItem: control.title !== "" ? titleLabel : null

    // ClipRect (:369)
    clip: true

    LayoutMirroring.childrenInherit: true

    onBackgroundChanged: backgroundPlace.adopt()
    Component.onCompleted: backgroundPlace.adopt()

    Item {
        id: backgroundPlace

        property Item adopted: null
        // Set while an app takes the background away, which then has its own size back, with
        // its binding. One that is destroyed gets nothing back: bindings within it would run once
        // more, without it
        property bool handsBack: false
        // Interval(fadeStart, 1.0) (:249-258); kToolbarHeight 56 (constants.dart:30)
        readonly property real fadeStart: control.deltaExtent > 0 ? Math.max(0, 1 - 56 / control.deltaExtent) : 0

        function adopt(): void {
            const before = backgroundPlace.adopted;
            if (before !== null && before !== control.background) {
                backgroundPlace.handsBack = before.parent === backgroundPlace;
                backgroundPlace.adopted = null;
                if (backgroundPlace.handsBack)
                    before.parent = null;
                backgroundPlace.handsBack = false;
            }
            backgroundPlace.adopted = control.background;
            if (control.background !== null)
                control.background.parent = backgroundPlace;
        }

        // _getCollapsePadding() (:218-228)
        y: {
            switch (control.collapseMode) {
            case FlexibleSpaceBar.Pin:
                return control.currentExtent - control.maxExtent;
            case FlexibleSpaceBar.Parallax:
                return -control.deltaExtent / 4 * control.collapsedShare;
            default:
                return 0;
            }
        }
        width: control.width
        // :259-265
        height: control.stretchModes.includes(FlexibleSpaceBar.ZoomBackground) ? Math.max(control.maxExtent, control.height) : control.maxExtent
        opacity: control.deltaExtent > 0 ? 1 - Math.max(0, Math.min((control.collapsedShare - backgroundPlace.fadeStart) / (1 - backgroundPlace.fadeStart), 1)) : 1
        // what lies in it fades as one picture (:273, 481-505)
        layer.enabled: backgroundPlace.opacity > 0 && backgroundPlace.opacity < 1

        Binding {
            target: backgroundPlace.adopted
            property: "width"
            value: backgroundPlace.width
            when: backgroundPlace.adopted !== null
            restoreMode: backgroundPlace.handsBack ? Binding.RestoreBindingOrValue : Binding.RestoreNone
        }

        Binding {
            target: backgroundPlace.adopted
            property: "height"
            value: backgroundPlace.height
            when: backgroundPlace.adopted !== null
            restoreMode: backgroundPlace.handsBack ? Binding.RestoreBindingOrValue : Binding.RestoreNone
        }
    }

    Label {
        id: titleLabel

        // the box inside the padding
        readonly property real room: Math.max(0, control.width - control.titleStartPadding - control.titleEndPadding)

        x: {
            const start = control.centerTitle ? (titleLabel.room - titleLabel.width) / 2 : 0;
            return control.LayoutMirroring.enabled ? control.width - control.titleStartPadding - start - titleLabel.width : control.titleStartPadding + start;
        }
        y: control.height - control.titleBottomPadding - titleLabel.height
        // :353-359
        width: Math.min(titleLabel.implicitWidth, titleLabel.room / titleLabel.scale)
        // _getTitleAlignment() (:208-216), :336-350
        transformOrigin: control.centerTitle ? Item.Bottom : control.LayoutMirroring.enabled ? Item.BottomRight : Item.BottomLeft
        scale: 1 + (Math.max(1, control.expandedTitleScale) - 1) * (1 - control.collapsedShare)
        // :314-327
        opacity: (control.settings?.toolbarOpacity ?? 1) * (control.stretchModes.includes(FlexibleSpaceBar.FadeTitle) ? 1 - Math.max(0, Math.min((control.height - control.maxExtent) / 100, 1)) : 1)
        visible: control.title !== ""
        text: control.title
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignLeft
        font: control.Theme.textTheme.titleLarge.font
        lineHeight: control.Theme.textTheme.titleLarge.pixelLineHeight
        Accessible.role: Accessible.Heading
        Accessible.name: control.title
        // the source has no title where nothing of it is seen (:314-323)
        Accessible.ignored: titleLabel.opacity <= 0
    }
}
