// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DataColumn of its DataTable with
// the arrow of the sorted one (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "datatablepart.h"
#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "tablecolumnwidth.h"
#include "tablelabel.h"

#include <QtQml/qqmlregistration.h>

namespace Material3 {

// The item that DataColumn is, and nothing an app uses: the cell of a column in the heading row,
// what the column is like, and the motion of its arrow.
class DataColumnFrame : public DataTablePart, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *labelContent READ labelContent WRITE setLabelContent
               NOTIFY labelContentChanged FINAL)
    Q_PROPERTY(bool numeric READ isNumeric WRITE setNumeric NOTIFY numericChanged FINAL)
    Q_PROPERTY(Material3::TableColumnWidth columnWidth READ columnWidth WRITE setColumnWidth
               RESET resetColumnWidth NOTIFY columnWidthChanged FINAL)
    Q_PROPERTY(bool sortable READ isSortable WRITE setSortable NOTIFY sortableChanged FINAL)
    Q_PROPERTY(MainAxisAlignment headingRowAlignment READ headingRowAlignment
               WRITE setHeadingRowAlignment NOTIFY headingRowAlignmentChanged FINAL)
    Q_PROPERTY(Qt::CursorShape mouseCursor READ mouseCursor WRITE setMouseCursor
               RESET resetMouseCursor NOTIFY mouseCursorChanged FINAL)
    // The text, which the QML file draws
    Q_PROPERTY(QQuickItem *labelItem READ labelItem WRITE setLabelItem NOTIFY labelItemChanged
               FINAL)
    Q_PROPERTY(QQuickItem *arrowItem READ arrowItem NOTIFY arrowItemChanged FINAL)
    QML_ELEMENT

public:
    // Where the label and the arrow stand in the heading (flutter: rendering/flex.dart:195). Center
    // has the number that the Center of an Item's transformOrigin has: a type of QML has one
    // value of a name.
    enum MainAxisAlignment {
        Start = 1,
        End = 2,
        Center = 4,
        SpaceBetween = 5,
        SpaceAround = 6,
        SpaceEvenly = 7
    };
    Q_ENUM(MainAxisAlignment)

    static constexpr qreal arrowSize = 16; // data_table.dart:1504
    static constexpr qreal arrowPadding = 2; // data_table.dart:864
    static constexpr double arrowDuration = 150; // data_table.dart:869

    explicit DataColumnFrame(QQuickItem *parent = nullptr);

    QQuickItem *labelContent() const { return m_label.content(); }
    void setLabelContent(QQuickItem *content);
    bool isNumeric() const { return m_numeric; }
    void setNumeric(bool numeric);
    TableColumnWidth columnWidth() const { return m_columnWidth; }
    void setColumnWidth(const TableColumnWidth &width);
    void resetColumnWidth() { setColumnWidth({}); }
    bool isSortable() const { return m_sortable; }
    void setSortable(bool sortable);
    MainAxisAlignment headingRowAlignment() const { return m_alignment; }
    void setHeadingRowAlignment(MainAxisAlignment alignment);
    void setMouseCursor(Qt::CursorShape shape);
    void resetMouseCursor();
    QQuickItem *labelItem() const { return m_label.text(); }
    void setLabelItem(QQuickItem *label);
    QQuickItem *arrowItem() const { return m_arrow; }

    bool isInteractive() const override { return m_sortable; }
    StateColors *stateColors() const override;
    void tap() override;

    // Without the paddings
    qreal wantedWidth() const { return m_label.wantedWidth() + besideLabel(); }
    qreal leastWidth() const { return m_label.leastWidth() + besideLabel(); }
    // Places the label and the arrow in the cell, which has its size, with the paddings on the
    // left and on the right
    void layOut(qreal left, qreal right, bool mirrored);
    // Whether the table is sorted by this column, and how: the arrow moves there, or is there at
    // once (_SortArrow, data_table.dart:1407-1493)
    void showSorted(bool sorted, bool ascending, bool atOnce);

signals:
    void labelContentChanged();
    void numericChanged();
    void columnWidthChanged();
    void sortableChanged();
    void arrowItemChanged();
    void headingRowAlignmentChanged();
    void mouseCursorChanged();
    void labelItemChanged();
    // The source's onSort: a tap on the heading asks for the rows sorted by this column.
    // columnIndex counts the columns.
    void sort(int columnIndex, bool ascending);

protected:
    void componentComplete() override;
    QQuickItem *inkPlace() override { return parentItem(); }

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    void watch(QQuickItem *item);
    void makeArrow();
    void drawArrow();
    // The arrow with its gap, and the same room before a label in the middle
    // (data_table.dart:947-960)
    qreal besideLabel() const;

    TableLabel m_label;
    QPointer<QQuickItem> m_arrow;
    TableColumnWidth m_columnWidth;
    MainAxisAlignment m_alignment = Start;
    bool m_numeric = false;
    bool m_sortable = false;

    AnimationController m_opacity { arrowDuration };
    AnimationController m_orientation { arrowDuration };
    // Half turns that are done
    int m_halfTurns = 0;
    bool m_shown = false;
    bool m_sorted = false;
    // Whether the arrow points up, and whether it was ever told
    bool m_up = true;
    bool m_hasUp = false;
};

} // namespace Material3
