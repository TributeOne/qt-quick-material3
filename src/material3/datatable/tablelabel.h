// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQuick/QQuickItem>
#include <QtGui/QFont>
#include <QtCore/QPointer>
#include <QtCore/QString>

namespace Material3 {

// What stands in a cell of a DataTable, the text or an item of the app, with the widths a table
// asks it for. Not for apps.
class TableLabel
{
public:
    void setText(QQuickItem *text) { m_text = text; }
    void setContent(QQuickItem *content) { m_content = content; }
    QQuickItem *text() const { return m_text; }
    QQuickItem *content() const { return m_content; }
    // The one that is shown
    QQuickItem *item() const { return m_content ? m_content : m_text; }

    // The width it wants, all in one line. An item without an implicit width has the width that
    // the app gave it.
    qreal wantedWidth() const;
    // The least one: that of the longest word of a text; an item is never narrower than it wants
    qreal leastWidth() const;
    // Gives the item the width, unless that is the app's own
    void giveWidth(qreal width) const;

private:
    QPointer<QQuickItem> m_text;
    QPointer<QQuickItem> m_content;
    // The words are measured again only where they are others
    mutable QString m_measured;
    mutable QFont m_font;
    mutable qreal m_leastWidth = 0;
};

} // namespace Material3
