// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its DataTable (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short reference: DT is data_table.dart.

#pragma once

#include "datarowframe.h"
#include "statecolors.h"
#include "tableborder.h"
#include "typography/textstyle.h"
#include "wrap/childlayout.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QPointer>

namespace Material3 {

class DataColumnFrame;

// The item that DataTable is, and nothing an app uses: it finds the columns and the rows among its
// children, gives the columns their widths and places everything.
//
// All of that is done once before a frame, however many cells have changed (ChildLayout). A text
// is measured when it changes and not with every layout, and what it needs at least only where the
// table has less room than its columns want. The implicit width never depends on the width, so an
// app may bind the one to the other: the new one is told before the width is read.
class DataTableLayout : public ChildLayout
{
    Q_OBJECT
    Q_PROPERTY(int sortColumnIndex READ sortColumnIndex WRITE setSortColumnIndex
               NOTIFY sortColumnIndexChanged FINAL)
    Q_PROPERTY(bool sortAscending READ isSortAscending WRITE setSortAscending
               NOTIFY sortAscendingChanged FINAL)
    Q_PROPERTY(bool selectsAllRows READ selectsAllRows WRITE setSelectsAllRows
               NOTIFY selectsAllRowsChanged FINAL)
    Q_PROPERTY(bool showCheckboxColumn READ showsCheckboxColumn WRITE setShowCheckboxColumn
               NOTIFY showCheckboxColumnChanged FINAL)
    Q_PROPERTY(qreal dataRowMinHeight READ dataRowMinHeight WRITE setDataRowMinHeight
               NOTIFY measuresChanged FINAL)
    Q_PROPERTY(qreal dataRowMaxHeight READ dataRowMaxHeight WRITE setDataRowMaxHeight
               NOTIFY measuresChanged FINAL)
    Q_PROPERTY(qreal headingRowHeight READ headingRowHeight WRITE setHeadingRowHeight
               NOTIFY measuresChanged FINAL)
    Q_PROPERTY(qreal horizontalMargin READ horizontalMargin WRITE setHorizontalMargin
               NOTIFY measuresChanged FINAL)
    Q_PROPERTY(qreal columnSpacing READ columnSpacing WRITE setColumnSpacing
               NOTIFY measuresChanged FINAL)
    Q_PROPERTY(qreal checkboxHorizontalMargin READ checkboxHorizontalMargin
               WRITE setCheckboxHorizontalMargin RESET resetCheckboxHorizontalMargin
               NOTIFY measuresChanged FINAL)
    Q_PROPERTY(qreal dividerThickness MEMBER m_dividerThickness NOTIFY looksChanged FINAL)
    Q_PROPERTY(bool showBottomBorder MEMBER m_showBottomBorder NOTIFY looksChanged FINAL)
    Q_PROPERTY(Material3::TextStyle dataTextStyle MEMBER m_dataTextStyle
               NOTIFY textStylesChanged FINAL)
    Q_PROPERTY(QColor dataTextColor MEMBER m_dataTextColor NOTIFY looksChanged FINAL)
    Q_PROPERTY(Material3::TextStyle headingTextStyle MEMBER m_headingTextStyle
               NOTIFY textStylesChanged FINAL)
    Q_PROPERTY(QColor headingTextColor MEMBER m_headingTextColor NOTIFY looksChanged FINAL)
    Q_PROPERTY(Material3::StateColors *dataRowColor READ dataRowColor CONSTANT FINAL)
    Q_PROPERTY(Material3::StateColors *headingRowColor READ headingRowColor CONSTANT FINAL)
    Q_PROPERTY(Material3::TableBorder *border READ border CONSTANT FINAL)
    // Not for apps: what the QML files draw by
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    Q_PROPERTY(int headingCheckState READ headingCheckState NOTIFY headingCheckStateChanged FINAL)
    Q_PROPERTY(QQuickItem *headingCheckBoxItem READ headingCheckBoxItem
               NOTIFY headingCheckBoxItemChanged FINAL)
    // Where a column and a row meet the next one
    Q_PROPERTY(QList<qreal> columnEdges READ columnEdges NOTIFY edgesChanged FINAL)
    Q_PROPERTY(QList<qreal> rowEdges READ rowEdges NOTIFY edgesChanged FINAL)
    QML_ELEMENT

public:
    explicit DataTableLayout(QQuickItem *parent = nullptr);
    ~DataTableLayout() override;

    int sortColumnIndex() const { return m_sortColumnIndex; }
    void setSortColumnIndex(int index);
    bool isSortAscending() const { return m_sortAscending; }
    void setSortAscending(bool ascending);
    bool selectsAllRows() const { return m_selectsAllRows; }
    void setSelectsAllRows(bool selects);
    bool showsCheckboxColumn() const { return m_showCheckboxColumn; }
    void setShowCheckboxColumn(bool show);
    qreal dataRowMinHeight() const { return m_dataRowMinHeight; }
    void setDataRowMinHeight(qreal height) { setMeasure(m_dataRowMinHeight, height); }
    qreal dataRowMaxHeight() const { return m_dataRowMaxHeight; }
    void setDataRowMaxHeight(qreal height) { setMeasure(m_dataRowMaxHeight, height); }
    qreal headingRowHeight() const { return m_headingRowHeight; }
    void setHeadingRowHeight(qreal height) { setMeasure(m_headingRowHeight, height); }
    qreal horizontalMargin() const { return m_horizontalMargin; }
    void setHorizontalMargin(qreal margin) { setMeasure(m_horizontalMargin, margin); }
    qreal columnSpacing() const { return m_columnSpacing; }
    void setColumnSpacing(qreal spacing) { setMeasure(m_columnSpacing, spacing); }
    qreal checkboxHorizontalMargin() const { return m_checkboxHorizontalMargin; }
    void setCheckboxHorizontalMargin(qreal margin)
    {
        setMeasure(m_checkboxHorizontalMargin, margin);
    }
    void resetCheckboxHorizontalMargin() { setCheckboxHorizontalMargin(-1); }
    StateColors *dataRowColor() { return &m_dataRowColor; }
    StateColors *headingRowColor() { return &m_headingRowColor; }
    TableBorder *border() { return &m_border; }
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    int headingCheckState() const { return m_headingCheckState; }
    QQuickItem *headingCheckBoxItem() const { return m_headingCheckBox; }
    QList<qreal> columnEdges() const { return m_columnEdges; }
    QList<qreal> rowEdges() const { return m_rowEdges; }

    QList<DataColumnFrame *> columns() const;
    QList<DataRowFrame *> rows() const;
    // Something in a column, a row or a cell has another size
    void partChanged();
    // So many more of the rows that are shown can be selected, and are
    void countSelection(int selectable, int selected);
    void tapHeading(DataColumnFrame *column);
    // _handleSelectAll (DT:838-851)
    Q_INVOKABLE void tapHeadingCheckBox();
    // Puts a check box of the heading or of a row into its column
    static void placeCheckBox(QQuickItem *checkBox, const DataTableColumns &columns,
                              qreal rowHeight);
    // And before the first of the parts among its siblings, for the Tab key
    static void putFirst(QQuickItem *checkBox);

signals:
    void sortColumnIndexChanged();
    void sortAscendingChanged();
    void selectsAllRowsChanged();
    void showCheckboxColumnChanged();
    void measuresChanged();
    // Apart from looksChanged(): the colors follow the styles
    void textStylesChanged();
    void looksChanged();
    void mirroredChanged();
    void headingCheckStateChanged();
    void headingCheckBoxItemChanged();
    void edgesChanged();
    // The source's onSelectAll: the check box in the heading was tapped
    void selectAll(bool checked);

protected:
    void arrange(const QList<QQuickItem *> &children) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void updatePolish() override;

private:
    void setMeasure(qreal &measure, qreal value);
    // The margins of a check box (DT:889-898)
    qreal checkBoxStart() const;
    qreal checkBoxEnd() const;
    void showHeadingCheckBox(bool show);
    void updateCheckState();

    int m_sortColumnIndex = -1;
    bool m_sortAscending = true;
    bool m_selectsAllRows = true;
    bool m_showCheckboxColumn = true; // DT:505
    qreal m_dataRowMinHeight = 48; // DT:1037, constants.dart:27
    qreal m_dataRowMaxHeight = 48; // DT:1042
    qreal m_headingRowHeight = 56; // DT:854
    qreal m_horizontalMargin = 24; // DT:858
    qreal m_columnSpacing = 56; // DT:861
    qreal m_checkboxHorizontalMargin = -1;
    qreal m_dividerThickness = 1; // DT:867
    bool m_showBottomBorder = false; // DT:506
    TextStyle m_dataTextStyle;
    QColor m_dataTextColor;
    TextStyle m_headingTextStyle;
    QColor m_headingTextColor;
    StateColors m_dataRowColor;
    StateColors m_headingRowColor;
    TableBorder m_border;
    bool m_mirrored = false;
    int m_headingCheckState = Qt::Unchecked;
    int m_selectable = 0;
    int m_selected = 0;
    // While many rows change at once, and when the table goes
    bool m_keepsCheckState = false;
    // While the implicit width is told, and whether a part came, went or changed meanwhile
    bool m_tellsWidth = false;
    bool m_partsChanged = false;
    QPointer<QQuickItem> m_headingCheckBox;
    QList<qreal> m_columnEdges;
    QList<qreal> m_rowEdges;
    // Until the next frame is prepared: what is shown is there for the first time
    bool m_new = true;
};

} // namespace Material3
