// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the motion of its chips, the controllers of its
// RawChip and what its render object paints with them (chip.dart), and from the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter): its Interval and the constant
// Curves.fastOutSlowIn (animation/curves.dart), and the fade of its AnimatedSwitcher
// (widgets/animated_switcher.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its chips: which
// springs of the motion scheme move the slots of a chip and what is in them, from Material's
// library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Chip.kt), with what its AnimatedVisibility does with
// a size on its way (Compose Animation 1.12.0, commonMain/androidx/compose/animation/
// EnterExitTransition.kt). Copyright 2022 The Android Open Source Project. Copyright 2020 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md.
//
// Short references: C is chip.dart, CV flutter: animation/curves.dart, CC compose material3:
// Chip.kt, EE compose animation 1.12.0: EnterExitTransition.kt.

#pragma once

#include "motion/animationcontroller.h"
#include "theme/theme.h"
#include "motion/easings.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

#include <memory>

namespace Material3 {

// What moves in a chip, and nothing an app uses: RawChip.qml gives it whether the chip is
// selected, has an avatar, can be deleted and is enabled, and draws what it says. It may
// change with them at any time.
//
// The four clocks of the source, each an AnimationController (C:1014-1038):
// - the selection, 195 ms (C:44) from 0, not selected, to 1, selected, and back
// - the drawer of the avatar, 150 ms (C:47), open while the chip has an avatar or is
//   selected (C:1210-1217)
// - the drawer of the delete icon, 150 ms, open while the chip can be deleted (C:1229-1237)
// - the enable fade, 75 ms (C:49), 1 while the chip is enabled (C:1200-1209)
// A change on the way goes on from where the value is.
//
// What follows from them, all along Curves.fastOutSlowIn (C:1042-1062):
// - the check mark's value: the curve in the last 150 of the selection's 195 ms, and on the
//   way back in its first 50 (C:1048-1052). While the selection does not run back it is the
//   share of the check mark's two strokes that is drawn, in the check color; while it runs
//   back the whole check mark is drawn, in the color at the value's place between
//   transparent and the check color (C:2113-2125). The check
//   mark is drawn while the selection is not dismissed (C:1789). The scrim over an avatar has
//   the value as its share in both directions (C:2156-2157).
// - the width of the avatar's slot: the whole curve, and on the way back the curve in the
//   first 100 ms of the selection's 195 as shares of the drawer's own 150 (C:1057-1061)
// - the width of the delete icon's slot: the whole curve in both directions (C:1053-1056)
// - the opacity of the content: 0x61 of 0xff disabled, to 1 along the curve (C:41, 2089-2101)
// Beside them the delete icon fades, by the AnimatedSwitcher it is in (C:1439-1443), which
// has a clock of its own: 150 ms (C:47), in along the curve and out linearly (flutter:
// widgets/animated_switcher.dart:118, 317-333). The icon is painted while its drawer is not
// dismissed (C:1790, 2284-2286). An icon that comes back while it goes fades on from where it
// is, where the source begins a new one beside the one that goes.
// A curve for the way back is that of the direction in which the way began until its
// controller rests (motion/animationcontroller.h).
//
// Time comes from the clock of all small motions (motion/motionclock.h): a chip at rest has
// none. What is set while the chip is made is shown at once, without a way to it: initState
// (C:1017, 1024, 1030, 1036).
//
// Material 3 Expressive (docs/decisions/0032). The source's chips have no form of that level;
// Compose's selectable chip shows its leading content (the avatar or the leading icon, which
// an app makes the check mark of a chip that is selected) and its trailing icon each in an
// AnimatedVisibility (CC:3453-3498) with the springs of the motion scheme (CC:3280-3283):
// the slot grows from no width by the fast spatial spring and shrinks by the default effects
// spring, and what is in it fades in by the slow effects spring and out by the fast effects
// spring. Here, when the theme around the chip has that level at the moment a way begins
// (Springs::expressiveScheme()), with the numbers of Springs for Theme.motionScheme:
// - the width of the avatar's slot is the fast spatial spring's to 1 and the default effects
//   spring's to 0, open while the chip has an avatar or is selected, as in both origins. It
//   replaces the drawer's 150 ms. The expressive spring opens the slot by a tenth more than
//   its width before it rests, as Compose's does, which keeps the size only in what the row
//   has room for (EE:1376). A width below 0 would be 0, there by the same line and here for
//   the layout; no way of these springs gives one, since the springs that close a slot do not
//   go beyond their end.
// - what is in that slot, the avatar, the scrim and the check mark, has the opacity of the
//   slow effects spring to 1 and of the fast effects spring to 0, kept between 0 and 1 for
//   the painter. The source has no such fade.
// - the delete icon's slot and the delete icon the same; the springs replace the drawer's
//   150 ms and the fade of the AnimatedSwitcher. The icon is there until its slot is closed
//   and it has faded.
// - a change on the way bends the motion: each spring goes on with the velocity it has, and
//   takes the spring of its new direction.
// - they rest on the ends themselves (snapToEnd).
// Compose has a second selectable chip, the one of its filter chip, its elevated filter chip
// and its input chip with ChipShapes, all marked as material3expressive (CC:727-734, 1002-1009,
// 1295-1302, 3289-3347): its shape goes to another when it is pressed or
// selected, both ways of a slot are the fast spatial spring's and both fades the default
// effects spring's, each with the note that the tokens are to be replaced (CC:3311, 3339).
// The springs here are those of the chip without that note (CC:3234-3285), and the shapes
// are not ported.
// What stays the source's: the check mark's own 195 ms, its strokes on the way in and its
// fade on the way out, with the scrim over an avatar (Compose's leading icon is whole at
// once, so its motion scheme says nothing of them), and the enable fade of 75 ms (Compose
// changes the colors of a disabled chip at once). The source's four controllers run as with
// Material 3; the springs are beside them. With Material 3 none is made.
// Nor is one made for a chip that is not selectable, an ActionChip or a Chip: the slots of
// Compose's assist and suggestion chips are there or not from one frame to the next, in no
// AnimatedVisibility (CC:3186-3231, 3355-3416), and every chip of Compose is one of these or a
// selectable one. So its motion scheme moves nothing in them, and their slots have the source's
// 150 ms at both levels.
class ChipMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool selectable READ isSelectable WRITE setSelectable NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hasAvatar READ hasAvatar WRITE setHasAvatar NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool deletable READ isDeletable WRITE setDeletable NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool checkmarkDrawn READ isCheckmarkDrawn NOTIFY changed FINAL)
    Q_PROPERTY(qreal checkmarkValue READ checkmarkValue NOTIFY changed FINAL)
    Q_PROPERTY(qreal checkmarkProgress READ checkmarkProgress NOTIFY changed FINAL)
    Q_PROPERTY(qreal checkmarkFade READ checkmarkFade NOTIFY changed FINAL)
    Q_PROPERTY(qreal avatarDrawer READ avatarDrawer NOTIFY changed FINAL)
    Q_PROPERTY(qreal deleteDrawer READ deleteDrawer NOTIFY changed FINAL)
    Q_PROPERTY(bool deleteIconShown READ isDeleteIconShown NOTIFY changed FINAL)
    Q_PROPERTY(qreal deleteIconOpacity READ deleteIconOpacity NOTIFY changed FINAL)
    Q_PROPERTY(qreal contentOpacity READ contentOpacity NOTIFY changed FINAL)
    Q_PROPERTY(qreal leadingOpacity READ leadingOpacity NOTIFY changed FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY changed FINAL)
    QML_ELEMENT

public:
    static constexpr double selectDuration = 195.0; // _kSelectDuration (C:44)
    static constexpr double checkmarkDuration = 150.0; // _kCheckmarkDuration (C:45)
    // _kCheckmarkReverseDuration (C:46)
    static constexpr double checkmarkReverseDuration = 50.0;
    static constexpr double drawerDuration = 150.0; // _kDrawerDuration (C:47)
    static constexpr double reverseDrawerDuration = 100.0; // _kReverseDrawerDuration (C:48)
    static constexpr double disableDuration = 75.0; // _kDisableDuration (C:49)
    static constexpr int disabledAlpha = 0x61; // _kDisabledAlpha (C:41)
    // Curves.fastOutSlowIn (CV:1867)
    static constexpr Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

    explicit ChipMotion(QObject *parent = nullptr);
    ~ChipMotion() override;

    // What is shown, as functions of a controller's value in [0, 1]; reverseCurve: the curve
    // of the way back
    // The curve itself: the delete icon's drawer and the enable fade (C:1053-1056, 1062)
    static double curveAt(double value);
    // checkmarkAnimation (C:1048-1052) of the selection's value
    static double checkmarkAt(double value, bool reverseCurve);
    // avatarDrawerAnimation (C:1057-1061) of the avatar drawer's value
    static double avatarDrawerAt(double value, bool reverseCurve);
    // The opacity of the delete icon in its AnimatedSwitcher (C:1439-1443) of that one's
    // value: Curves.fastOutSlowIn in, Curves.linear out
    static double deleteIconFadeAt(double value, bool reverseCurve);
    // The alpha of _disabledColor (C:2089-2101) of the enable fade's value
    static double contentOpacityAt(double value);

    // Whether the chip is one that can be selected, whose slots have the springs of Material 3
    // Expressive (see above)
    bool isSelectable() const { return m_selectable; }
    void setSelectable(bool selectable);
    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);
    bool hasAvatar() const { return m_hasAvatar; }
    void setHasAvatar(bool hasAvatar);
    bool isDeletable() const { return m_deletable; }
    void setDeletable(bool deletable);
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    // isDrawingCheckmark without the theme's showCheckmark (C:1789)
    bool isCheckmarkDrawn() const;
    // checkmarkAnimation.value
    qreal checkmarkValue() const;
    // The share of the two strokes that is drawn, and the place of the stroke's color between
    // transparent, 0, and the check color, 1
    qreal checkmarkProgress() const;
    qreal checkmarkFade() const;
    // avatarDrawerAnimation.value and deleteDrawerAnimation.value
    qreal avatarDrawer() const;
    qreal deleteDrawer() const;
    // deleteIconShowing (C:1790)
    bool isDeleteIconShown() const;
    qreal deleteIconOpacity() const;
    qreal contentOpacity() const;
    // Whether a controller is on its way
    bool isMoving() const { return isRunning(); }
    // The opacity of what is in the avatar's slot: that of the content, and with Material 3
    // Expressive times the fade of the slot
    qreal leadingOpacity() const;
    // Whether springs move the slots (Material 3 Expressive, see above); for tests
    bool usesSprings() const { return m_springs != nullptr; }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputsChanged();
    void changed();

private:
    // The springs of Material 3 Expressive: the width of a slot and the fade of what is in it
    struct Slot
    {
        Slot(double width, double fade);
        // On its way to open or to closed, unless it goes there already
        void run(Theme::MotionScheme scheme, bool open);
        void advance(double milliseconds);
        bool isRunning() const { return width.isRunning() || fade.isRunning(); }

        SpringController width;
        SpringController fade;
    };
    struct SlotSprings
    {
        Slot avatar;
        Slot deleteIcon;
        // Theme.motionScheme when the last way of Material 3 Expressive began
        Theme::MotionScheme scheme = Theme::ExpressiveMotion;
    };

    // Asks the level of the theme and makes the springs, or lets go of them; true with
    // Material 3 Expressive. Before the controllers are told of a change.
    bool prepareSprings(Theme::MotionScheme *scheme);
    void changeInput();
    void advance(double milliseconds) override;
    bool isRunning() const override;

    bool m_complete = false;
    bool m_selectable = true;
    bool m_selected = false;
    bool m_hasAvatar = false;
    bool m_deletable = false;
    bool m_enabled = true;

    AnimationController m_select { selectDuration };
    AnimationController m_avatarDrawer { drawerDuration };
    AnimationController m_deleteDrawer { drawerDuration };
    AnimationController m_deleteFade { drawerDuration };
    AnimationController m_enable { disableDuration };
    // Made with the first way of Material 3 Expressive, gone with the first of Material 3
    std::unique_ptr<SlotSprings> m_springs;
};

} // namespace Material3
