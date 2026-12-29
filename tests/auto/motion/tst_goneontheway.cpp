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
        { "navigation bar",
          "NavigationBar { Layout.fillWidth: true; currentIndex: scene.on ? 1 : 0\n"
          "NavigationDestination { text: \"One\"; icon.name: \"add\" }\n"
          "NavigationDestination { text: \"Two\"; icon.name: \"close\" } }" },
        { "switch", "Switch { checked: scene.on }" },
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
