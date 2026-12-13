// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// The color scheme in effect: one swatch per role with its name and value. The seed color
// chosen here holds for this page; the brightness comes from the window.
Item {
    id: root

    // The roles of Theme.colorScheme with the role their text is drawn in: the "on" color
    // where the scheme has one, otherwise a role that is readable on it. shadow and scrim
    // are black in every scheme and have no counterpart.
    readonly property list<var> roles: [
        {
            name: "primary",
            text: "onPrimary"
        },
        {
            name: "onPrimary",
            text: "primary"
        },
        {
            name: "primaryContainer",
            text: "onPrimaryContainer"
        },
        {
            name: "onPrimaryContainer",
            text: "primaryContainer"
        },
        {
            name: "primaryFixed",
            text: "onPrimaryFixed"
        },
        {
            name: "primaryFixedDim",
            text: "onPrimaryFixedVariant"
        },
        {
            name: "onPrimaryFixed",
            text: "primaryFixed"
        },
        {
            name: "onPrimaryFixedVariant",
            text: "primaryFixedDim"
        },
        {
            name: "secondary",
            text: "onSecondary"
        },
        {
            name: "onSecondary",
            text: "secondary"
        },
        {
            name: "secondaryContainer",
            text: "onSecondaryContainer"
        },
        {
            name: "onSecondaryContainer",
            text: "secondaryContainer"
        },
        {
            name: "secondaryFixed",
            text: "onSecondaryFixed"
        },
        {
            name: "secondaryFixedDim",
            text: "onSecondaryFixedVariant"
        },
        {
            name: "onSecondaryFixed",
            text: "secondaryFixed"
        },
        {
            name: "onSecondaryFixedVariant",
            text: "secondaryFixedDim"
        },
        {
            name: "tertiary",
            text: "onTertiary"
        },
        {
            name: "onTertiary",
            text: "tertiary"
        },
        {
            name: "tertiaryContainer",
            text: "onTertiaryContainer"
        },
        {
            name: "onTertiaryContainer",
            text: "tertiaryContainer"
        },
        {
            name: "tertiaryFixed",
            text: "onTertiaryFixed"
        },
        {
            name: "tertiaryFixedDim",
            text: "onTertiaryFixedVariant"
        },
        {
            name: "onTertiaryFixed",
            text: "tertiaryFixed"
        },
        {
            name: "onTertiaryFixedVariant",
            text: "tertiaryFixedDim"
        },
        {
            name: "error",
            text: "onError"
        },
        {
            name: "onError",
            text: "error"
        },
        {
            name: "errorContainer",
            text: "onErrorContainer"
        },
        {
            name: "onErrorContainer",
            text: "errorContainer"
        },
        {
            name: "surface",
            text: "onSurface"
        },
        {
            name: "onSurface",
            text: "surface"
        },
        {
            name: "surfaceDim",
            text: "onSurface"
        },
        {
            name: "surfaceBright",
            text: "onSurface"
        },
        {
            name: "surfaceContainerLowest",
            text: "onSurface"
        },
        {
            name: "surfaceContainerLow",
            text: "onSurface"
        },
        {
            name: "surfaceContainer",
            text: "onSurface"
        },
        {
            name: "surfaceContainerHigh",
            text: "onSurface"
        },
        {
            name: "surfaceContainerHighest",
            text: "onSurface"
        },
        {
            name: "onSurfaceVariant",
            text: "surface"
        },
        {
            name: "outline",
            text: "surface"
        },
        {
            name: "outlineVariant",
            text: "onSurface"
        },
        {
            name: "shadow",
            text: ""
        },
        {
            name: "scrim",
            text: ""
        },
        {
            name: "inverseSurface",
            text: "onInverseSurface"
        },
        {
            name: "onInverseSurface",
            text: "inverseSurface"
        },
        {
            name: "inversePrimary",
            text: "inverseSurface"
        },
        {
            name: "surfaceTint",
            text: "onPrimary"
        }
    ]
    // the first entry clears the seed: the baseline scheme
    readonly property list<string> seeds: ["", "#6750a4", "#4285f4", "#eb0057", "#00ab46", "#8b4513"]

    function roleColor(name: string): color {
        return root.Theme.colorScheme[name];
    }

    function selectSeed(index: int) {
        if (index === 0)
            root.Theme.colorSchemeSeed = undefined;
        else
            root.Theme.colorSchemeSeed = root.seeds[index];
    }

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                PageText {
                    text: qsTr("Seed color")
                }

                ChoiceBox {
                    objectName: "seedBox"
                    Layout.fillWidth: true
                    model: root.seeds.map(seed => seed === "" ? qsTr("None (baseline scheme)") : seed)
                    onActivated: index => root.selectSeed(index)
                }
            }

            PageText {
                objectName: "brightnessValue"
                text: root.Theme.colorScheme.brightness === Theme.Dark ? qsTr("brightness: Dark") : qsTr("brightness: Light")
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 8

                Repeater {
                    model: root.roles

                    Rectangle {
                        id: swatch

                        required property var modelData
                        readonly property string role: modelData.name
                        readonly property string textRole: modelData.text

                        objectName: role + "Swatch"
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 56
                        color: root.roleColor(role)
                        border.width: 1
                        border.color: root.Theme.colorScheme.outlineVariant

                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            color: swatch.textRole !== "" ? root.roleColor(swatch.textRole) : "white"
                            font.pixelSize: 12
                            text: swatch.role + "\n" + swatch.color
                            elide: Text.ElideRight
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }
    }
}
