// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SideSheet, from Material's Android library (docs/decisions/0025): a standard sheet over the
// page, a coplanar one beside which the page shrinks, a detached one, one at the start edge,
// a modal one with a back button and actions, and a detached modal one. Each section's button
// opens or closes what its title says. The original has no side sheet: the counter gallery
// shows a placeholder for this page.
Item {
    id: root

    // The content of every sheet: three filters
    component Filters: ColumnLayout {
        id: filters

        required property SideSheet sheet

        width: filters.sheet.availableWidth
        spacing: 0

        CheckboxListTile {
            Layout.fillWidth: true
            title: qsTr("Downloaded")
        }

        CheckboxListTile {
            Layout.fillWidth: true
            title: qsTr("Favorites")
        }

        CheckboxListTile {
            Layout.fillWidth: true
            title: qsTr("Recently added")
        }
    }

    // A section: its title and the button that opens or closes its sheet
    component Section: ColumnLayout {
        id: section

        required property string title
        required property SideSheet sheet

        spacing: 8

        SectionTitle {
            text: section.title
        }

        TextButton {
            text: section.sheet.sheetState === SideSheet.Hidden ? qsTr("Open") : qsTr("Close")
            onClicked: {
                if (section.sheet.sheetState === SideSheet.Hidden)
                    section.sheet.open();
                else
                    section.sheet.close();
            }
        }
    }

    Flickable {
        anchors.fill: parent
        // the page shrinks beside the coplanar sheet
        anchors.rightMargin: coplanarSheet.rightEdge !== root.LayoutMirroring.enabled ? coplanarSheet.coplanarMargin : 0
        anchors.leftMargin: coplanarSheet.rightEdge === root.LayoutMirroring.enabled ? coplanarSheet.coplanarMargin : 0
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 16

            Section {
                title: qsTr("Standard")
                sheet: standardSheet
            }

            Section {
                title: qsTr("Coplanar")
                sheet: coplanarSheet
            }

            Section {
                title: qsTr("Detached")
                sheet: detachedSheet
            }

            Section {
                title: qsTr("Start edge")
                sheet: startSheet
            }

            Section {
                title: qsTr("Modal")
                sheet: modalSheet
            }

            Section {
                title: qsTr("Modal, detached")
                sheet: detachedModalSheet
            }
        }
    }

    SideSheet {
        id: standardSheet

        headline: qsTr("Filters")

        Filters {
            sheet: standardSheet
        }
    }

    SideSheet {
        id: coplanarSheet

        headline: qsTr("Filters")
        coplanar: true

        Filters {
            sheet: coplanarSheet
        }
    }

    SideSheet {
        id: detachedSheet

        headline: qsTr("Filters")
        detached: true

        Filters {
            sheet: detachedSheet
        }
    }

    SideSheet {
        id: startSheet

        headline: qsTr("Filters")
        sheetEdge: SideSheet.StartEdge

        Filters {
            sheet: startSheet
        }
    }

    SideSheet {
        id: modalSheet

        headline: qsTr("Filters")
        modal: true
        showBackButton: true
        actions: [
            FilledButton {
                text: qsTr("Apply")
                onClicked: modalSheet.close()
            },
            OutlinedButton {
                text: qsTr("Cancel")
                onClicked: modalSheet.close()
            }
        ]
        onBackClicked: modalSheet.close()

        Filters {
            sheet: modalSheet
        }
    }

    SideSheet {
        id: detachedModalSheet

        headline: qsTr("Filters")
        modal: true
        detached: true

        Filters {
            sheet: detachedModalSheet
        }
    }
}
