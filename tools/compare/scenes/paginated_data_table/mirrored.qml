// SPDX-License-Identifier: BSD-3-Clause

// The page of plain.qml from right to left.

import QtQuick
import Material3

PaginatedDataTableScene {
    id: scene

    everything: true
    parts: ({
            container: surface(scene.table.background),
            title: text(scene.heading.label),
            action: icon(scene.button(add)),
            heading_0: text((scene.table.tableItem.children.filter(child => child instanceof DataColumn)[0] as DataColumn).labelItem),
            heading_1: text((scene.table.tableItem.children.filter(child => child instanceof DataColumn)[1] as DataColumn).labelItem),
            cell_0_0: text(scene.cell(0, 0)),
            cell_0_1: text(scene.cell(0, 1)),
            cell_1_0: text(scene.cell(1, 0)),
            cell_1_1: text(scene.cell(1, 1)),
            cell_2_0: text(scene.cell(2, 0)),
            cell_2_1: text(scene.cell(2, 1)),
            per_page: text(scene.footer.rowsPerPageLabel),
            value: text(scene.footer.rowsPerPageButton.valueItem),
            drop: icon(scene.footer.rowsPerPageButton.arrowItem),
            info: text(scene.footer.pageInfoItem),
            first: icon(scene.button(scene.footer.firstPageButton)),
            previous: icon(scene.button(scene.footer.previousPageButton)),
            next: icon(scene.button(scene.footer.nextPageButton)),
            last: icon(scene.button(scene.footer.lastPageButton))
        })
    table.header: "Items"
    table.actions: IconButton {
        id: add

        icon.name: "add"
    }
    table.firstRowIndex: 3
    table.LayoutMirroring.enabled: true
}
