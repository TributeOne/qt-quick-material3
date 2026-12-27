// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the layouts of
// its HorizontalFloatingToolbar and VerticalFloatingToolbar
// (commonMain/androidx/compose/material3/FloatingToolbar.kt), with the numbers of their tokens
// (commonMain/androidx/compose/material3/tokens/FloatingToolbarTokens.kt, FabBaselineTokens.kt
// and FabMediumTokens.kt), all Copyright 2024 The Android Open Source Project, and of its
// elevations (commonMain/androidx/compose/material3/tokens/ElevationTokens.kt, Copyright 2021
// The Android Open Source Project); and from Compose Animation 1.12.0, which that library
// inherits from: what its AnimatedVisibility does with a content that comes and goes
// (commonMain/androidx/compose/animation/AnimatedVisibility.kt,
// commonMain/androidx/compose/animation/EnterExitTransition.kt), both Copyright 2020 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: FT is compose material3: FloatingToolbar.kt, TT compose material3:
// tokens/FloatingToolbarTokens.kt, AV compose animation 1.12.0: AnimatedVisibility.kt, EE
// compose animation 1.12.0: EnterExitTransition.kt.

#pragma once

#include "floatingtoolbarslot.h"

#include "motion/motionclock.h"
#include "spring/springcontroller.h"

#include <QtQml/QQmlListProperty>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

#include <optional>

namespace Material3 {

// What HorizontalFloatingToolbar.qml and VerticalFloatingToolbar.qml are built on, and
// nothing an app uses by this name: an item that places the contents of a floating toolbar as
// the origin's layouts do and lets them come and go.
//
// Without a floating action button (FT:1476-1560, 1699-1784):
// - Three contents stand one after the other along the toolbar: leadingContent, content (the
//   children) and trailingContent, each a row or a column of its items
//   (floatingtoolbarslot.h), each in the middle across the toolbar (FT:1510-1511, 1734-1735).
//   Around them is the padding of 8 (FT:677-683; TT:33-34, 39-40), and the toolbar is at
//   least 64 across (FT:634, 1507, 1731; TT:30-31). Its implicit size is that. A toolbar that
//   is given more room has its contents in the middle of it.
// - background is the container: the whole toolbar.
// - expanded shows the leading and the trailing content, each in a box of its own
//   (leadingItem, trailingItem) whose length along the toolbar moves, as the origin's
//   AnimatedVisibility with expandHorizontally() and shrinkHorizontally(), or the vertical
//   ones (FT:1515-1522, 1549-1557, 1739-1746, 1773-1781):
//   - A way in begins with no length and at rest and goes to the length of the content by the
//     fast spatial spring of the motion scheme; a way out goes to no length by the same
//     spring (FT:695-699, 739-755). Then the box is gone: not visible, as the origin
//     composes its content no longer (AV:780, 854).
//   - A new end on the way. A transition that is given another target is at the one it gave
//     up (compose animation core 1.12.0: Transition.kt:1318-1337), for the transition of
//     the visibility and for the one of the content alike. So a way that turns to "not
//     shown" always begins at "visible": it is the way out, by the fast spatial spring, from
//     the length of the moment and with the velocity it has (EE:1299-1307; Transition.kt:
//     1526, 1630), also when the way in had never ended; the content stays until that way
//     has ended (AV:811-817, 961-966, 972-973). A way that turns to "shown" while the
//     content is still there begins at "post exit": neither the way in nor the way out, so
//     the spring of the stiffness 400 without a bounce, velocity kept (EE:1306-1307,
//     1442-1443).
//   - The content keeps its size and is cut by its box (EE:615-628, clip). Where it stands in
//     it is the alignment of the way: on a way in the horizontal leading content stands at
//     the left of its box and the trailing one at the right, the vertical leading one at the
//     bottom and the trailing one at the top (FT:1517, 1552, 1741, 1776); on a way out the
//     horizontal leading content stands at the right and the trailing one at the left, the
//     vertical ones as on their way in (FT:1518, 1553, 1742, 1777). The node takes the
//     alignment when a way begins from rest and keeps it until the content rests again
//     (EE:1352-1356): a way out that turns back keeps the alignment of the way out, and
//     nothing steps.
//   - A way in of a row that turns to a way out keeps the alignment of the way in, while its
//     segment has the other one. For that the origin moves the content by an offset, from
//     none to what the two alignments differ by at the end, the length of the content, to the
//     left for the leading and to the right for the trailing content, by a spring of the
//     stiffness 400 without a bounce, from rest; turned to "shown" again the offset goes back
//     to none with the velocity it has (EE:1257-1261, 1327-1346, 1377-1380, 1402-1408). A
//     column has the same alignment on both ways and no offset.
//   - Left and right are those of the scene, also in a mirrored layout: the origin aligns
//     without the layout direction (EE:1340, 1342, 1403).
//   - The length of a box is never below none (EE:1376) and beyond the content's where the
//     spring goes beyond; the content's own length is the end of a way in, and of the
//     offset, also when it changes on that way. At rest a box has the length of its content
//     at once.
//   These readings follow the lines named; the running original has not confirmed them: the
//   scenes of tools/compose_reference for them do not exist yet. Not read: what the origin
//   does when the length of a content changes on its way.
// - The springs are those of the motion scheme of the theme around the toolbar
//   (Springs::motionScheme()), asked when a way begins, in both levels of the style: the
//   component has no form without them.
// - What the toolbar is made with is there at once, and so is a change that nobody sees
//   (motion/itemseen.h).
// - visible stays the app's: the toolbar never writes the visible of an item of a content.
//   What it does not show is the child of a box of its own that is not visible, where
//   nothing sees it, the Tab key does not come to it and assistive technology is told that it
//   is not seen. That is what a FloatingActionButtonMenu does with an item it does not show
//   (fabmenu/fabmenulayout.h), without its moving of items: here the items of a content are
//   the children of the content's row at all times.
// - The focus never stays on what the toolbar has hidden: when a box goes that has it, the
//   focus goes to the next item the Tab key would reach, or to none. What the origin's focus
//   system does with a content that is composed no longer was not examined.
//
// With a floating action button (floatingActionButton; FT:1564-1695, 1788-1919):
// - The toolbar and the button stand beside each other, the button after the toolbar or
//   before it (floatingActionButtonPosition; FT:1224-1270, 1667-1678, 1891-1902), the sides
//   turned round in a mirrored layout (placeRelative, FT:1687, 1692). There is no leading
//   and no trailing content (FT:278-292): what an app gave is not shown.
// - expandedProgress goes from 0, collapsed, to 1, expanded, by the fast spatial spring of
//   the motion scheme; a new end on the way keeps the velocity, as the float of a transition
//   does (FT:1580-1581, 695-699; compose animation core 1.12.0: Transition.kt:1526, 1630).
//   It is kept in no range.
// - The whole is as long as the toolbar at its own length, the gap of 8 and the smallest
//   button, 56, at every moment, and 80 across (FT:1153, 1160, 1622, 1658-1662). The toolbar
//   is its own length, its content with the padding, times the progress, never shorter than
//   nothing and never longer than its own length (FT:1643-1656); across it is as its content
//   with the padding and at least 64, in the middle (FT:1648, 1654, 1664). The button is a
//   square of 56 at the progress 1 and 80 at 0, and beyond both where the spring is
//   (FT:1629-1639), in the middle across (FT:1665). The button keeps its outer edge and
//   grows towards the toolbar; the toolbar keeps the edge at the button's side.
// - background is the toolbar alone. containerElevation is its elevation, 1 expanded and
//   none collapsed, by the progress, which is not taken beyond 1 for it (FT:655-666,
//   1681-1686); the port keeps it at none below, where the origin hands a negative number
//   to its layer.
// - The content stands at the start of the toolbar inside the padding and is cut by the
//   room that is left there (FT:1589-1591), its items in the middle across (FT:1592).
// - The button is a child of the toolbar and comes after the content for the Tab key, as
//   the origin composes it (FT:1586-1618). The toolbar sets its size and its place while the
//   button is its child, and no longer once an app has given it another parent or the
//   toolbar another button.
// - While the progress rests at 0 the content is not visible, so that neither the Tab key
//   nor assistive technology comes to what has no room; the focus goes to the next item
//   then, as a rule the button. The origin keeps the content composed in a room of no size.
//   So the toolbar does not see what an app does with the visible of an item of the content
//   meanwhile: it has its new length with the change that expands it.
// - A button that is destroyed is a button that is set to none.
// - Along the toolbar everything stands from the start of the item, whatever width or height
//   it is given: the origin's layout has the size it computes (FT:1680).
//
// Known deviations from the origin: no number is rounded to whole device pixels, where the
// origin animates and places whole pixels (EE:1372, 1376, 1406). A way begins at the change,
// where the origin's begins with the frame after it. A box rests when its spring is nearer
// than a thousandth to its end and slower than that (spring/springcontroller.h), where the
// origin's rests at the duration it estimates for a threshold. Not ported: the two shadow
// elevations of a toolbar without a floating action button, both none in the origin (FT:640,
// 646, 1493-1497); a padding of its own per side; shapes other than the full one; the room
// the origin adds around a content whose items are larger for the finger than they look, so
// that it lies evenly (minimumInteractiveBalancedPadding, FT:1541-1546, 1937-2041); that a
// toolbar is expanded while touch exploration is on, and its custom actions for assistive
// technology (FT:188-197, 1525-1540, 2044-2058); exitAlwaysScrollBehavior (FT:540-628,
// 722-735); with a button, the scrolling of a content that is longer than its room
// (FT:1591, 1815), a spring of an app's own (animationSpec, FT:288, 457) and elevations of
// an app's own. A toolbar that is given less room than it needs does not shrink a content.
// With a button the content is cut by the rectangle inside the padding and not also by the
// round shape of the toolbar (FT:1687-1691); without one nothing is cut by the shape, where
// the origin's layer cuts the whole toolbar by it (FT:1502-1506, 1726-1730), so a focus ring
// or an item with corners that reaches into a round end shows there.
class FloatingToolbarLayout : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(Qt::Orientation orientation READ orientation WRITE setOrientation
               NOTIFY orientationChanged FINAL)
    Q_PROPERTY(bool expanded READ isExpanded WRITE setExpanded NOTIFY expandedChanged FINAL)
    Q_PROPERTY(int colors READ colors WRITE setColors NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QQmlListProperty<QObject> content READ content CONSTANT FINAL)
    Q_PROPERTY(QQmlListProperty<QObject> leadingContent READ leadingContent CONSTANT FINAL)
    Q_PROPERTY(QQmlListProperty<QObject> trailingContent READ trailingContent CONSTANT FINAL)
    Q_PROPERTY(QQuickItem *background READ background WRITE setBackground NOTIFY backgroundChanged
               FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    Q_PROPERTY(QQuickItem *floatingActionButton READ floatingActionButton
               WRITE setFloatingActionButton NOTIFY floatingActionButtonChanged FINAL)
    Q_PROPERTY(int floatingActionButtonPosition READ floatingActionButtonPosition
               WRITE setFloatingActionButtonPosition NOTIFY floatingActionButtonPositionChanged
               FINAL)
    Q_PROPERTY(qreal expandedProgress READ expandedProgress NOTIFY expandedProgressChanged FINAL)
    Q_PROPERTY(qreal containerElevation READ containerElevation NOTIFY containerElevationChanged
               FINAL)
    Q_PROPERTY(QQuickItem *leadingItem READ leadingItem NOTIFY leadingItemChanged FINAL)
    Q_PROPERTY(QQuickItem *contentItem READ contentItem NOTIFY contentItemChanged FINAL)
    Q_PROPERTY(QQuickItem *trailingItem READ trailingItem NOTIFY trailingItemChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    Q_CLASSINFO("DefaultProperty", "content")
    QML_ELEMENT

public:
    // standardFloatingToolbarColors() and vibrantFloatingToolbarColors() (FT:761-771)
    enum Colors {
        Standard,
        Vibrant,
    };
    Q_ENUM(Colors)

    // FloatingToolbarHorizontalFabPosition and FloatingToolbarVerticalFabPosition
    // (FT:1224-1270)
    enum FabPosition {
        Start,
        End,
        Top = Start,
        Bottom = End,
    };
    Q_ENUM(FabPosition)

    // A toolbar beside a button at a progress, along the toolbar: the side of the button, the
    // length of the toolbar, where each begins, the length of the whole and the toolbar's
    // elevation (FT:1624-1694)
    struct FabGeometry
    {
        double fabSide = 0.0;
        double toolbar = 0.0;
        double fabAt = 0.0;
        double toolbarAt = 0.0;
        double whole = 0.0;
        double elevation = 0.0;
    };
    static FabGeometry fabGeometry(double progress, double contentLength, bool atEnd);

    // FloatingToolbarDefaults.ContainerSize, ContainerHeight (FT:634; TT:30-31)
    static constexpr qreal containerSize = 64.0;
    // FloatingToolbarDefaults.ContentPadding, ContainerLeadingSpace and
    // ContainerTrailingSpace (FT:677-683; TT:33-34, 39-40)
    static constexpr qreal contentPadding = 8.0;
    // FloatingToolbarDefaults.FabSizeRange: FabBaselineTokens.ContainerWidth to
    // FabMediumTokens.ContainerWidth (FT:1153; compose material3:
    // tokens/FabBaselineTokens.kt:30-31, tokens/FabMediumTokens.kt:29-30)
    static constexpr qreal fabSizeExpanded = 56.0;
    static constexpr qreal fabSizeCollapsed = 80.0;
    // FloatingToolbarDefaults.ToolbarToFabGap (FT:1160)
    static constexpr qreal toolbarToFabGap = 8.0;
    // ContainerExpandedElevationWithFab, ElevationTokens.Level1, and
    // ContainerCollapsedElevationWithFab, Level0 (FT:655-656, 665-666; compose material3:
    // tokens/ElevationTokens.kt:24-28)
    static constexpr qreal expandedElevationWithFab = 1.0;
    static constexpr qreal collapsedElevationWithFab = 0.0;

    explicit FloatingToolbarLayout(QQuickItem *parent = nullptr);
    ~FloatingToolbarLayout() override;

    Qt::Orientation orientation() const { return m_vertical ? Qt::Vertical : Qt::Horizontal; }
    void setOrientation(Qt::Orientation orientation);
    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded);
    int colors() const { return m_colors; }
    void setColors(int colors);
    QQmlListProperty<QObject> content();
    QQmlListProperty<QObject> leadingContent();
    QQmlListProperty<QObject> trailingContent();
    QQuickItem *background() const { return m_background; }
    void setBackground(QQuickItem *background);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    QQuickItem *floatingActionButton() const { return m_fab; }
    void setFloatingActionButton(QQuickItem *button);
    int floatingActionButtonPosition() const { return m_fabPosition; }
    void setFloatingActionButtonPosition(int position);
    // Where the toolbar is between collapsed, 0, and expanded, 1, in no range; without a
    // button what expanded says
    qreal expandedProgress() const;
    qreal containerElevation() const;
    // The boxes of the three contents; null while a content has never had anything
    QQuickItem *leadingItem() const { return m_parts[Leading].box; }
    QQuickItem *contentItem() const { return m_parts[Content].box; }
    QQuickItem *trailingItem() const { return m_parts[Trailing].box; }
    bool isMoving() const { return m_moving; }

    // Places everything now, also what a content would place before the next frame
    Q_INVOKABLE void forceLayout();

signals:
    void orientationChanged();
    void expandedChanged();
    void colorsChanged();
    void backgroundChanged();
    void mirroredChanged();
    void floatingActionButtonChanged();
    void floatingActionButtonPositionChanged();
    void expandedProgressChanged();
    void containerElevationChanged();
    void leadingItemChanged();
    void contentItemChanged();
    void trailingItemChanged();
    void movingChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    enum Which { Leading, Content, Trailing };

    // One of the three contents
    struct Part
    {
        // made with the first thing a content is given
        QQuickItem *box = nullptr;
        FloatingToolbarSlot *slot = nullptr;
        QList<QPointer<QObject>> objects;
        // The origin's AnimatedVisibility of a leading or a trailing content: whether it
        // composes its content (AV:811-817, 854)
        bool composed = true;
        // whether the way of the moment goes to the content's length
        bool entering = false;
        // The alignment the node keeps for a way (EE:1352-1356): at the end of the box, or at
        // its start; at rest it has none
        bool aligned = false;
        bool atEnd = false;
        // whether that is another one than the way out's, so that a way out moves the offset
        bool shifts = false;
        // the length of the box, made with the first way; at rest the box has the length of
        // its content
        std::optional<SpringController> length;
        // the offset of an interruption (EE:1327-1346), made with the first one
        std::optional<SpringController> offset;

        bool isRunning() const
        {
            return (length && length->isRunning()) || (offset && offset->isRunning());
        }
    };

    void advance(double milliseconds) override;
    bool isRunning() const override;

    static void appendObject(QQmlListProperty<QObject> *list, QObject *object);
    static qsizetype objectCount(QQmlListProperty<QObject> *list);
    static QObject *objectAt(QQmlListProperty<QObject> *list, qsizetype index);
    static void clearObjects(QQmlListProperty<QObject> *list);
    QQmlListProperty<QObject> list(Which which);
    Part &ensure(Which which);

    // Another end for the box of a leading or a trailing content, or there at once
    void turn(Which which, bool moves);
    // At rest where expanded says
    void rest(Part &part);
    // Gone, as what the origin composes no longer
    void dispose(Part &part);
    // See the header: the focus never stays in a box that goes
    void leaveFocus(QQuickItem *box);
    void arrange();
    void arrangeAlone();
    void arrangeWithFab();
    void slotArranged();
    void buttonDestroyed();
    void retarget();
    static double shiftAtTheEnd(Which which, double full);
    // Where everything rests, in the form of the moment
    void restAll();
    void tellMoving();

    bool m_vertical = false;
    bool m_expanded = true;
    int m_colors = Standard;
    bool m_mirrored = false;
    bool m_moving = false;
    bool m_arranging = false;
    // a content placed its items while the toolbar placed, and while it shall not answer
    bool m_again = false;
    bool m_quiet = false;
    bool m_hasFab = false;
    QPointer<QQuickItem> m_background;
    QPointer<QQuickItem> m_fab;
    int m_fabPosition = End;
    // the progress of a toolbar with a button, made with its first way
    std::optional<SpringController> m_progress;
    double m_toldProgress = 1.0;
    double m_toldElevation = 0.0;
    Part m_parts[3];
};

} // namespace Material3
