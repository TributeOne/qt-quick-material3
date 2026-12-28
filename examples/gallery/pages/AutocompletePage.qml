// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// Autocomplete: the plain field, with the option that was selected in the line below it; options
// that are more than their text, found by the address too; options that come a moment later; and a
// list that opens to the side with more room.
Item {
    id: root

    readonly property var fruits: ["Apple", "Apricot", "Banana", "Blackberry", "Blueberry", "Cherry", "Fig", "Grape", "Kiwi", "Lemon", "Mango", "Orange", "Peach", "Pear", "Plum"]
    readonly property var people: [
        {
            name: "Alice",
            mail: "alice@example.com"
        },
        {
            name: "Bob",
            mail: "bob@example.com"
        },
        {
            name: "Charlie",
            mail: "charlie@example.org"
        }
    ]
    property string fruit

    function find(text: string): var {
        return root.fruits.filter(fruit => fruit.toLowerCase().includes(text.toLowerCase()));
    }

    // The options after a second, as a server would answer
    function ask(text: string): var {
        return new Promise(resolve => delay.createObject(root, {
                answer: () => resolve(root.find(text))
            }));
    }

    Component {
        id: delay

        Timer {
            id: timer

            property var answer

            interval: 1000
            running: true
            onTriggered: {
                timer.answer();
                timer.destroy();
            }
        }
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
            spacing: 8

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("A plain field")
            }

            Autocomplete {
                objectName: "plainAutocomplete"
                Layout.fillWidth: true
                optionsBuilder: text => text === "" ? [] : root.find(text)
                onSelected: option => root.fruit = option
            }

            PageText {
                objectName: "selectedFruit"
                text: qsTr("Selected: %1").arg(root.fruit)
            }

            SectionTitle {
                text: qsTr("Found by the name or the address")
            }

            Autocomplete {
                objectName: "peopleAutocomplete"
                Layout.fillWidth: true
                displayStringForOption: person => person.name
                optionsBuilder: text => root.people.filter(person => `${person.name} ${person.mail}`.toLowerCase().includes(text.toLowerCase()))

                fieldViewBuilder: TextField {
                    labelText: qsTr("Person")
                }
            }

            SectionTitle {
                text: qsTr("Options that come later")
            }

            Autocomplete {
                objectName: "laterAutocomplete"
                Layout.fillWidth: true
                optionsBuilder: text => root.ask(text)

                fieldViewBuilder: TextField {
                    labelText: qsTr("Fruit")
                }
            }

            SectionTitle {
                text: qsTr("Opens where there is more room")
            }

            Autocomplete {
                objectName: "roomAutocomplete"
                Layout.fillWidth: true
                optionsBuilder: text => root.find(text)
                optionsViewOpenDirection: Autocomplete.MostSpace

                fieldViewBuilder: TextField {
                    labelText: qsTr("Fruit")
                }
            }
        }
    }
}
