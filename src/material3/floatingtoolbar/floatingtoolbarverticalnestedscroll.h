// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the node of
// the floatingToolbarVerticalNestedScroll modifier of its FloatingToolbarDefaults
// (commonMain/androidx/compose/material3/FloatingToolbar.kt). Copyright 2024 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FT is compose material3: FloatingToolbar.kt.

#pragma once

#include <QtQml/QQmlParserStatus>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

// Asks a floating toolbar to collapse and to expand as the list below it scrolls: the
// origin's Modifier.floatingToolbarVerticalNestedScroll (FT:931-947), whose node this is
// (FT:1013-1106). The origin puts the modifier on what scrolls; here it is an object that is
// told the Flickable.
//
//     ListView {
//         id: list
//
//         FloatingToolbarVerticalNestedScroll {
//             flickable: list
//             expanded: toolbar.expanded
//             onExpand: toolbar.expanded = true
//             onCollapse: toolbar.expanded = false
//         }
//     }
//
// - flickable: the Flickable whose scrolling up and down is followed, a ListView too. What
//   is no Flickable is followed by nothing, with a warning.
// - expanded: the state of the toolbar, from which the way is counted anew when it changes
//   (FT:1092-1105).
// - collapse() comes when the content has gone up, towards its end, by
//   collapseScrollDistanceThreshold since the toolbar expanded or the direction turned, and
//   expand() when it has come down again by expandScrollDistanceThreshold, both 40 unless
//   they are set (FT:935-936, 1148). As in the origin (FT:1046-1062) each comes again with
//   every further step in its direction, whatever expanded says, so a handler sets a state
//   and does not toggle one.
// - reverseLayout turns the directions round, for a list that grows upwards (FT:937,
//   1026-1029, 1051).
// - What is counted is the change of the Flickable's contentY within the range it can
//   scroll: what it shows beyond its ends while it is dragged over them is not scrolled, as
//   the origin counts what the content consumed (FT:1046-1052). Every such change counts,
//   by a finger, a wheel, a fling or the app, where the origin's node hears the scrolling of
//   gestures: a Flickable tells no difference that holds for every way of scrolling it (its
//   moving is that of a drag or a flick of its own, and a scroller of an app's own writes
//   contentY). So a position that an app sets, at the start or later, counts as scrolling: an
//   app that restores a position sets it before it sets flickable, or sets expanded after
//   it.
// - A content that becomes shorter than the Flickable is no scrolling by itself; the toolbar
//   stays as it is, as in the origin, whose node only hears scrolling (FT:1046-1062).
//
// Known deviations from the origin: the thresholds are in logical pixels and nothing is
// rounded, where the origin counts device pixels. A change of the content's height or of
// the Flickable's that moves its range is not told from scrolling.
class FloatingToolbarVerticalNestedScroll : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuickItem *flickable READ flickable WRITE setFlickable NOTIFY flickableChanged
               FINAL)
    Q_PROPERTY(bool expanded READ isExpanded WRITE setExpanded NOTIFY expandedChanged FINAL)
    Q_PROPERTY(qreal expandScrollDistanceThreshold READ expandScrollDistanceThreshold
               WRITE setExpandScrollDistanceThreshold NOTIFY expandScrollDistanceThresholdChanged
               FINAL)
    Q_PROPERTY(qreal collapseScrollDistanceThreshold READ collapseScrollDistanceThreshold
               WRITE setCollapseScrollDistanceThreshold
               NOTIFY collapseScrollDistanceThresholdChanged FINAL)
    Q_PROPERTY(bool reverseLayout READ reverseLayout WRITE setReverseLayout
               NOTIFY reverseLayoutChanged FINAL)
    QML_ELEMENT

public:
    // FloatingToolbarDefaults.ScrollDistanceThreshold (FT:1148)
    static constexpr qreal scrollDistanceThreshold = 40.0;

    explicit FloatingToolbarVerticalNestedScroll(QObject *parent = nullptr);

    QQuickItem *flickable() const { return m_flickable; }
    void setFlickable(QQuickItem *flickable);
    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded);
    qreal expandScrollDistanceThreshold() const { return m_expandThreshold; }
    void setExpandScrollDistanceThreshold(qreal threshold);
    qreal collapseScrollDistanceThreshold() const { return m_collapseThreshold; }
    void setCollapseScrollDistanceThreshold(qreal threshold);
    bool reverseLayout() const { return m_reverseLayout; }
    void setReverseLayout(bool reverse);

    void classBegin() override { }
    void componentComplete() override;

signals:
    void flickableChanged();
    void expandedChanged();
    void expandScrollDistanceThresholdChanged();
    void collapseScrollDistanceThresholdChanged();
    void reverseLayoutChanged();
    // The toolbar should expand, and collapse (onExpand and onCollapse, FT:933-934)
    void expand();
    void collapse();

private slots:
    void scrolled();

private:
    // Where the Flickable stands, within the range it can scroll
    double place() const;
    void updateThreshold();

    QPointer<QQuickItem> m_flickable;
    bool m_expanded = true;
    double m_expandThreshold = scrollDistanceThreshold;
    double m_collapseThreshold = scrollDistanceThreshold;
    bool m_reverseLayout = false;
    bool m_complete = false;
    double m_place = 0.0;
    // contentOffset and threshold of the node (FT:1023-1024)
    double m_contentOffset = 0.0;
    double m_threshold = 0.0;
};

} // namespace Material3
