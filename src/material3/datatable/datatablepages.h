// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the state of its PaginatedDataTable
// (paginated_data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "datarowframe.h"
#include "datatablelayout.h"

#include <QtCore/QList>
#include <QtCore/QPointer>
#include <QtCore/QVariantList>
#include <QtQml/QJSValue>
#include <QtQml/QQmlComponent>
#include <QtQuick/QQuickItem>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Material3 {

// Which page a PaginatedDataTable shows, and the rows of it: the source's PaginatedDataTableState
// (paginated_data_table.dart:387). Not for apps.
//
// The rows are made here and not by a Repeater since each is told its place in all the data and
// not that on the page, and since one that is not there yet has another form (_getRows(),
// paginated_data_table.dart:488-511). A row that stays on the page stays the same item.
//
// After a change they are made with the next frame, as the source builds them, and not at once: a
// binding of the app to rowCount say is still being carried out then, and a row that is made may
// change what it reads. An item for that alone, it draws nothing.
class DataTablePages : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(Material3::DataTableLayout *table READ table WRITE setTable NOTIFY tableChanged
                       FINAL)
    // The row of the app, one that waits for its data and one without any
    Q_PROPERTY(QQmlComponent *delegate READ delegate WRITE setDelegate NOTIFY delegateChanged
                       FINAL)
    Q_PROPERTY(QQmlComponent *waitingRow MEMBER m_waitingRow NOTIFY formsChanged FINAL)
    Q_PROPERTY(QQmlComponent *blankRow MEMBER m_blankRow NOTIFY formsChanged FINAL)
    Q_PROPERTY(int rowCount READ rowCount WRITE setRowCount NOTIFY rowCountChanged FINAL)
    Q_PROPERTY(bool rowCountApproximate READ isRowCountApproximate WRITE setRowCountApproximate
                       NOTIFY rowCountApproximateChanged FINAL)
    Q_PROPERTY(QJSValue rowAvailable READ rowAvailable WRITE setRowAvailable
                       NOTIFY rowAvailableChanged FINAL)
    Q_PROPERTY(int rowsPerPage READ rowsPerPage WRITE setRowsPerPage NOTIFY rowsPerPageChanged
                       FINAL)
    Q_PROPERTY(int firstRowIndex READ firstRowIndex WRITE setFirstRowIndex
                       NOTIFY firstRowIndexChanged FINAL)
    Q_PROPERTY(bool showEmptyRows READ showsEmptyRows WRITE setShowEmptyRows
                       NOTIFY showEmptyRowsChanged FINAL)
    Q_PROPERTY(bool hasPreviousPage READ hasPreviousPage NOTIFY placeChanged FINAL)
    Q_PROPERTY(bool hasNextPage READ hasNextPage NOTIFY placeChanged FINAL)
    // The rows that lack on the page, with showEmptyRows: false
    Q_PROPERTY(int missingRows READ missingRows NOTIFY placeChanged FINAL)
    // For each column whether a row that waits has an indicator in it
    Q_PROPERTY(QVariantList indicators READ indicators NOTIFY indicatorsChanged FINAL)
    QML_ELEMENT

public:
    explicit DataTablePages(QQuickItem *parent = nullptr);

    DataTableLayout *table() const { return m_table; }
    void setTable(DataTableLayout *table);
    QQmlComponent *delegate() const { return m_delegate; }
    void setDelegate(QQmlComponent *delegate);
    int rowCount() const { return m_rowCount; }
    void setRowCount(int count);
    bool isRowCountApproximate() const { return m_approximate; }
    void setRowCountApproximate(bool approximate);
    QJSValue rowAvailable() const { return m_available; }
    void setRowAvailable(const QJSValue &available);
    int rowsPerPage() const { return m_rowsPerPage; }
    void setRowsPerPage(int rows);
    int firstRowIndex() const { return m_first; }
    void setFirstRowIndex(int index);
    bool showsEmptyRows() const { return m_showEmptyRows; }
    void setShowEmptyRows(bool show);

    bool hasPreviousPage() const { return m_first > 0; }
    // _isNextPageUnavailable(), paginated_data_table.dart:529-530
    bool hasNextPage() const;
    int missingRows() const;
    QVariantList indicators() const { return m_indicators; }

    // The page with this row
    Q_INVOKABLE void pageTo(int rowIndex);
    Q_INVOKABLE void toFirstPage();
    Q_INVOKABLE void toPreviousPage();
    Q_INVOKABLE void toNextPage();
    Q_INVOKABLE void toLastPage();
    // A choice of the person: a binding of the app to rowsPerPage stays
    Q_INVOKABLE void selectRowsPerPage(int rows);
    // The source's notifyListeners(): asks again which rows are there, and tells those that stay
    // their index anew, so that what they read by it is read again. The items stay, with the focus
    // and a press.
    Q_INVOKABLE void refresh();
    // The choice of the rows per page does not have the number that holds
    Q_INVOKABLE void warnNotOffered();

signals:
    void tableChanged();
    void delegateChanged();
    void formsChanged();
    void rowCountChanged();
    void rowCountApproximateChanged();
    void rowAvailableChanged();
    void rowsPerPageChanged();
    void firstRowIndexChanged();
    void showEmptyRowsChanged();
    void placeChanged();
    void indicatorsChanged();
    void pageChanged(int firstRowIndex);
    void rowsPerPageSelected(int rowsPerPage);

protected:
    void componentComplete() override;
    void updatePolish() override;

private:
    enum Kind { Data, Waiting, Blank };
    struct Row
    {
        int index;
        Kind kind;
        QPointer<DataRowFrame> item;
        // what it was made from: a row of another delegate is not kept
        QPointer<QQmlComponent> form;
        // it takes no input: it has no place on the page any more and goes with the next frame
        bool held = false;
    };

    QList<Row> wantedRows();
    QQmlComponent *formOf(Kind kind) const;
    bool isAvailable(int index);
    bool isGone() const;
    DataRowFrame *makeRow(const Row &row);
    static void dropRow(const Row &row);
    void changed();
    void updateRowsLater();
    void holdRows();
    void repeat();
    void updateRows();
    void columnsChanged();
    void updateIndicators();

    QPointer<DataTableLayout> m_table;
    QPointer<QQmlComponent> m_delegate;
    QQmlComponent *m_waitingRow = nullptr;
    QQmlComponent *m_blankRow = nullptr;
    QJSValue m_available;
    QList<Row> m_rows;
    QVariantList m_indicators;
    int m_rowCount = 0;
    int m_rowsPerPage = 10; // defaultRowsPerPage, paginated_data_table.dart:294
    int m_first = 0;
    bool m_approximate = false;
    bool m_showEmptyRows = true;
    bool m_complete = false;
    bool m_updating = false;
    bool m_again = false;
    bool m_due = false;
    bool m_refreshes = false;
    bool m_repeated = false;
    bool m_columnsDue = false;
};

} // namespace Material3
