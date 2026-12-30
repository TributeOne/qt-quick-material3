// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>

// A control that goes while something of it moves. An object that is deleted is no object of
// QML any more before its children go, and one that a Loader, a view or destroy() lets go
// stays for a while, in which the clocks tick. What moves it may outlive it that long, and
// may be made in the context of a singleton (ButtonParts, MenuParts, SpringParts), which
// stays: nothing of it may call a function of the control then, which is gone. Any warning
// fails the test.
class tst_GoneOnTheWay : public QObject
{
    Q_OBJECT

private slots:
    void goes_data();
    void goes();
};

// The first item below another one with a name, by the tree of the items: what a view makes
// is no child object of the view
static QQuickItem *childItem(QQuickItem *parent, const QString &name)
{
    const QList<QQuickItem *> children = parent->childItems();
    for (QQuickItem *child : children) {
        if (child->objectName() == name)
            return child;
        if (QQuickItem *found = childItem(child, name))
            return found;
    }
    return nullptr;
}

void tst_GoneOnTheWay::goes_data()
{
    // scene.on changes what moves the part
    struct Part
    {
        const char *name;
        const char *qml;
    };
    static constexpr Part parts[] = {
        { "pressed button",
          "FilledButton { Layout.fillWidth: true; Layout.fillHeight: true\n"
          "text: \"Save\"; down: scene.on }" },
        { "toggle button",
          "OutlinedButton { text: \"Save\"; checkable: true; checked: scene.on }" },
        { "icon button with an animated icon",
          "IconButton { variant: IconButton.Filled; checkable: true; checked: scene.on\n"
          "animatedIcon: AnimatedIcon { icon: AnimatedIcons.PlayPause\n"
          "progress: scene.on ? 1 : 0; Behavior on progress { NumberAnimation {} } } }" },
        { "elevated button that is disabled",
          "ElevatedButton { text: \"Save\"; enabled: !scene.on }" },
        { "button group",
          "MaterialButtonGroup { FilledButton { text: \"One\"; down: scene.on }\n"
          "FilledButton { text: \"Two\" } }" },
        { "connected button group",
          "MaterialButtonGroup { connected: true\n"
          "FilledButton { text: \"One\"; checkable: true; checked: scene.on }\n"
          "FilledButton { text: \"Two\"; checkable: true; checked: !scene.on } }" },
        { "button group that connects",
          "MaterialButtonGroup { connected: scene.on; FilledButton { text: \"One\" }\n"
          "FilledButton { text: \"Two\"; down: scene.on } }" },
        { "split button",
          "SplitButton { text: \"Send\"; iconName: \"send\"; checkable: true\n"
          "trailingIconName: \"keyboard_arrow_down\"; trailingText: \"More\"\n"
          "checked: scene.on }" },
        { "segmented button, a check comes",
          "SegmentedButton { selected: scene.on ? [1] : [0]\n"
          "ButtonSegment { label: \"Day\" } ButtonSegment { label: \"Week\" } }" },
        { "segmented button, a check replaces an icon",
          "SegmentedButton { selected: scene.on ? [1] : [0]\n"
          "ButtonSegment { label: \"Day\"; iconName: \"add\" }\n"
          "ButtonSegment { label: \"Week\"; iconName: \"close\" } }" },
        { "floating action button menu",
          "FloatingActionButtonMenu { expanded: scene.on\n"
          "button: ToggleFloatingActionButton { icon.name: \"add\"; checkedIconName: \"close\"\n"
          "text: \"Menu\"; checked: scene.on }\n"
          "FloatingActionButtonMenuItem { text: \"Reply\"; icon.name: \"reply\" }\n"
          "FloatingActionButtonMenuItem { text: \"Forward\"; icon.name: \"forward\" } }" },
        { "floating toolbar",
          "HorizontalFloatingToolbar { expanded: scene.on\n"
          "leadingContent: IconButton { icon.name: \"add\"; tooltip: \"Add\" }\n"
          "IconButton { icon.name: \"close\"; tooltip: \"Close\"; down: scene.on } }" },
        { "menu that opens",
          "Item { Connections { target: scene; function onOnChanged() { menu.open() } }\n"
          "Menu { id: menu\n"
          "MenuItem { text: \"One\"; checkable: true; checked: true }\n"
          "MenuItem { text: \"Two\" } } }" },
        { "menu whose choice changes",
          "Item { Menu { visible: true\n"
          "MenuItem { text: \"One\"; checkable: true; checked: scene.on }\n"
          "MenuItem { text: \"Two\"; checkable: true; checked: !scene.on } } }" },
        { "menu item outside of a menu",
          "MenuItem { Layout.preferredWidth: 200; Layout.preferredHeight: 48\n"
          "text: \"One\"; checkable: true; checked: scene.on }" },
        // What an entry shows asks the functions of MenuParts and none of the entry's own, which
        // may be gone before what is shown is
        { "anchor whose menu opens",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { anchor.open() } }\n"
          "MenuAnchor { id: anchor; width: 80; height: 40; menu: Menu {\n"
          "MenuItem { action: T.Action { text: \"&One\"; shortcut: \"Ctrl+O\" }\n"
          "trailingIcon: \"add\" }\n"
          "MenuItem { text: \"Two\"; checkable: true; checked: scene.on }\n"
          "MenuItem { text: \"Three\"; checkable: true; checked: !scene.on\n"
          "T.ButtonGroup.group: T.ButtonGroup {} }\n"
          "Menu { title: \"Sub\"; MenuItem { text: \"Four\" } } } } }" },
        { "anchor whose menu opens, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { anchor.open() } }\n"
          "MenuAnchor { id: anchor; width: 80; height: 40; menu: Menu {\n"
          "MenuItem { action: T.Action { text: \"&One\"; shortcut: \"Ctrl+O\" }\n"
          "trailingIcon: \"add\" }\n"
          "MenuItem { text: \"Two\"; checkable: true; checked: scene.on }\n"
          "MenuItem { text: \"Three\"; checkable: true; checked: !scene.on\n"
          "T.ButtonGroup.group: T.ButtonGroup {} }\n"
          "Menu { title: \"Sub\"; MenuItem { text: \"Four\" } } } } }" },
        { "submenu that opens",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { menu.currentIndex = 1 } }\n"
          "Menu { id: menu; visible: true\n"
          "MenuItem { text: \"One\" }\n"
          "Menu { title: \"Sub\"; MenuItem { text: \"Two\" } } } }" },
        { "submenu that opens, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { menu.currentIndex = 1 } }\n"
          "Menu { id: menu; visible: true\n"
          "MenuItem { text: \"One\" }\n"
          "Menu { title: \"Sub\"; MenuItem { text: \"Two\" } } } }" },
        // Entries that are no child objects of the menu live on while it takes them out
        { "anchor whose menu has a Repeater",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { anchor.open() } }\n"
          "MenuAnchor { id: anchor; width: 80; height: 40; menu: Menu {\n"
          "Repeater { model: 3; MenuItem { text: \"One\" } } } } }" },
        { "popup menu with a Repeater",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { menu.open() } }\n"
          "Menu { id: menu; Repeater { model: 3; MenuItem { text: \"One\" } } } }" },
        { "popup menu with entries added to it",
          "Item {\n"
          "Component { id: entry; MenuItem { text: \"One\" } }\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "for (let i = 0; i < 3; ++i) menu.addItem(entry.createObject(null))\n"
          "menu.open() } }\n"
          "Menu { id: menu } }" },
        { "popup menu with separators from a Repeater",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { menu.open() } }\n"
          "Menu { id: menu; MenuItem { text: \"One\" }\n"
          "Repeater { model: 3; MenuSeparator {} } } }" },
        { "popup menu in a Loader with a delegate outside of it",
          "Item {\n"
          "Component { id: entry; MenuItem { text: \"One\" } }\n"
          "Loader { active: !scene.on; sourceComponent: Item { Menu { visible: true\n"
          "Repeater { model: 3; delegate: entry } } } } }" },
        { "anchor whose menu has a Repeater, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { anchor.open() } }\n"
          "MenuAnchor { id: anchor; width: 80; height: 40; menu: Menu {\n"
          "Repeater { model: 3; MenuItem { text: \"One\" } } } } }" },
        { "popup menu with a Repeater, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { menu.open() } }\n"
          "Menu { id: menu; Repeater { model: 3; MenuItem { text: \"One\" } } } }" },
        { "popup menu with entries added to it, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Component { id: entry; MenuItem { text: \"One\" } }\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "for (let i = 0; i < 3; ++i) menu.addItem(entry.createObject(null))\n"
          "menu.open() } }\n"
          "Menu { id: menu } }" },
        { "popup menu with separators from a Repeater, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { menu.open() } }\n"
          "Menu { id: menu; MenuItem { text: \"One\" }\n"
          "Repeater { model: 3; MenuSeparator {} } } }" },
        { "popup menu in a Loader with a delegate outside of it, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Component { id: entry; MenuItem { text: \"One\" } }\n"
          "Loader { active: !scene.on; sourceComponent: Item { Menu { visible: true\n"
          "Repeater { model: 3; delegate: entry } } } } }" },
        { "menu bar with items added to it",
          "Item {\n"
          "Component { id: entry; MenuBarItem {} }\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "for (let i = 0; i < 2; ++i) { const item = entry.createObject(null)\n"
          "item.menu = files; bar.addItem(item) } } }\n"
          "MenuBar { id: bar }\n"
          "Menu { id: files; title: \"File\" } }" },
        { "popup menu button whose menu opens",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { button.showButtonMenu() } }\n"
          "PopupMenuButton { id: button; MenuItem { text: \"One\" } MenuItem { text: \"Two\" } } }" },
        { "menu bar whose menu opens",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { bar.itemAt(0).triggered() } }\n"
          "MenuBar { id: bar\n"
          "Menu { title: \"&File\"; MenuItem { text: \"One\" }\n"
          "Menu { title: \"Sub\"; MenuItem { text: \"Two\" } } }\n"
          "Menu { title: \"&View\"; MenuItem { text: \"Three\" } } } }" },
        { "menu bar whose menu opens, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { bar.itemAt(0).triggered() } }\n"
          "MenuBar { id: bar\n"
          "Menu { title: \"&File\"; MenuItem { text: \"One\" }\n"
          "Menu { title: \"Sub\"; MenuItem { text: \"Two\" } } }\n"
          "Menu { title: \"&View\"; MenuItem { text: \"Three\" } } } }" },
        // The scroll bar of a menu that scrolls, while it comes
        { "anchor whose long menu opens, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() { anchor.open() } }\n"
          "MenuAnchor { id: anchor; width: 80; height: 40; menu: Menu {\n"
          "Repeater { model: 12; MenuItem { text: \"One\" } } } } }" },
        { "popup menu that is scrolled, Material 3",
          "Item { Theme.styleVariant: Theme.Material3; Theme.platform: Theme.MacOS\n"
          "Connections { target: scene; function onOnChanged() { menu.contentItem.contentY = 20 } }\n"
          "Menu { id: menu; visible: true\n"
          "Repeater { model: 12; MenuItem { text: \"One\" } } } }" },
        { "menu bar that is scrolled",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() { bar.contentItem.contentX += 20 } }\n"
          "MenuBar { id: bar; width: 80\n"
          "Menu { title: \"File\"; MenuItem { text: \"One\" } }\n"
          "Menu { title: \"View\"; MenuItem { text: \"Two\" } } } }" },
        { "navigation bar",
          "NavigationBar { Layout.fillWidth: true; currentIndex: scene.on ? 1 : 0\n"
          "NavigationDestination { text: \"One\"; icon.name: \"add\" }\n"
          "NavigationDestination { text: \"Two\"; icon.name: \"close\" } }" },
        { "switch", "Switch { checked: scene.on }" },
        { "expansion panel",
          "ExpansionPanelList { Layout.fillWidth: true\n"
          "ExpansionPanel { expanded: scene.on; header: Text { text: \"One\" }\n"
          "body: Item { implicitHeight: 100 } }\n"
          "ExpansionPanel { expanded: !scene.on; header: Text { text: \"Two\" }\n"
          "body: Item { implicitHeight: 60 } } }" },
        { "radio expansion panels, tapped",
          "ExpansionPanelList { id: panels; Layout.fillWidth: true; radio: true\n"
          "Connections { target: scene; function onOnChanged() { "
          "first.expandIconItem.clicked() } }\n"
          "ExpansionPanel { id: first; value: 1; header: Text { text: \"One\" }\n"
          "body: Item { implicitHeight: 100 } }\n"
          "ExpansionPanel { value: 2; header: Text { text: \"Two\" }\n"
          "body: Item { implicitHeight: 60 } } }" },
        { "stepper",
          "Stepper { Layout.fillWidth: true; currentStep: scene.on ? 1 : 0\n"
          "Step { title: \"One\"; content: Item { implicitHeight: 60 } }\n"
          "Step { title: \"Two\"; content: Item { implicitHeight: 90 } } }" },
        { "horizontal stepper",
          "Stepper { type: Stepper.Horizontal; Layout.fillWidth: true; Layout.fillHeight: true\n"
          "currentStep: scene.on ? 1 : 0\n"
          "Step { title: \"One\"; content: Item { implicitHeight: 60 } }\n"
          "Step { title: \"Two\"; state: scene.on ? Step.Error : Step.Indexed\n"
          "content: Item { implicitHeight: 90 } } }" },
        { "data table that is sorted",
          "DataTable { sortColumnIndex: scene.on ? 1 : 0; sortAscending: !scene.on\n"
          "DataColumn { label: \"A\"; sortable: true } DataColumn { label: \"B\"; sortable: true }\n"
          "DataRow { selectable: true; selected: scene.on\n"
          "DataCell { text: \"1\" } DataCell { text: \"2\" } } }" },
        { "paginated data table",
          "PaginatedDataTable { Layout.fillWidth: true; rowCount: 8; rowsPerPage: 3\n"
          "firstRowIndex: scene.on ? 3 : 0; selectedRowCount: scene.on ? 1 : 0; header: \"Items\"\n"
          "availableRowsPerPage: [3, 6]\n"
          "delegate: DataRow { required property int index; DataCell { text: \"Row \" + index } }\n"
          "DataColumn { label: \"A\" } }" },
        { "paginated data table, a row waits",
          "PaginatedDataTable { Layout.fillWidth: true; rowCount: 8; rowsPerPage: 3\n"
          "firstRowIndex: scene.on ? 3 : 0; rowAvailable: index => index < 3\n"
          "availableRowsPerPage: [3, 6]\n"
          "delegate: DataRow { required property int index; DataCell { text: \"Row \" + index } }\n"
          "DataColumn { label: \"A\" } }" },
        { "autocomplete that opens",
          "Autocomplete { id: auto; Layout.fillWidth: true\n"
          "optionsBuilder: text => text === \"\" ? [] : [\"One\", \"Two\"]\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "auto.fieldItem.forceActiveFocus(); auto.fieldItem.text = \"o\" } } }" },
        { "dropdown menu that opens",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "colors.open() } }\n"
          "DropdownMenu { id: colors; labelText: \"Number\"\n"
          "DropdownMenuEntry { value: 1; label: \"One\" }\n"
          "DropdownMenuEntry { value: 2; label: \"Two\"; leadingIcon: \"add\" } } }" },
        { "dropdown menu that opens, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "colors.open() } }\n"
          "DropdownMenu { id: colors; labelText: \"Number\"\n"
          "DropdownMenuEntry { value: 1; label: \"One\" }\n"
          "DropdownMenuEntry { value: 2; label: \"Two\"; leadingIcon: \"add\" } } }" },
        { "dropdown menu that filters",
          "Item {\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "colors.fieldItem.insert(0, \"t\") } }\n"
          "DropdownMenu { id: colors; enableFilter: true; Component.onCompleted: open()\n"
          "DropdownMenuEntry { value: 1; label: \"One\" }\n"
          "DropdownMenuEntry { value: 2; label: \"Two\"; leadingIcon: \"add\" } } }" },
        { "dropdown menu that filters, Material 3",
          "Item { Theme.styleVariant: Theme.Material3\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "colors.fieldItem.insert(0, \"t\") } }\n"
          "DropdownMenu { id: colors; enableFilter: true; Component.onCompleted: open()\n"
          "DropdownMenuEntry { value: 1; label: \"One\" }\n"
          "DropdownMenuEntry { value: 2; label: \"Two\"; leadingIcon: \"add\" } } }" },
        { "calendar that turns",
          "CalendarDatePicker { id: dates; Layout.fillWidth: true\n"
          "firstDate: new Date(2016, 0, 1); lastDate: new Date(2017, 11, 31)\n"
          "initialDate: new Date(2016, 5, 15)\n"
          "Connections { target: scene; function onOnChanged() { dates.nextButton.clicked() } } }" },
        { "calendar that shows the years",
          "CalendarDatePicker { id: dates; Layout.fillWidth: true\n"
          "firstDate: new Date(2016, 0, 1); lastDate: new Date(2017, 11, 31)\n"
          "initialDate: new Date(2016, 5, 15)\n"
          "Connections { target: scene; function onOnChanged() { dates.modeButton.clicked() } } }" },
        { "date picker dialog that switches to the field",
          "Item { DatePickerDialog { id: dates; visible: true\n"
          "firstDate: new Date(2016, 0, 1); lastDate: new Date(2017, 11, 31)\n"
          "initialDate: new Date(2016, 5, 15) }\n"
          "Connections { target: scene\n"
          "function onOnChanged() { dates.modeButton.clicked() } } }" },
        { "date picker dialog that switches to the calendar",
          "Item { DatePickerDialog { id: dates; visible: true\n"
          "initialEntryMode: DatePickerDialog.Input\n"
          "firstDate: new Date(2016, 0, 1); lastDate: new Date(2017, 11, 31)\n"
          "initialDate: new Date(2016, 5, 15) }\n"
          "Connections { target: scene\n"
          "function onOnChanged() { dates.modeButton.clicked() } } }" },
        { "date picker dialog that switches by springs",
          "Item { DatePickerDialog { id: dates; visible: true\n"
          "Theme.styleVariant: Theme.Material3Expressive\n"
          "firstDate: new Date(2016, 0, 1); lastDate: new Date(2017, 11, 31)\n"
          "initialDate: new Date(2016, 5, 15) }\n"
          "Connections { target: scene\n"
          "function onOnChanged() { dates.modeButton.clicked() } } }" },
        { "reorderable list, held",
          "ReorderableListView { id: songs; Layout.fillWidth: true; Layout.fillHeight: true\n"
          "model: 12; delegate: Rectangle { width: 300; height: 50 }\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "songs.reorderArea.dragBy(1, Qt.point(0, 260)) } } }" },
        { "reorderable list, let go",
          "ReorderableListView { id: songs; Layout.fillWidth: true; Layout.fillHeight: true\n"
          "model: 12; delegate: Rectangle { width: 300; height: 50 }\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "songs.reorderArea.dragBy(1, Qt.point(0, 60)); songs.reorderArea.letGo() } } }" },
        { "time picker that goes on to the minutes",
          "TimePicker { id: time; Layout.fillWidth: true; Layout.fillHeight: true\n"
          "locale: Qt.locale(\"en_US\"); initialTime: ({ hour: 7, minute: 15 })\n"
          "Connections { target: scene; function onOnChanged() {\n"
          "time.dialItem.tap(time.dialItem.numberPlace(2)) } } }" },
        { "time picker with 24 hours that turns to the hour",
          "TimePicker { id: time; Layout.fillWidth: true; Layout.fillHeight: true\n"
          "alwaysUse24HourFormat: true; initialTime: ({ hour: 19, minute: 15 })\n"
          "Component.onCompleted: minuteItem.click()\n"
          "Connections { target: scene; function onOnChanged() { time.hourItem.click() } } }" },
        { "search bar whose hint comes",
          "SearchBar { placeholderText: \"Search\"; text: scene.on ? \"\" : \"One\" }" },
        { "search view that opens",
          "SearchAnchor { id: anchor; viewHintText: \"Search\"; suggestions: [\"One\"]\n"
          "delegate: Item { implicitHeight: 48 }\n"
          "readonly property Connections opens: Connections { target: scene\n"
          "function onOnChanged() { anchor.openView() } } }" },
        { "search view that closes",
          "SearchAnchor { id: anchor; viewHintText: \"Search\"; suggestions: [\"One\"]\n"
          "delegate: Item { implicitHeight: 48 }\n"
          "Component.onCompleted: anchor.openView()\n"
          "readonly property Connections closes: Connections { target: scene\n"
          "function onOnChanged() { anchor.closeView() } } }" },
        { "text field whose label floats",
          "TextField { labelText: \"Name\"; text: scene.on ? \"One\" : \"\" }" },
        // The bar lies in the list, and gives it back its margin on the way out
        { "app bar whose list scrolls",
          "Item { Layout.fillWidth: true; Layout.fillHeight: true\n"
          "ListView { id: rows; anchors.fill: parent; model: 40\n"
          "delegate: Rectangle { width: 300; height: 50 } }\n"
          "SliverAppBar { variant: SliverAppBar.Large; title: \"Songs\"; scrollTarget: rows\n"
          "IconButton { icon.name: \"search\"; text: \"Search\" } }\n"
          "Connections { target: scene; function onOnChanged() { rows.contentY = 400 } } }" },
        { "app bar that snaps",
          "Item { Layout.fillWidth: true; Layout.fillHeight: true\n"
          "ListView { id: rows; anchors.fill: parent; model: 40\n"
          "delegate: Rectangle { width: 300; height: 50 } }\n"
          "SliverAppBar { id: bar; title: \"Songs\"; scrollTarget: rows\n"
          "floating: true; snap: true; expandedHeight: 160\n"
          "flexibleSpace: FlexibleSpaceBar { title: \"Songs\"; background: FlexibleSpaceBar {} } }\n"
          "Connections { target: scene; function onOnChanged() { rows.contentY = 400\n"
          "bar.scrolling = true; rows.contentY = 340; bar.scrolling = false } } }" },
    };
    static constexpr const char *ways[] = { "delete", "delete page", "destroy", "destroy page",
                                            "loader inactive", "loader", "list", "repeater" };
    QTest::addColumn<QByteArray>("part");
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<int>("moved");
    for (const Part &part : parts) {
        for (const char *way : ways) {
            for (const int moved : { 40, 5000 }) {
                QTest::addRow("%s, %s, after %d ms", part.name, way, moved)
                        << QByteArray(part.qml) << QByteArray(way) << moved;
            }
        }
    }
}

void tst_GoneOnTheWay::goes()
{
    QFETCH(QByteArray, part);
    QFETCH(QByteArray, way);
    QFETCH(int, moved);

    SteppedScene scene("import QtQuick.Layouts\n"
                       "import QtQuick.Templates as T\n"
                       "Item { id: scene; width: 400; height: 300\n"
                       "property bool on: false\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "Component { id: page; Item { objectName: \"page\"\n"
                       "  width: 400; height: 300\n"
                       "  ColumnLayout { anchors.fill: parent\n" + part + " } } }\n"
                       "Component { id: other; Item {} }\n"
                       "Loader { id: loader; anchors.fill: parent }\n"
                       "ListView { id: list; anchors.fill: parent; interactive: false\n"
                       "  delegate: page }\n"
                       "Repeater { id: repeater; model: 0; delegate: page }\n"
                       "function make(way) {\n"
                       "  if (way.startsWith(\"loader\")) loader.sourceComponent = page\n"
                       "  else if (way === \"repeater\") repeater.model = 1\n"
                       "  else if (way === \"list\") list.model = 1\n"
                       "  else page.createObject(scene) }\n"
                       "function go(way, item) {\n"
                       "  if (way === \"loader inactive\") loader.active = false\n"
                       "  else if (way === \"loader\") loader.sourceComponent = other\n"
                       "  else if (way === \"list\") list.model = 0\n"
                       "  else if (way === \"repeater\") repeater.model = 0\n"
                       "  else item.destroy() } }");
    QVERIFY(scene.isValid());
    const QVariant how = QString::fromLatin1(way);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "make", how));
    scene.step(16);
    scene.step(1000);
    QPointer<QQuickItem> page = childItem(scene.root(), QStringLiteral("page"));
    QVERIFY(page);
    // Not before: Qt warns of the machine's fonts with the first text
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
    scene.root()->setProperty("on", true);
    scene.step(0);
    scene.step(16);
    scene.step(moved - 16);
    scene.grab();

    // the control itself, the only child of the page's layout, or the page that holds it
    QPointer<QQuickItem> gone = page;
    if (way == "delete" || way == "destroy")
        gone = page->childItems().constFirst()->childItems().constFirst();
    if (way.startsWith("delete"))
        delete gone;
    else
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "go", how,
                                          QVariant::fromValue(gone.get())));
    // first the clocks alone, then with what Qt deletes later
    for (const int step : { 8, 8, 16, 1000 })
        scene.step(step);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(200);
    QTRY_VERIFY(!gone);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_GoneOnTheWay>(argc, argv);
}

#include "tst_goneontheway.moc"
