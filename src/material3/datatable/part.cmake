# SPDX-License-Identifier: BSD-3-Clause
# The extra types DataTable, DataColumn, DataRow, DataCell and PaginatedDataTable, with
# TableColumnWidths and its value tableColumnWidth for the widths of the columns, and the groups
# StateColors and TableBorder.
# Not for apps: DataTableLayout, DataColumnFrame, DataRowFrame and DataCellFrame, the items they
# are, on DataTablePart; TableLabel, what stands in a cell; DataTableButton and DataTableInk, what
# takes the taps and shows them; DataTableCheckBox, DataTableDivider, SortArrow and
# TableBorderLines; DataTablePages, which rows a PaginatedDataTable shows, with
# PaginatedTableHeader, PaginatedTableFooter, RowsPerPageButton and SidewaysView, its parts.
material3_add_part(
    SOURCES
        datacellframe.h datacellframe.cpp
        datacolumnframe.h datacolumnframe.cpp
        datarowframe.h datarowframe.cpp
        datatablelayout.h datatablelayout.cpp
        datatablepages.h datatablepages.cpp
        datatablepart.h datatablepart.cpp
        statecolors.h
        tableborder.h
        tablecolumnwidth.h tablecolumnwidth.cpp
        tablelabel.h tablelabel.cpp
    QML_FILES DataCell.qml DataColumn.qml DataRow.qml DataTable.qml DataTableButton.qml
        DataTableCheckBox.qml DataTableDivider.qml DataTableInk.qml PaginatedDataTable.qml
        PaginatedTableFooter.qml PaginatedTableHeader.qml RowsPerPageButton.qml SidewaysView.qml
        SortArrow.qml TableBorderLines.qml
)
