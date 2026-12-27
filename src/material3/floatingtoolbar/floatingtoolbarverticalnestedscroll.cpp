// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// floatingtoolbarverticalnestedscroll.h. Copyright 2024 The Android Open Source Project. Used
// under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and
// all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FT is compose material3: FloatingToolbar.kt.

#include "floatingtoolbarverticalnestedscroll.h"

#include <QtQml/qqmlinfo.h>

#include <algorithm>

namespace Material3 {

FloatingToolbarVerticalNestedScroll::FloatingToolbarVerticalNestedScroll(QObject *parent)
    : QObject(parent)
{
}

void FloatingToolbarVerticalNestedScroll::setFlickable(QQuickItem *flickable)
{
    if (m_flickable == flickable)
        return;
    if (m_flickable)
        disconnect(m_flickable, nullptr, this, nullptr);
    m_flickable = flickable;
    if (flickable) {
        // Flickable is no public class of Qt Quick: its contentY is reached by its name
        if (flickable->metaObject()->indexOfProperty("contentY") >= 0)
            connect(flickable, SIGNAL(contentYChanged()), this, SLOT(scrolled()));
        else
            qmlWarning(this) << "flickable is no Flickable: nothing is followed";
        // one that is destroyed is none
        connect(flickable, &QObject::destroyed, this,
                &FloatingToolbarVerticalNestedScroll::flickableChanged);
    }
    // where it stands is where the count goes on
    m_place = place();
    emit flickableChanged();
}

void FloatingToolbarVerticalNestedScroll::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    updateThreshold(); // FT:1092-1095
    emit expandedChanged();
}

void FloatingToolbarVerticalNestedScroll::setExpandScrollDistanceThreshold(qreal threshold)
{
    if (m_expandThreshold == threshold)
        return;
    m_expandThreshold = threshold;
    updateThreshold(); // FT:1072-1083
    emit expandScrollDistanceThresholdChanged();
}

void FloatingToolbarVerticalNestedScroll::setCollapseScrollDistanceThreshold(qreal threshold)
{
    if (m_collapseThreshold == threshold)
        return;
    m_collapseThreshold = threshold;
    updateThreshold(); // FT:1072-1083
    emit collapseScrollDistanceThresholdChanged();
}

void FloatingToolbarVerticalNestedScroll::setReverseLayout(bool reverse)
{
    if (m_reverseLayout == reverse)
        return;
    // the factor alone (FT:1084-1087)
    m_reverseLayout = reverse;
    emit reverseLayoutChanged();
}

void FloatingToolbarVerticalNestedScroll::componentComplete()
{
    m_complete = true;
    m_place = place();
    updateThreshold(); // onAttach (FT:1037-1044)
}

double FloatingToolbarVerticalNestedScroll::place() const
{
    if (!m_flickable)
        return 0.0;
    const auto number = [this](const char *name) {
        return m_flickable->property(name).toDouble();
    };
    const double least = number("originY") - number("topMargin");
    const double most = std::max(least, number("originY") + number("contentHeight")
                                                + number("bottomMargin") - m_flickable->height());
    return std::clamp(number("contentY"), least, most);
}

// FT:1098-1105
void FloatingToolbarVerticalNestedScroll::updateThreshold()
{
    m_threshold = m_expanded ? m_contentOffset - m_collapseThreshold
                             : m_contentOffset + m_expandThreshold;
}

// onPostScroll (FT:1046-1062): what the content consumed is how far it went down, so the
// opposite of the change of contentY
void FloatingToolbarVerticalNestedScroll::scrolled()
{
    const double now = place();
    const double consumed = m_place - now;
    m_place = now;
    if (!m_complete || consumed == 0.0)
        return;
    const double scrollDelta = consumed * (m_reverseLayout ? -1.0 : 1.0);
    m_contentOffset += scrollDelta;
    if (scrollDelta < 0.0 && m_contentOffset <= m_threshold) {
        m_threshold = m_contentOffset + m_expandThreshold;
        emit collapse();
    } else if (scrollDelta > 0.0 && m_contentOffset >= m_threshold) {
        m_threshold = m_contentOffset - m_collapseThreshold;
        emit expand();
    }
}

} // namespace Material3
