// SPDX-License-Identifier: BSD-3-Clause
#include "tablelabel.h"

#include <QtGui/QTextLayout>

#include <algorithm>

namespace Material3 {

qreal TableLabel::wantedWidth() const
{
    const QQuickItem *shown = item();
    if (!shown)
        return 0;
    if (shown == m_content && shown->implicitWidth() <= 0)
        return shown->width();
    return shown->implicitWidth();
}

qreal TableLabel::leastWidth() const
{
    if (!m_text || m_content)
        return wantedWidth();
    const QString text = m_text->property("text").toString();
    const QFont font = m_text->property("font").value<QFont>();
    if (text != m_measured || font != m_font) {
        m_measured = text;
        m_font = font;
        QString lines = text;
        lines.replace(QLatin1Char('\n'), QChar::LineSeparator);
        QTextLayout layout(lines, font);
        layout.beginLayout();
        while (layout.createLine().isValid()) { }
        layout.endLayout();
        m_leastWidth = layout.minimumWidth();
    }
    return std::min(m_leastWidth, wantedWidth());
}

void TableLabel::giveWidth(qreal width) const
{
    QQuickItem *shown = item();
    if (shown && (shown != m_content || shown->implicitWidth() > 0))
        shown->setWidth(width);
}

} // namespace Material3
