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
// Short references: C is chip.dart, CV flutter: animation/curves.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/easings.h"
#include "motion/motionclock.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// What moves in a chip, and nothing an app uses: FilterChip.qml gives it whether the chip is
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
class ChipMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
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

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputsChanged();
    void changed();

private:
    void changeInput();
    void advance(double milliseconds) override;
    bool isRunning() const override;

    bool m_complete = false;
    bool m_selected = false;
    bool m_hasAvatar = false;
    bool m_deletable = false;
    bool m_enabled = true;

    AnimationController m_select { selectDuration };
    AnimationController m_avatarDrawer { drawerDuration };
    AnimationController m_deleteDrawer { drawerDuration };
    AnimationController m_deleteFade { drawerDuration };
    AnimationController m_enable { disableDuration };
};

} // namespace Material3
