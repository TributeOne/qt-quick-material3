// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the footer of its PaginatedDataTable
// (paginated_data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The row below the table of a PaginatedDataTable. Not for apps.
SidewaysView {
    id: root

    required property DataTablePages pages
    property list<int> availableRowsPerPage
    property bool rowsPerPageSelectable: false
    property bool showFirstLastButtons: false
    property color arrowHeadColor

    // The width without scrolling
    readonly property real contentWanted: row.width

    // The parts, for tests
    readonly property alias rowsPerPageLabel: perPage
    readonly property alias rowsPerPageButton: choice
    readonly property alias pageInfoItem: info
    readonly property alias firstPageButton: first
    readonly property alias previousPageButton: previous
    readonly property alias nextPageButton: next
    readonly property alias lastPageButton: last

    // PT:566-567
    readonly property list<int> offered: root.availableRowsPerPage.filter(value => value <= root.pages.rowCount || value === root.pages.rowsPerPage)

    // The number that holds is among them, also where the app has not offered it: the source asserts
    // that it has (PT:163-168)
    function withPresent(numbers: list<int>): list<int> {
        const present = root.pages.rowsPerPage;
        if (numbers.includes(present))
            return numbers;
        return [...numbers.filter(value => value < present), present, ...numbers.filter(value => value > present)];
    }

    // material_localizations.dart:1162-1166
    function pageInfo(): string {
        const text = root.pages.rowCountApproximate ? qsTr("%1–%2 of about %3") : qsTr("%1–%2 of %3");
        return text.arg(root.pages.firstRowIndex + 1).arg(Math.min(root.pages.firstRowIndex + root.pages.rowsPerPage, root.pages.rowCount)).arg(root.pages.rowCount);
    }

    component FooterText: Label {
        id: footerText

        anchors.verticalCenter: parent?.verticalCenter
        textFormat: Text.PlainText
        font: footerText.Theme.textTheme.bodySmall.font
        lineHeight: footerText.Theme.textTheme.bodySmall.pixelLineHeight
        color: footerText.Theme.textTheme.bodySmall.color
    }

    // At 54 % (PT:716), a disabled one too: the opacity is that of the icons and not of the color
    component PageButton: IconButton {
        id: pageButton

        anchors.verticalCenter: parent?.verticalCenter
        color: Qt.alpha(root.arrowHeadColor, root.arrowHeadColor.a * 0.54)
        disabledColor: Qt.alpha(pageButton.Theme.colorScheme.onSurface, 0.38 * 0.54)
    }

    component Gap: Item {
        height: 1
    }

    height: 56 // PT:720
    contentWidth: Math.max(row.width, root.width)
    // it begins with its end (reverse, PT:724)
    fromRight: !root.LayoutMirroring.enabled

    Row {
        id: row

        x: root.LayoutMirroring.enabled ? 0 : root.contentWidth - row.width
        height: root.height

        Gap {
            width: 14 // PT:574
            visible: root.rowsPerPageSelectable
        }

        FooterText {
            id: perPage

            text: qsTr("Rows per page:") // material_localizations.dart:1169
            visible: root.rowsPerPageSelectable
        }

        // PT:576-589
        Item {
            width: Math.max(64, choice.implicitWidth)
            height: row.height
            visible: root.rowsPerPageSelectable

            RowsPerPageButton {
                id: choice

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                label: perPage.text
                value: root.pages.rowsPerPage
                options: root.withPresent(root.offered)
                // without an item there is nothing to choose (dropdown.dart:1631)
                enabled: root.offered.length > 0
                onChosen: value => root.pages.selectRowsPerPage(value)
            }
        }

        Gap {
            width: 32 // PT:593
        }

        FooterText {
            id: info

            text: root.pageInfo()
        }

        Gap {
            width: 32 // PT:602
        }

        PageButton {
            id: first

            icon.name: "skip_previous"
            tooltip: qsTr("First page") // material_localizations.dart:1104
            visible: root.showFirstLastButtons
            enabled: root.pages.hasPreviousPage
            onClicked: root.pages.toFirstPage()
        }

        PageButton {
            id: previous

            icon.name: "chevron_left"
            tooltip: qsTr("Previous page") // material_localizations.dart:1101
            enabled: root.pages.hasPreviousPage
            onClicked: root.pages.toPreviousPage()
        }

        Gap {
            width: 24 // PT:618
        }

        PageButton {
            id: next

            icon.name: "chevron_right"
            tooltip: qsTr("Next page") // material_localizations.dart:1098
            enabled: root.pages.hasNextPage
            onClicked: root.pages.toNextPage()
        }

        PageButton {
            id: last

            icon.name: "skip_next"
            tooltip: qsTr("Last page") // material_localizations.dart:1107
            visible: root.showFirstLastButtons
            enabled: root.pages.hasNextPage
            onClicked: root.pages.toLastPage()
        }

        Gap {
            width: 14 // PT:634
        }
    }
}
