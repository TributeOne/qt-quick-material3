// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the motion of a destination of its NavigationBar
// (navigation_bar.dart) and of its NavigationRail (navigation_rail.dart), and from the
// Flutter framework 3.47.9
// (https://github.com/flutter/flutter): its FlippedCurve (animation/curves.dart) of the
// curve Curves.easeInOutCubicEmphasized (motion/curves.h).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its
// NavigationBar and its NavigationRail: which springs of the motion scheme move a destination,
// from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/NavigationBar.kt and NavigationRail.kt). Copyright
// 2021 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md.
//
// Short references: NB is navigation_bar.dart, NR navigation_rail.dart, CV flutter:
// animation/curves.dart, PB flutter: rendering/proxy_box.dart, CN compose material3:
// NavigationBar.kt, CR compose material3: NavigationRail.kt.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/curves.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>

#include <memory>

namespace Material3 {

// What moves in one destination of a NavigationBar or of a NavigationRail, and nothing an app
// uses: NavigationDestination.qml and NavigationRailDestination.qml give it whether the
// destination is selected and which labels are shown, and draw what it says. It may change with
// them at any time. What is said of the bar here holds for the rail too, but for what is said of
// place below.
//
// The two clocks of the source, each an AnimationController:
// - the selection, 500 ms (NB:329) from 0, not selected, to 1, selected, and back; a change
//   on the way goes back from where the value is (NB:1288-1301)
// - the fade of the indicator, 100 ms, which always runs the whole way, from 0 or from 1,
//   when the selection turns its direction (NB:887-896, 1294-1299)
//
// What follows from them:
// - the indicator's width is scaled by 0.4 to 1 along Curves.easeInOutCubicEmphasized of the
//   selection, and by 0 while the selection is dismissed (NB:863-870)
// - the indicator is shown while the fade is above 0, and then whole: it is an Ink, drawn on
//   the bar's Material, which a FadeTransition around it does not make translucent; the
//   opacity only decides whether it is drawn at all (NB:897-906; material.dart:714-740,
//   PB:1068-1072)
// - forwardOrCompleted, while the selection runs to 1 or is there: then the destination has
//   its selected icon and colors (NB:494-499, 519-523)
// - the layout's value, by which the icon and the label move and the label fades: 1 for
//   NavigationBar.AlwaysShow (0), 0 for NavigationBar.AlwaysHide (1), and for
//   NavigationBar.OnlyShowSelected (2) the selection along Curves.easeInOutCubicEmphasized, on
//   the way back along its flipped form, the curve of the direction in which the way began
//   until the selection rests (NB:995-1007, 1344-1397)
//
// Time comes from the clock of all small motions (motion/motionclock.h): a destination at rest
// has none. What is set while the destination is made, and until the events of the moment in
// which it is done are handled, is shown at once, without a way to it: initState
// (NB:1280-1286). The destination is done with its Component.onCompleted, which calls
// completed(): the objects made together with it have all had their componentComplete then, the
// bar's among them, in which it chooses its destination, also when they are made over several
// frames (an asynchronous Loader).
//
// place: where the destination is, InBar at first. InRail has the source's numbers of its
// NavigationRail, whose indicator is the same widget (NR:1080-1104):
// - the selection takes 200 ms (kThemeAnimationDuration, NR:618; theme.dart:20), the indicator
//   is 56 wide (NR:27, 1097) and 32 high as in the bar (NR:28; NB:31, 816)
// - the layout's value of OnlyShowSelected, the source's NavigationRailLabelType.selected, goes
//   along Curves.easeInOut, on the way back along its flipped form, chosen as in the bar
//   (NR:712-718, 850)
// - the label's opacity is not that value but the selection itself in an interval: from 0.25
//   to 0.75 of it for a destination that is selected, from 0.75 to 1 for one that is not,
//   the interval of the choice at once (NR:856-859)
// - settle(): no way at all when the number of the rail's destinations changes (NR:443-447)
// Its springs with Material 3 Expressive are the same as in the bar, for the same two numbers:
// CR:189-216 the colors, CR:235-246 the progress of the alpha and of the size, CR:289 the
// indicator's opacity, CR:551-553 the label's, CR:562 and 704 the size and the places.
//
// Material 3 Expressive (docs/decisions/0032). The source's NavigationBar has no form of that
// level; Compose's item has two numbers from 0, not selected, to 1, selected: the size's
// progress, by the fast spatial spring of the motion scheme (CN:242-245), and the alpha's, by
// its default effects spring (CN:236-239), and it moves the colors of the icon and of the
// label by that effects spring too (CN:186-209). Here, when the theme around the destination
// has that level at the moment a way begins (Springs::expressiveScheme()), with the numbers
// of Springs for Theme.motionScheme:
// - the indicator's width is scaled from 0.4 to 1, the source's two ends, by the size's
//   progress, which is not below 0 (CN:556) and goes beyond 1 with the expressive spring: the
//   indicator is wider than its 64 for a moment. It replaces the 500 ms along
//   Curves.easeInOutCubicEmphasized. Compose's own indicator grows from no width (CN:562);
//   the least width stays the source's.
// - the indicator has the opacity of the alpha's progress, kept between 0 and 1 for the
//   painter (CN:278), and is drawn while that is above 0. It replaces the 100 ms after which
//   the source's indicator, which is never translucent, is no longer drawn.
// - the layout's value of NavigationBar.OnlyShowSelected, by which the icon and the label
//   move, is the size's progress, not below 0 and above 1 on its way (CN:556, 687); the
//   label's opacity (labelValue) is the alpha's progress (CN:546).
// - the colors of the icon and of the label go from the one of their state to the other by
//   the alpha's progress (blends, blend()), where the source's change at once. The
//   arithmetic is the source's Color.lerp; Compose's animateColorAsState goes through the
//   Oklab color space.
// - a choice that changes on the way bends the motion: each spring goes on with the velocity
//   it has. They rest on the ends themselves (snapToEnd).
// These are the springs of Compose's NavigationBar. The bar it marks as material3expressive
// is another component, ShortNavigationBar, with a layout of its own and the default spatial
// spring for its indicator (compose material3: NavigationItem.kt:1231-1236); it is not ported.
// What stays the source's: forwardOrCompleted, by which the destination has its selected
// icon, at once (in Compose the icon is the app's, by the item's state), and the sizes and
// places at the ends. The source's two controllers run as with Material 3; the springs are
// beside them. With Material 3 none is made. A theme that goes back to Material 3 while the
// springs are on their way leaves them the destination until they rest.
class NavigationMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Place place READ place WRITE setPlace NOTIFY inputsChanged FINAL)
    Q_PROPERTY(int labelBehavior READ labelBehavior WRITE setLabelBehavior NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal value READ value NOTIFY changed FINAL)
    Q_PROPERTY(bool forwardOrCompleted READ isForwardOrCompleted NOTIFY changed FINAL)
    Q_PROPERTY(bool indicatorShown READ isIndicatorShown NOTIFY changed FINAL)
    Q_PROPERTY(qreal indicatorScale READ indicatorScale NOTIFY changed FINAL)
    Q_PROPERTY(qreal layoutValue READ layoutValue NOTIFY changed FINAL)
    Q_PROPERTY(qreal labelValue READ labelValue NOTIFY changed FINAL)
    Q_PROPERTY(qreal indicatorOpacity READ indicatorOpacity NOTIFY changed FINAL)
    Q_PROPERTY(bool blends READ blends NOTIFY changed FINAL)
    Q_PROPERTY(qreal indicatorWidth READ placedIndicatorWidth NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal indicatorHeight MEMBER indicatorHeight CONSTANT FINAL)
    QML_ELEMENT

public:
    // The values of NavigationBar.labelBehavior (NB:363-380)
    enum LabelBehavior { AlwaysShow = 0, AlwaysHide = 1, OnlyShowSelected = 2 };
    Q_ENUM(LabelBehavior)

    // Where the destination is (see above)
    enum Place { InBar, InRail };
    Q_ENUM(Place)

    static constexpr double selectionDuration = 500.0; // NB:329
    static constexpr double fadeDuration = 100.0; // NB:894
    static constexpr qreal indicatorWidth = 64.0; // _kIndicatorWidth (NB:32)
    static constexpr qreal indicatorHeight = 32.0; // _kIndicatorHeight (NB:31)
    static constexpr double railSelectionDuration = 200.0; // NR:618, theme.dart:20
    static constexpr qreal railIndicatorWidth = 56.0; // _kCircularIndicatorDiameter (NR:27)

    explicit NavigationMotion(QObject *parent = nullptr);
    ~NavigationMotion() override;

    // What is shown, as functions of the selection's value in [0, 1]
    // The scale of the indicator's width while the selection is not dismissed (NB:866-870)
    static double indicatorScaleAt(double value);
    // The layout's value for a label behavior (see above); reverseCurve: the flipped curve
    // (CV:1239-1250)
    static double layoutValueAt(int labelBehavior, double value, bool reverseCurve);
    // The same in a rail for OnlyShowSelected (NR:712-718, 850), and the opacity of the label
    // there (NR:856-859)
    static double railLayoutValueAt(double value, bool reverseCurve);
    static double railLabelValueAt(double value, bool selected);

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);
    Place place() const { return m_place; }
    void setPlace(Place place);
    qreal placedIndicatorWidth() const
    {
        return m_place == InRail ? railIndicatorWidth : indicatorWidth;
    }
    int labelBehavior() const { return m_labelBehavior; }
    void setLabelBehavior(int labelBehavior);

    // The selection's value
    qreal value() const { return m_selection.value; }
    bool isForwardOrCompleted() const;
    bool isIndicatorShown() const;
    qreal indicatorScale() const;
    qreal layoutValue() const;

    // The opacity of the label: the layout's value, in a rail a part of the selection's (see
    // above), and with Material 3 Expressive the alpha's progress where the layout's value
    // moves
    qreal labelValue() const;
    // The opacity of the indicator: 1, and with Material 3 Expressive the alpha's progress
    qreal indicatorOpacity() const;
    // Whether the colors of the icon and of the label are on their way between those of
    // their two states, and the color at that place then; never with Material 3
    bool blends() const;
    Q_INVOKABLE QColor blend(const QColor &unselected, const QColor &selected) const;
    // Whether springs move the destination (Material 3 Expressive, see above); for tests
    bool usesSprings() const { return m_springs != nullptr; }

    void classBegin() override { }
    void componentComplete() override;
    // The destination is made (see above)
    Q_INVOKABLE void completed();
    // What is on its way is at its end now, and so is what is set until the events of this
    // moment are handled
    Q_INVOKABLE void settle();

signals:
    void inputsChanged();
    void changed();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    void showAtOnce();

    bool m_complete = false;
    bool m_ready = false;
    // The calls of completed() that are still to be answered
    int m_moments = 0;
    bool m_selected = false;
    Place m_place = InBar;
    int m_labelBehavior = AlwaysShow;

    AnimationController m_selection { selectionDuration };
    AnimationController m_fade { fadeDuration };

    // The two numbers of Compose's item (CN:235-246), made with the first way of Material 3
    // Expressive and gone with the first of Material 3
    struct ItemSprings
    {
        SpringController size;
        SpringController alpha;
    };
    std::unique_ptr<ItemSprings> m_springs;
};

} // namespace Material3
