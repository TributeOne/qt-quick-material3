// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DataRow of its DataTable
// (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "datatablepart.h"

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QList>
#include <QtCore/QPointer>

namespace Material3 {

class DataCellFrame;

// Where the columns of a table are, for a row: each with its place and its paddings, and in which
// heights its cells may be
struct DataTableColumns
{
    struct Column
    {
        qreal x = 0;
        qreal width = 0;
        qreal left = 0;
        qreal right = 0;
        bool numeric = false;
        // Which of the cells is in it: there is no column here that is hidden
        qsizetype cell = 0;
    };
    QList<Column> columns;
    // Of the check boxes, without a width where there are none
    qreal checkBoxX = 0;
    qreal checkBoxWidth = 0;
    // And of their column
    qreal checkBoxFrom = 0;
    qreal checkBoxTo = 0;
    qreal minHeight = 0;
    qreal maxHeight = 0;
    bool mirrored = false;
};

// The item that DataRow is, and nothing an app uses: it has whether it is selected, and places
// its cells where the table says.
class DataRowFrame : public DataTablePart
{
    Q_OBJECT
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected NOTIFY selectedChanged FINAL)
    Q_PROPERTY(bool selectable READ isSelectable WRITE setSelectable NOTIFY selectableChanged
               FINAL)
    Q_PROPERTY(Material3::StateColors *color READ color CONSTANT FINAL)
    Q_PROPERTY(Qt::CursorShape mouseCursor READ mouseCursor WRITE setMouseCursor
               RESET resetMouseCursor NOTIFY mouseCursorChanged FINAL)
    // The fill the app gave for the state; not valid for none
    Q_PROPERTY(QColor ownFill READ ownFill NOTIFY ownFillChanged FINAL)
    Q_PROPERTY(QQuickItem *checkBoxItem READ checkBoxItem NOTIFY checkBoxItemChanged FINAL)
    QML_ELEMENT

public:
    explicit DataRowFrame(QQuickItem *parent = nullptr);
    ~DataRowFrame() override;

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);
    bool isSelectable() const { return m_selectable; }
    void setSelectable(bool selectable);
    // Selects it or not, as a tap does, and tells the app
    void select(bool selected);
    StateColors *color();
    void setMouseCursor(Qt::CursorShape shape);
    void resetMouseCursor();
    QColor ownFill() const;
    // Whether others in the table can be selected and this one cannot (data_table.dart:1141-1142)
    void setUnselectable(bool unselectable);
    QQuickItem *checkBoxItem() const { return m_checkBox; }

    bool isInteractive() const override { return m_selectable || m_tellsLongPress; }
    bool takesLongPress(qreal x) const override;
    StateColors *stateColors() const override;
    void tap() override;
    void longPress() override { emit longPressed(); }

    QList<DataCellFrame *> cells() const;
    // Whether the table shows it: only such a row counts among those that can be selected
    bool isPlaced() const { return m_placed; }
    void setPlaced(bool placed);
    // Which of its cells has the mouse for itself. Qt tells the one that the mouse comes to before
    // the one that it leaves.
    void setCellHovered(DataCellFrame *cell, bool hovered);
    // Makes the check box, or hides it
    void showCheckBox(bool show);
    // Places the cells and gives the height of the row
    qreal layOut(const DataTableColumns &columns);

signals:
    void selectedChanged();
    void selectableChanged();
    void mouseCursorChanged();
    void ownFillChanged();
    void checkBoxItemChanged();
    // The source's onSelectChanged: a tap, or the check box of the heading, has turned selected
    void toggled(bool selected);
    // The source's onLongPress
    void longPressed();

protected:
    void connectNotify(const QMetaMethod &signal) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    QQuickItem *inkPlace() override { return this; }
    void tableWillChange() override;

private:
    void giveTable();
    void colorsChanged();
    void count();

    StateColors *m_color = nullptr;
    QPointer<QQuickItem> m_checkBox;
    QPointer<QQuickItem> m_hoveredCell;
    qreal m_checkBoxFrom = 0;
    qreal m_checkBoxTo = 0;
    bool m_selected = false;
    bool m_selectable = false;
    bool m_unselectable = false;
    bool m_tellsLongPress = false;
    bool m_placed = false;
    // What the table has counted of it
    bool m_countedSelectable = false;
    bool m_countedSelected = false;
};

} // namespace Material3
