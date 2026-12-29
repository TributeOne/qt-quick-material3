// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see datatablepart.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datatablepart.h"

#include "datatablelayout.h"
#include "ink/moduleitem_p.h"

namespace Material3 {

DataTablePart::DataTablePart(QQuickItem *parent) : QQuickItem(parent)
{
    connect(this, &DataTablePart::interactiveChanged, this, &DataTablePart::makeButton);
}

DataTableLayout *DataTablePart::table() const
{
    return m_table;
}

void DataTablePart::setTable(DataTableLayout *table)
{
    if (m_table == table)
        return;
    tableWillChange();
    m_table = table;
    emit tableChanged();
    emit stateColorsChanged();
    makeButton();
}

void DataTablePart::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    m_ink.setHovered(hovered);
    emit hoveredChanged();
}

void DataTablePart::setHoverTaken(bool taken)
{
    if (m_hoverTaken == taken)
        return;
    m_hoverTaken = taken;
    emit hoverTakenChanged();
}

void DataTablePart::tapLate()
{
    if (m_table && isEnabled())
        tap();
}

void DataTablePart::componentComplete()
{
    QQuickItem::componentComplete();
    makeButton();
}

void DataTablePart::layoutChanged()
{
    if (m_table)
        m_table->partChanged();
}

void DataTablePart::makeButton()
{
    if (m_button || !m_table || !isComponentComplete() || !isInteractive())
        return;
    QQuickItem *button =
            createModuleItem("DataTableButton", this,
                             { { QStringLiteral("part"), QVariant::fromValue(this) } });
    if (!button)
        return;
    m_button = button;
    button->setParentItem(this);
    // the Tab key goes through the children in their order: the part first, then what lies in it
    if (QQuickItem *first = childItems().constFirst(); first != button)
        button->stackBefore(first);
    m_ink.setPlace("DataTableInk", inkPlace());
    m_ink.setControl(button);
    emit buttonItemChanged();
}

} // namespace Material3
