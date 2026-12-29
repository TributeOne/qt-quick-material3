// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its AppBar (app_bar.dart) with the defaults of
// Material 3 (generated/app_bar_defaults_m3.g.dart), laid out as its NavigationToolbar
// (flutter 3.47.9: widgets/navigation_toolbar.dart) lays out leading, title and actions.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The bar at the top of a page: the source's AppBar (app_bar.dart:215), an extra type of
// this style (docs/decisions/0015) on the template ToolBar, so that it is what
// ApplicationWindow.header and Page.header take:
//
//     ApplicationWindow {
//         header: AppBar {
//             title: qsTr("Settings")
//             canPop: stack.depth > 1
//             onBackRequested: stack.pop()
//
//             IconButton { icon.name: "search"; text: qsTr("Search") }
//             PopupMenuButton {
//                 Accessible.name: qsTr("More")
//                 MenuItem { text: qsTr("Help") }
//             }
//         }
//     }
//
// Short references in this file: AB app_bar.dart, ABD generated/app_bar_defaults_m3.g.dart,
// NT flutter 3.47.9: widgets/navigation_toolbar.dart.
//
// The toolbar is toolbarHeight high, 56 by default, kToolbarHeight (AB:951-952,
// constants.dart:30), on every platform: the defaults' toolbarHeight 64 (ABD:16) is never
// read, because the build takes the widget's value, then the theme's, then the constant. The
// leading slot stays 56 wide (AB:45) and as high as the toolbar; the title and the actions
// stay in its vertical middle. Its fill is backgroundColor, at
// elevation 0 (ABD:13) and without a shadow (shadowColor transparent, ABD:31, AB:1261).
//
// title is a string, shown in titleLarge (ABD:46) in foregroundColor (AB:1006-1009), one
// line ending in an ellipsis (AB:1110-1115). titleContent is an item in its place, as
// ListTile's titleContent: the source's title is a widget. The bar makes the item its
// child; the item keeps its height and its implicitWidth, cut to the room the title has.
// Either title has a Theme.textScale of at most 1.34 (_kMaxTitleTextScaleFactor, AB:46,
// 1117-1124): text that titleContent takes from its Theme.textTheme is clamped with it.
// The font the bar's children inherit is bodyMedium (ABD:43, AB:1001-1004, 1186): the
// bar's font, which Qt Quick Controls hands on to the controls in it; the text color of
// the source's toolbarTextStyle is not handed on, Qt has no inherited text color.
//
// leading is the item before the title. Without it, and with automaticallyImplyLeading,
// the bar puts a BackButton there while canPop is true, or a CloseButton while
// fullscreenDialog is true as well (AB:1035-1042, 949). canPop and fullscreenDialog are
// the app's route state, which the source reads from its ModalRoute
// (impliesAppBarDismissal, fullscreenDialog); a press on that button is backRequested(),
// the source's Navigator.maybePop (action_buttons.dart:197, 266). The leading slot is
// 56 wide (AB:45, 1077-1082) and as high as the bar (NT:105-115): an IconButton stands in
// its middle (AB:1071), any other item is sized to the slot.
//
// actions, the default property, are the items after the title, in a row in the vertical
// middle (AB:1129-1138, NT:118-128), without a padding (ABD:52). The bar makes them its
// children.
//
// The icon buttons in leading and actions get the bar's icon colors, as the source's
// IconTheme around them gives them (AB:984-996, 1163-1166, 1184-1186; icon_button.dart:
// 1190-1205): leading foregroundColor, onSurface by default (ABD:37), actions
// onSurfaceVariant (ABD:40), and foregroundColor where the app set one (AB:989-995). The
// bar sets the color of an IconButton (variant Standard, not checkable) or a
// PopupMenuButton that it holds directly, and only while the button has its default
// color: a color the app gave the button stays (the widget's color wins over the theme's
// style, icon_button.dart:1190-1205), and a PopupMenuButton's default is the theme's icon
// color (popup_menu.dart:1831). Icon size 24 (ABD:37, 40) is IconButton's own. A button
// the bar colored keeps that color when it leaves the bar. The style has no counterpart
// of the source's IconTheme, an icon color its items inherit; telling the default color
// from an app's stands in for it until a second part needs an inherited icon color.
//
// centerTitle: the platform's default (AB:807-819): centered on iOS and macOS with
// fewer than two actions, not centered elsewhere; an app's value wins (AB:818). The
// title is laid out as NavigationToolbar does it (NT:130-158): at most as wide as the
// bar less leading, actions and 16 on each side (titleSpacing, NT:39, AB:1174-1175);
// 16 after the leading slot, or 16 from the start without one; centered, in the middle of
// the bar, moved to 16 before the actions where it would reach them, otherwise moved to
// 16 after the leading slot where it would reach that; in the vertical middle. A mirrored
// layout mirrors it all (NT:111-114, 121-124, 152-155).
//
// scrolledUnder is the source's WidgetState.scrolledUnder (AB:851-877, 961-982): the
// fill is surfaceContainer (or backgroundColor where the app set one) with the color
// scheme's surfaceTint laid over it at the elevation 3 (ABD:14, AB:1262-1269;
// material.dart:506-513), which is 8 % (elevation_overlay.dart:166). It changes at once:
// the source animates no color (animateColor false, AB:255; flutter 3.47.9:
// widgets/implicit_animations.dart:2298), and its elevation draws no shadow. With Material 3
// Expressive the fill goes from one of the two colors to the other by the default effects
// spring (compose material3: AppBar.kt:2688-2700); the colors stay the source's, and are mixed
// channel by channel, where Compose goes through the Oklab color space. The app sets
// scrolledUnder, or names a Flickable as scrollTarget: the bar is then scrolled under
// while the Flickable's content is moved up, contentY above originY (extentBefore > 0,
// AB:861-862).
//
// primary: the bar reaches under the window's top inset and keeps its toolbar out of the
// top, start and end insets (SafeArea(bottom: false), AB:1216-1218), as its paddings. The
// insets are the window's (the SafeArea.margins of its content item), as the source's
// MediaQuery has them, and not the bar's own, which Qt measures at the place the bar is at:
// the bar of a page that slides in would change its height and its content's place on the
// way. A bar that is not at the window's top, below another bar say, has primary: false;
// the source's Scaffold takes the top inset from its body there (scaffold.dart:3210).
//
// backgroundColor and foregroundColor are bound to the defaults, surface and onSurface
// (ABD:25, 28); an app overrides them by assigning. That a color was assigned is seen by
// its difference from the default, as with IconButton.color.
//
// For assistive technology the bar is a tool bar (Semantics(container: true),
// AB:1253-1254) and its title a heading (AB:1097-1107).
//
// Parts, read-only, for measuring and tests: background is the fill; titleItem is the
// title's line (the box of the text, as wide as the text or the room) or the titleContent
// item, null without either; leadingItem the item in the leading slot (the app's leading
// or the bar's own BackButton or CloseButton), null without one; actionsItem the row of
// the actions, null without actions.
//
// Known deviation from the source: the bar takes every press that its items do not, as Qt's
// tool bar does, so that none reaches what lies under it. The source's bar has no gesture
// recognizer, so a drag that begins on a bar inside a scrolling list is the list's at once;
// a scroller that asks what takes the press finds the bar here.
//
// The bar that belongs to a list, gets lower with it and has the title in a line of its own is
// SliverAppBar, which is built on this one and tells it what it needs by sliver.
//
// Not ported: flexibleSpace (SliverAppBar has it), bottom, toolbarOpacity, bottomOpacity,
// shape, elevation, scrolledUnderElevation, shadowColor, surfaceTintColor, iconTheme,
// actionsIconTheme, titleTextStyle, toolbarTextStyle,
// leadingWidth, titleSpacing, actionsPadding, AppBarTheme, animateColor,
// the drawer and end drawer buttons and automaticallyImplyActions,
// notificationPredicate (scrollTarget is one Flickable, vertical, not reversed),
// systemOverlayStyle, forceMaterialTransparency, clipBehavior, excludeHeaderSemantics,
// useDefaultSemanticsOrder. Icon buttons nested deeper than directly in
// leading or actions keep their own colors, where the source's icon theme reaches them.
T.ToolBar {
    id: control

    property string title
    // An item in place of the title text, the source's title widget
    property Item titleContent: null
    // The item before the title
    property Item leading: null
    property bool automaticallyImplyLeading: true
    // The app's route state: a page lies below this one (the source's
    // ModalRoute.impliesAppBarDismissal, AB:1039)
    property bool canPop: false
    // The page is a fullscreen dialog: the automatic button closes it (AB:949, 1040)
    property bool fullscreenDialog: false
    // AB:807-819
    property bool centerTitle: (control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS) && control.actions.length < 2
    // The items after the title
    default property list<Item> actions
    property bool scrolledUnder: false
    // A Flickable whose scrolled content sets scrolledUnder
    property Flickable scrollTarget: null
    property bool primary: true
    // The height of the toolbar, without the paddings of the window's insets: the widget's
    // toolbarHeight ?? kToolbarHeight (AB:951-952, constants.dart:30). The toolbar is cut
    // to it, as the source's ClipRect cuts it (AB:1179-1182): an item higher than the bar,
    // such as a button of 48 with Theme.Padded in a bar of 40, is drawn and takes taps only
    // inside the bar; at 48 the buttons of Theme.Padded fit whole. A value below 0 is taken
    // as 0.
    property real toolbarHeight: 56
    // ABD:25, 28
    property color backgroundColor: control.Theme.colorScheme.surface
    property color foregroundColor: control.Theme.colorScheme.onSurface
    // Set by SliverAppBar only
    property AppBarSliver sliver: null

    // The parts, for measuring and tests
    readonly property Item titleItem: control.titleContent ?? (control.title !== "" ? titleLabel : null)
    readonly property Item leadingItem: content.leadingItem
    readonly property Item actionsItem: control.actions.length > 0 ? actionsRow : null

    // The automatic back or close button was pressed
    signal backRequested

    // Makes the actions the children of the row, in their order. One that is in its place
    // stays there: Qt's Row hides an item while it has no size, and one that is taken out of it
    // meanwhile and put in again is never shown (Qt 6.11.3: qquickpositioners.cpp:323-331,
    // 360-366)
    function adoptActions(): void {
        for (let i = 0; i < content.adoptedActions.length; ++i) {
            const old = content.adoptedActions[i] as Item;
            if (old.parent === actionsRow && control.actions.indexOf(old) < 0) {
                old.parent = null;
                content.showIcon(old as IconButton);
            }
        }
        let inPlace = true;
        for (let i = 0; i < control.actions.length; ++i) {
            const item = control.actions[i] as Item;
            inPlace = inPlace && actionsRow.children[i] === item;
            if (inPlace)
                continue;
            // behind the others
            item.parent = null;
            item.parent = actionsRow;
            content.centerInRow(item);
        }
        content.adoptedActions = control.actions;
        if (content.completed)
            control.colorButtons();
    }

    // Gives the icon buttons in leading and actions the bar's colors (see the top of the
    // file)
    function colorButtons(): void {
        for (const item of control.actions) {
            const button = item as IconButton;
            if (button !== null && content.hasDefaultColor(button))
                button.color = Qt.binding(() => content.actionsColor);
            content.fadeIcon(button);
        }
        const leadingButton = control.leading as IconButton;
        if (leadingButton !== null && content.hasDefaultColor(leadingButton))
            leadingButton.color = Qt.binding(() => content.leadingColor);
        // not leadingItem, which may still be the one before when leading changes
        if (control.leading !== null) {
            content.fadeIcon(leadingButton);
        } else {
            content.fadeIcon(content.backButton);
            content.fadeIcon(content.closeButton);
        }
    }

    implicitWidth: content.implicitWidth + leftPadding + rightPadding
    // AB:951-952, never below 0
    implicitHeight: Math.max(0, control.toolbarHeight) + topPadding + bottomPadding

    // SafeArea(bottom: false) while primary (AB:1216-1218)
    topPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.top : 0
    leftPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.left : 0
    rightPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.right : 0
    bottomPadding: 0

    // toolbarTextStyle, the style the bar's children inherit (ABD:43, AB:1186)
    font: control.Theme.textTheme.bodyMedium.font

    onActionsChanged: control.adoptActions()
    onFullscreenDialogChanged: content.makeImplied()
    onScrolledUnderChanged: content.moveFill()
    onLeadingChanged: {
        content.adoptedLeading = content.adopt(control.leading, content.adoptedLeading, leadingPlace);
        if (content.completed)
            control.colorButtons();
    }
    onTitleContentChanged: content.adoptedTitleContent = content.adopt(control.titleContent, content.adoptedTitleContent, titlePlace)
    Component.onCompleted: {
        content.adoptedLeading = content.adopt(control.leading, content.adoptedLeading, leadingPlace);
        content.adoptedTitleContent = content.adopt(control.titleContent, content.adoptedTitleContent, titlePlace);
        control.adoptActions();
        content.completed = true;
        content.makeImplied();
        control.colorButtons();
    }

    background: Rectangle {
        // AB:954-970, 1258-1269; material.dart:506-513
        // Nothing is laid over it at the elevation 0 (elevation_overlay.dart:164). The types are
        // named for a bar that is scrolled under only: see defaults in IconButton.qml.
        color: content.fillMoves ? content.mixed(content.restColor, content.underColor(), content.fillSpring.value) : control.scrolledUnder ? content.underColor() : content.restColor
    }

    // The toolbar: NavigationToolbar's box (NT:100-159), in a mirrored layout with every
    // item in it mirrored, as the source's Directionality reaches them all
    contentItem: Item {
        id: content

        // ClipRect (AB:1179-1182): what reaches beyond the toolbar is neither drawn nor
        // takes a tap
        clip: true

        // The items the bar has made its children, to let go of them when they are replaced
        property Item adoptedLeading: null
        property Item adoptedTitleContent: null
        property list<Item> adoptedActions
        // Set once the app's values are there: what is the default color of a button
        // can only be told then
        property bool completed: false

        // The automatic button (AB:1035-1042)
        readonly property bool impliesLeading: control.leading === null && control.automaticallyImplyLeading && control.canPop
        readonly property Item leadingItem: control.leading ?? (content.impliesLeading ? (control.fullscreenDialog ? content.closeButton : content.backButton) : null)
        // Most bars never show one of these two, and each costs more than the rest of the bar:
        // it is made when it is first shown, and kept
        property BackButton backButton: null
        property CloseButton closeButton: null
        readonly property bool leadingIsIconButton: (content.leadingItem as IconButton) !== null
        // _kLeadingWidth (AB:45, 1077-1082)
        readonly property real leadingWidth: content.leadingItem !== null ? 56 : 0
        readonly property real actionsWidth: control.actions.length > 0 ? actionsRow.width : 0

        // The colors: leading in foregroundColor (AB:984-987), actions in onSurfaceVariant
        // (ABD:40) unless the app set foregroundColor (AB:989-995)
        readonly property bool ownForeground: !Qt.colorEqual(control.foregroundColor, control.Theme.colorScheme.onSurface)
        readonly property color leadingColor: control.foregroundColor
        readonly property color actionsColor: content.ownForeground ? control.foregroundColor : control.Theme.colorScheme.onSurfaceVariant
        // The fill before the tint: surfaceContainer while scrolled under unless the app
        // set a backgroundColor, which holds in both states (AB:954-970)
        readonly property bool ownBackground: !Qt.colorEqual(control.backgroundColor, control.Theme.colorScheme.surface)
        readonly property color restColor: control.backgroundColor

        // With Material 3 Expressive the share of the fill of a bar that is scrolled under, 0 to
        // 1; made when it first changes
        property SpringMotion fillSpring: null
        readonly property bool fillMoves: content.fillSpring?.running ?? false

        // The title (NT:130-158); titleSpacing 16 (NT:39, AB:1174-1175)
        readonly property real titleSpacing: 16
        readonly property real titleRoom: Math.max(content.width - content.leadingWidth - content.actionsWidth - content.titleSpacing * 2, 0)
        readonly property real titleWidth: control.titleItem?.width ?? 0
        readonly property real titleHeight: control.titleItem?.height ?? 0
        readonly property real titleStart: {
            const margin = content.leadingWidth + content.titleSpacing;
            if (!control.centerTitle)
                return margin;
            const start = (content.width - content.titleWidth) / 2;
            if (start + content.titleWidth > content.width - content.actionsWidth)
                return content.width - content.actionsWidth - content.titleWidth - content.titleSpacing;
            return Math.max(start, margin);
        }
        readonly property real titleX: control.mirrored ? content.width - content.titleWidth - content.titleStart : content.titleStart
        readonly property real titleOpacity: control.sliver !== null ? control.sliver.contentOpacity * control.sliver.titleOpacity : 1
        readonly property real titleY: (content.height - content.titleHeight) / 2

        // The leading item: an IconButton in the middle of the slot, any other item over
        // the whole slot (AB:1071-1082, NT:105-115)
        // (the item itself is asked, not leadingIsIconButton: the two change one after the
        // other when the automatic button goes, and in between the item is already null)
        readonly property real leadingX: {
            const start = control.mirrored ? content.width - content.leadingWidth : 0;
            const button = content.leadingItem as IconButton;
            return button !== null ? start + (content.leadingWidth - button.width) / 2 : start;
        }
        readonly property real leadingY: {
            const button = content.leadingItem as IconButton;
            return button !== null ? (content.height - button.height) / 2 : 0;
        }

        // Whether the bar may give the button its color: it has its default one
        function hasDefaultColor(button: IconButton): bool {
            // the theme's icon color (popup_menu.dart:1831; theme_data.dart:622-624;
            // constants.dart:63, 69), as PopupMenuButton.qml has it
            if ((button as PopupMenuButton) !== null)
                return Qt.colorEqual(button.color, button.Theme.dark ? "#ffffff" : "#dd000000");
            // _IconButtonDefaultsM3.foregroundColor of a plain standard button
            // (generated/icon_button_defaults_m3.g.dart:34-37)
            return button.variant === IconButton.Standard && !button.checkable && Qt.colorEqual(button.color, button.Theme.colorScheme.onSurfaceVariant);
        }

        function underColor(): color {
            return ElevationOverlay.applySurfaceTint(content.ownBackground ? control.backgroundColor : control.Theme.colorScheme.surfaceContainer, control.Theme.colorScheme.surfaceTint, Elevations.level2);
        }

        function mixed(from: color, to: color, share: real): color {
            const t = Math.max(0, Math.min(share, 1));
            return Qt.rgba(from.r + (to.r - from.r) * t, from.g + (to.g - from.g) * t, from.b + (to.b - from.b) * t, from.a + (to.a - from.a) * t);
        }

        // The change of the fill (compose material3: AppBar.kt:2688-2700). The level is read here
        // and not in a binding: a bar of Material 3 pays nothing for the other one
        function moveFill(): void {
            const target = control.scrolledUnder ? 1 : 0;
            if (content.fillMoves) {
                content.fillSpring.animateTo(target);
                return;
            }
            if (!content.completed || !control.visible || !(control.sliver?.springsFill ?? true) || control.Theme.styleVariant !== Theme.Material3Expressive)
                return;
            if (content.fillSpring === null)
                content.fillSpring = SpringParts.motion.createObject(control) as SpringMotion;
            content.fillSpring.spring = Springs.spring(control.Theme.motionScheme, Springs.DefaultEffects);
            content.fillSpring.value = 1 - target;
            content.fillSpring.animateTo(target);
        }

        // The opacity of the source's icon theme, which reaches the icon and not its ink
        // (AB:1027-1032; flutter 3.47.9: widgets/icon.dart:293-297)
        function fadeIcon(button: IconButton): void {
            if (control.sliver !== null && button !== null && button.iconItem !== null)
                button.iconItem.opacity = Qt.binding(() => control.sliver?.contentOpacity ?? 1);
        }

        // An icon button that leaves the bar while it is faded is seen where it goes
        function showIcon(button: IconButton): void {
            if (control.sliver !== null && button !== null && button.iconItem !== null)
                button.iconItem.opacity = 1;
        }

        function makeImplied(): void {
            if (!content.completed || !content.impliesLeading)
                return;
            if (control.fullscreenDialog && content.closeButton === null)
                content.closeButton = closeComponent.createObject(leadingPlace) as CloseButton;
            else if (!control.fullscreenDialog && content.backButton === null)
                content.backButton = backComponent.createObject(leadingPlace) as BackButton;
            content.fadeIcon(content.leadingItem as IconButton);
        }

        function adopt(item: Item, adopted: Item, place: Item): Item {
            if (adopted !== item && adopted !== null && adopted.parent === place) {
                adopted.parent = null;
                content.showIcon(adopted as IconButton);
            }
            if (item !== null)
                item.parent = place;
            return item;
        }

        // CrossAxisAlignment.center of the actions' row (AB:1133-1135)
        function centerInRow(item: Item): void {
            item.y = Qt.binding(() => content.centeredY(item));
        }

        function centeredY(item: Item): real {
            return (actionsRow.height - item.height) / 2;
        }

        implicitWidth: content.leadingWidth + (control.titleItem !== null ? control.titleItem.implicitWidth + content.titleSpacing * 2 : 0) + actionsRow.implicitWidth

        onImpliesLeadingChanged: content.makeImplied()

        LayoutMirroring.enabled: control.mirrored
        LayoutMirroring.childrenInherit: true

        // scrollTarget: extentBefore > 0 of a list that scrolls down (AB:861-862)
        Binding {
            control.scrolledUnder: control.sliver !== null ? control.sliver.isScrolledUnder : (control.scrollTarget?.contentY ?? 0) > (control.scrollTarget?.originY ?? 0)
            when: control.scrollTarget !== null
        }

        Binding {
            target: content.leadingItem
            property: "x"
            value: content.leadingX
            when: content.leadingItem !== null
        }

        Binding {
            target: content.leadingItem
            property: "y"
            value: content.leadingY
            when: content.leadingItem !== null
        }

        Binding {
            target: content.leadingItem
            property: "width"
            value: content.leadingWidth
            when: content.leadingItem !== null && !content.leadingIsIconButton
        }

        Binding {
            target: content.leadingItem
            property: "height"
            value: content.height
            when: content.leadingItem !== null && !content.leadingIsIconButton
        }

        Binding {
            target: control.titleContent
            property: "x"
            value: content.titleX
            when: control.titleContent !== null
        }

        Binding {
            target: control.titleContent
            property: "y"
            value: content.titleY
            when: control.titleContent !== null
        }

        // loose constraints of the room's width (NT:131-136)
        Binding {
            target: control.titleContent
            property: "width"
            value: Math.min(control.titleContent?.implicitWidth ?? 0, content.titleRoom)
            when: control.titleContent !== null
        }

        // The app's items and the automatic button are children of two places, which keep
        // them in the order of the source's slots, leading, title, actions (NT:70-74), for
        // the Tab key and for assistive technology, whenever they come
        Item {
            id: leadingPlace

            anchors.fill: parent
        }

        Component {
            id: backComponent

            BackButton {
                id: back

                visible: content.leadingItem === back
                color: content.leadingColor
                onClicked: control.backRequested()
            }
        }

        Component {
            id: closeComponent

            CloseButton {
                id: close

                visible: content.leadingItem === close
                color: content.leadingColor
                onClicked: control.backRequested()
            }
        }

        Label {
            id: titleLabel

            x: content.titleX
            y: content.titleY
            // as wide as the text, at most the room (NT:131-136; flutter 3.47.9:
            // painting/text_painter.dart:417)
            width: Math.min(titleLabel.implicitWidth, content.titleRoom)
            visible: control.titleContent === null && control.title !== ""
            opacity: content.titleOpacity
            text: control.title
            textFormat: Text.PlainText
            // softWrap false and TextOverflow.ellipsis (AB:1110-1115)
            wrapMode: Text.NoWrap
            elide: Text.ElideRight
            maximumLineCount: 1
            // TextAlign.start, by the layout and not by the letters: Qt turns the side round in a
            // mirrored layout
            horizontalAlignment: Text.AlignLeft
            // titleLarge in the foreground color (ABD:46, AB:1006-1009), its text scale at
            // most 1.34 (_kMaxTitleTextScaleFactor, AB:46, 1117-1124)
            color: control.foregroundColor
            font: control.Theme.textTheme.titleLarge.clampTextScale(1.34).font
            lineHeight: control.Theme.textTheme.titleLarge.clampTextScale(1.34).pixelLineHeight
            // header: true (AB:1097-1107)
            Accessible.role: Accessible.Heading
            Accessible.name: control.title
            // a title that has faded away is not there for assistive technology either, as below
            // the source's AnimatedOpacity (flutter 3.47.9: rendering/proxy_box.dart, _updateOpacity)
            Accessible.ignored: content.titleOpacity <= 0
        }

        Item {
            id: titlePlace

            anchors.fill: parent
            opacity: content.titleOpacity
            // MediaQuery.withClampedTextScaling (AB:1117-1124): TextScaler.clamp of a linear
            // scaler, with minScaleFactor 0 (flutter 3.47.9: painting/text_scaler.dart:91-100)
            Theme.textScale: Math.min(control.Theme.textScale, 1.34)
        }

        Row {
            id: actionsRow

            x: control.mirrored ? 0 : content.width - actionsRow.width
            y: (content.height - actionsRow.height) / 2
        }
    }
}
