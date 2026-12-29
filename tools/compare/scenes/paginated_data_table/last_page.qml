// SPDX-License-Identifier: BSD-3-Clause

// The last page without its empty row.

import QtQuick
import Material3

PaginatedDataTableScene {
    id: scene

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
            info: text(scene.footer.pageInfoItem),
            previous: icon(scene.button(scene.footer.previousPageButton)),
            next: icon(scene.button(scene.footer.nextPageButton))
        })
    table.header: "Items"
    table.actions: IconButton {
        id: add

        icon.name: "add"
    }
    table.firstRowIndex: 6
    table.showEmptyRows: false
}
