// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the widths of
// the columns of its Table (rendering/table.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// The references T are lines of flutter: rendering/table.dart.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>

#include <functional>
#include <optional>
#include <vector>

namespace Material3 {

// How wide a column of a table is: the source's TableColumnWidth and its subclasses in one value,
// made by the functions of the singleton TableColumnWidths.
class TableColumnWidth
{
    Q_GADGET
    QML_VALUE_TYPE(tableColumnWidth)

public:
    enum Kind { Unset, Intrinsic, Fixed, Fraction, Flex, Max, Min };

    TableColumnWidth() = default;
    TableColumnWidth(Kind kind, qreal value) : m_kind(kind), m_value(value) { }
    TableColumnWidth(Kind kind, const TableColumnWidth &a, const TableColumnWidth &b)
        : m_kind(kind), m_parts { a, b }
    {
    }

    bool isSet() const { return m_kind != Unset; }

    // What the column asks for, given what its widest cell does (content) and the room of the
    // table, which may be infinite. The least width and the wanted one go by the same rule.
    qreal width(qreal content, qreal room) const;
    // The share of what is left; none: the column gets nothing of it
    std::optional<qreal> flex() const;

    friend bool operator==(const TableColumnWidth &a, const TableColumnWidth &b)
    {
        return a.m_kind == b.m_kind && a.m_value == b.m_value && a.m_parts == b.m_parts;
    }
    friend bool operator!=(const TableColumnWidth &a, const TableColumnWidth &b)
    {
        return !(a == b);
    }

private:
    Kind m_kind = Unset;
    // Of Intrinsic the flex, 0 for none
    qreal m_value = 0;
    // Of Max and Min
    std::vector<TableColumnWidth> m_parts;
};

// The singleton TableColumnWidths: the values of DataColumn.columnWidth.
//
//     DataColumn {
//         label: qsTr("Note")
//         // a tenth of the table, but never less than 100
//         columnWidth: TableColumnWidths.max(TableColumnWidths.fixed(100),
//                                            TableColumnWidths.fraction(0.1))
//     }
class TableColumnWidths : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // As wide as the widest cell, and with a flex a share of the room that is left (T:94)
    Q_INVOKABLE Material3::TableColumnWidth intrinsic(qreal flex = 0) const
    {
        return { TableColumnWidth::Intrinsic, flex };
    }
    // That many pixels, paddings included (T:136)
    Q_INVOKABLE Material3::TableColumnWidth fixed(qreal width) const
    {
        return { TableColumnWidth::Fixed, width };
    }
    // A share of the width that the table is given; 0 in a table without one (T:161)
    Q_INVOKABLE Material3::TableColumnWidth fraction(qreal share) const
    {
        return { TableColumnWidth::Fraction, share };
    }
    // A share of the room that is left, whatever the cells want (T:197)
    Q_INVOKABLE Material3::TableColumnWidth flex(qreal flex = 1) const
    {
        return { TableColumnWidth::Flex, flex };
    }
    // The larger and the smaller one of two (T:235, 287)
    Q_INVOKABLE Material3::TableColumnWidth max(const Material3::TableColumnWidth &a,
                                                const Material3::TableColumnWidth &b) const
    {
        return { TableColumnWidth::Max, a, b };
    }
    Q_INVOKABLE Material3::TableColumnWidth min(const Material3::TableColumnWidth &a,
                                                const Material3::TableColumnWidth &b) const
    {
        return { TableColumnWidth::Min, a, b };
    }
};

// One column as the table computes with it: what its widest cell wants
struct TableColumn
{
    TableColumnWidth width;
    qreal content = 0;
};

// The widths of the columns of a table that is at least minimum and at most maximum wide, which
// may be infinite: _computeColumnWidths (T:1070-1235). least gives what the cells of a column need
// at least; it is asked only where the table has less room than it wants, since that is dear to
// know for a text.
QList<qreal> tableColumnWidths(const QList<TableColumn> &columns, qreal minimum, qreal maximum,
                               const std::function<qreal(int column)> &least);

} // namespace Material3
