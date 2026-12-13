// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its ExpansionTile (expansion_tile.dart) with the
// defaults of Material 3 (generated/expansion_tile_defaults_m3.g.dart); and from the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter): its Expansible
// (widgets/expansible.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: ET is expansion_tile.dart, ETD generated/expansion_tile_defaults_m3.g.dart,
// EX flutter: widgets/expansible.dart.

#pragma once

#include "color/colorscheme.h"
#include "motion/animationcontroller.h"
#include "motion/motionclock.h"

#include <QtQml/QQmlComponent>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtCore/QBasicTimer>
#include <QtCore/QPointer>

namespace Material3 {

// The item that ExpansionTile is, and nothing an app uses: the header at the top, the content
// below it, a line of 1 above and one below both, and the way between open and closed.
//
// The content is made when the tile opens and goes when it has closed (EX:454-460, 471, with
// maintainState false, ET:152). On the way it has its whole height, stands in the middle of
// what is shown of it and is clipped to that (EX:466-468: an Align with its alignment center in
// a ClipRect), so that nothing in it is laid out anew while it moves.
//
// One value goes from 0 to 1 and back in 200 ms (ET:29) and turns around where it is. The
// height, the turn of the arrow and its color follow it along easeIn in both directions, the
// lines along easeOut (EX:391-395, ET:530-532, 639, 658, 732). Time comes from the clock of all
// small motions (motion/motionclock.h); a tile at rest has none.
//
// A change of expanded is shown at once, without a clock, before the tile was drawn for the
// first time, where nobody sees it (motion/itemseen.h), and in the delegate of a view with
// reuseItems that the view gives to another index: it is another row then.
class ExpansionFrame : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(bool expanded READ isExpanded WRITE setExpanded NOTIFY expandedChanged FINAL)
    Q_PROPERTY(bool expandable READ isExpandable WRITE setExpandable NOTIFY expandableChanged
               FINAL)
    Q_PROPERTY(QQmlComponent *content READ content WRITE setContent NOTIFY contentChanged FINAL)
    Q_PROPERTY(QQuickItem *header READ header WRITE setHeader NOTIFY headerChanged FINAL)
    Q_PROPERTY(QQuickItem *bodyItem READ bodyItem NOTIFY bodyItemChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY colorSchemeChanged FINAL)
    // What the header shows now
    Q_PROPERTY(QColor iconColor READ iconColor NOTIFY moved FINAL)
    Q_PROPERTY(qreal iconTurns READ iconTurns NOTIFY moved FINAL)
    QML_ELEMENT

public:
    static constexpr double duration = 200.0; // ET:29
    // BorderSide.width (flutter: painting/borders.dart), which the border keeps free also
    // where it is transparent (ET:750)
    static constexpr double lineWidth = 1.0;

    explicit ExpansionFrame(QQuickItem *parent = nullptr);

    // What is shown at a value of the controller, from 0, closed, to 1, open: the share of the
    // content's height, of the half turn and of the way between the colors; and that of the
    // lines' color
    static double shareAt(double value);
    static double lineShareAt(double value);

    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded);
    bool isExpandable() const { return m_expandable; }
    void setExpandable(bool expandable);
    QQmlComponent *content() const { return m_content; }
    void setContent(QQmlComponent *content);
    QQuickItem *header() const { return m_header; }
    void setHeader(QQuickItem *header);
    // The box the content is clipped to; null while the tile is closed
    QQuickItem *bodyItem() const { return m_body; }
    ColorScheme colorScheme() const { return m_colors; }
    void setColorScheme(const ColorScheme &colors);

    QColor iconColor() const;
    qreal iconTurns() const { return 0.5 * shareAt(m_controller.value); } // ET:532, 639

    // A tap on the header
    Q_INVOKABLE void tap();

    // How long after a change in sight it is announced: a second on iOS, where VoiceOver would
    // speak over it (ET:583-603), at once elsewhere. Set by tests only.
    static int announcementDelay;

signals:
    void expandedChanged();
    void expandableChanged();
    void contentChanged();
    void headerChanged();
    void bodyItemChanged();
    void colorSchemeChanged();
    void moved();
    // The user turned expanded, as Qt's buttons tell it of checked
    void toggled();
    // A tap, also where the app sets expanded itself
    void clicked();
    // The time to say what the state is now
    void announced();

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void updatePolish() override;
    void timerEvent(QTimerEvent *event) override;
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *data) override;

private slots:
    void beginAnew();
    void layOut();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override { return m_controller.running; }
    void settle();
    void makeBody();
    void removeBody();
    void keepFocus();
    void passWidth();

    bool m_expanded = false;
    bool m_expandable = true;
    // Until the next frame is prepared: what is shown is there for the first time
    bool m_new = true;
    AnimationController m_controller { duration };
    QBasicTimer m_announcement;
    QPointer<QQmlComponent> m_content;
    QPointer<QQuickItem> m_header;
    // The box and, in it, what the component made
    QPointer<QQuickItem> m_body;
    QPointer<QQuickItem> m_made;
    ColorScheme m_colors;
};

} // namespace Material3
