// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtTest/QTest>

#include "textfield/composedtext.h"

#include <memory>

// A word that is still being composed is not in a text field's text (Qt 6.11.3:
// qquicktextinput.cpp:114-121). A press on a control leaves the field the focus, whose loss
// had Qt put the word there (qquickdeliveryagent.cpp:458). So the control does it, before the
// app hears of the click.

using Material3::ComposedText;

// Stands in for the platform, whose QInputMethod::commit() does nothing here: it sends the
// word to the input at once, as iOS and Android do (Qt 6.11.3: qiostextresponder.mm:796-806,
// qandroidinputcontext.cpp:562-565, 1390-1421)
class Composer
{
public:
    static void compose(const QString &composed)
    {
        word = composed;
        QInputMethodEvent event(word, {});
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    }

    static void commit()
    {
        ++commits;
        if (word.isEmpty())
            return;
        QInputMethodEvent event;
        event.setCommitString(word);
        word.clear();
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    }

    static inline QString word;
    static inline int commits = 0;
};

// What an app that reads the field's text in a signal of the control finds there
class Reader : public QObject
{
    Q_OBJECT

public:
    explicit Reader(QQuickItem *field) : m_field(field) { }

    QStringList read;

public slots:
    void look() { read << m_field->property("text").toString(); }

private:
    QQuickItem *m_field;
};

class tst_ComposedText : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void isThereWhenClicked_data();
    void isThereWhenClicked();
    void staysWhenTheListScrolls_data();
    void staysWhenTheListScrolls();
    void onlyWithAFieldInFocus();

private:
    void load(const QByteArray &code);

    QQuickView m_view;
    QPointingDevice *m_touch = nullptr;
    std::unique_ptr<QQuickItem> m_root;
    QQuickItem *m_field = nullptr;
    QQuickItem *m_button = nullptr;
};

void tst_ComposedText::initTestCase()
{
    ComposedText::commitOnPlatform = Composer::commit;
    m_touch = QTest::createTouchDevice();
    m_view.resize(360, 320);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

static QQuickItem *buttonIn(QQuickItem *item)
{
    if (item->inherits("QQuickAbstractButton"))
        return item;
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *button = buttonIn(child))
            return button;
    }
    return nullptr;
}

// A text field with a word being composed, and the control `code` below it
void tst_ComposedText::load(const QByteArray &code)
{
    m_root.reset();
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Templates as T\nimport Material3\n"
                      "Column { width: 320; spacing: 20\n"
                      "TextField { width: 280; labelText: \"Name\"; releaseFocusOnPressOutside: false; text: \"one \" }\n"
                              + code + "\n}",
                      QUrl());
    m_root.reset(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(m_root, qPrintable(component.errorString()));
    m_root->setParentItem(m_view.contentItem());
    m_field = m_root->childItems().at(0);
    m_button = buttonIn(m_root->childItems().at(1));
    QVERIFY(m_button);
    // laid out: the control is below the field
    QTRY_VERIFY(m_button->mapToScene(QPointF()).y() > m_field->height());
    QTRY_VERIFY(m_button->width() > 0);

    m_field->forceActiveFocus();
    m_field->setProperty("cursorPosition", 4);
    QCOMPARE(QGuiApplication::focusObject(), m_field);
    Composer::compose(QStringLiteral("two"));
    QCOMPARE(m_field->property("text").toString(), QStringLiteral("one "));
    QCOMPARE(m_field->property("preeditText").toString(), QStringLiteral("two"));
}

void tst_ComposedText::isThereWhenClicked_data()
{
    QTest::addColumn<QByteArray>("code");
    QTest::addColumn<bool>("toggles");

    QTest::newRow("FilledButton") << QByteArray("FilledButton { text: \"Label\" }") << false;
    QTest::newRow("FilledButton, action")
            << QByteArray("FilledButton { action: T.Action { text: \"Label\" } }") << false;
    QTest::newRow("MenuItem, action")
            << QByteArray("MenuItem { action: T.Action { text: \"Label\" } }") << false;
    QTest::newRow("TextButton") << QByteArray("TextButton { text: \"Label\" }") << false;
    QTest::newRow("OutlinedButton") << QByteArray("OutlinedButton { text: \"Label\" }") << false;
    QTest::newRow("ElevatedButton") << QByteArray("ElevatedButton { text: \"Label\" }") << false;
    QTest::newRow("IconButton") << QByteArray("IconButton { text: \"Label\" }") << false;
    QTest::newRow("IconButton, checkable")
            << QByteArray("IconButton { text: \"Label\"; checkable: true }") << true;
    QTest::newRow("FloatingActionButton")
            << QByteArray("FloatingActionButton { text: \"Label\" }") << false;
    QTest::newRow("ActionChip") << QByteArray("ActionChip { text: \"Label\" }") << false;
    QTest::newRow("ChoiceChip") << QByteArray("ChoiceChip { text: \"Label\" }") << true;
    QTest::newRow("InputChip") << QByteArray("InputChip { text: \"Label\" }") << false;
    QTest::newRow("InputChip, checkable")
            << QByteArray("InputChip { text: \"Label\"; checkable: true }") << true;
    QTest::newRow("BackButton") << QByteArray("BackButton {}") << false;
    QTest::newRow("CheckBox") << QByteArray("CheckBox {}") << true;
    // a second click on a chosen radio button is no change
    QTest::newRow("RadioButton")
            << QByteArray("RadioButton { onToggled: Qt.callLater(() => checked = false) }") << true;
    QTest::newRow("RadioButton, the app's model chooses")
            << QByteArray("RadioButton { checkable: false; autoExclusive: false }") << false;
    QTest::newRow("Switch") << QByteArray("Switch {}") << true;
    QTest::newRow("SegmentedButton")
            << QByteArray("SegmentedButton { selected: [1]; ButtonSegment { label: \"Day\" } "
                          "ButtonSegment { label: \"Week\" } }")
            << false;
    // the tab that changes the choice, with toggled(), is in tabs/tst_tabbar.cpp
    QTest::newRow("TabButton")
            << QByteArray("TabBar { width: 320; TabButton { text: \"One\" } "
                          "TabButton { text: \"Two\" } }")
            << false;
    QTest::newRow("MenuItem") << QByteArray("MenuItem { text: \"Label\" }") << false;
    QTest::newRow("ItemDelegate")
            << QByteArray("ItemDelegate { width: 320; text: \"Label\" }") << false;
    QTest::newRow("ListTile") << QByteArray("ListTile { width: 320; title: \"Label\" }") << false;
    QTest::newRow("CheckboxListTile")
            << QByteArray("CheckboxListTile { width: 320; title: \"Label\" }") << true;
    QTest::newRow("RadioListTile")
            << QByteArray("RadioListTile { width: 320; title: \"Label\";"
                          " onToggled: Qt.callLater(() => checked = false) }")
            << true;
    QTest::newRow("RadioListTile, the app's model chooses")
            << QByteArray("RadioListTile { width: 320; title: \"Label\"; checkable: false;"
                          " autoExclusive: false }")
            << false;
    QTest::newRow("SwitchListTile")
            << QByteArray("SwitchListTile { width: 320; title: \"Label\" }") << true;
    QTest::newRow("ExpansionTile")
            << QByteArray("ExpansionTile { width: 320; title: \"Label\" }") << false;
    QTest::newRow("ExpansionPanel, the arrow")
            << QByteArray("ExpansionPanelList { width: 320; ExpansionPanel {"
                          " header: Text { text: \"Label\" } body: Text { text: \"Body\" } } }")
            << false;
    QTest::newRow("ExpansionPanel, the header")
            << QByteArray("ExpansionPanelList { width: 320; ExpansionPanel { canTapOnHeader: true;"
                          " header: Text { text: \"Label\" } body: Text { text: \"Body\" } } }")
            << false;
    QTest::newRow("Stepper")
            << QByteArray("Stepper { width: 320; Step { title: \"Label\" } }") << false;
    QTest::newRow("DataColumn, a heading that sorts")
            << QByteArray("DataTable { width: 320; DataColumn { label: \"Label\"; sortable: true } }")
            << false;
    QTest::newRow("DataRow, one that can be selected")
            << QByteArray("DataTable { width: 320; DataColumn { label: \"Label\" }"
                          " DataRow { selectable: true; DataCell { text: \"Text\" } } }")
            << false;
    QTest::newRow("CalendarDatePicker, the title")
            << QByteArray("CalendarDatePicker { width: 320; firstDate: new Date(2016, 0, 1);"
                          " lastDate: new Date(2016, 11, 31) }")
            << false;
    QTest::newRow("YearPicker, a year")
            << QByteArray("YearPicker { width: 320; height: 200; firstDate: new Date(2001, 0, 1);"
                          " lastDate: new Date(2030, 11, 31); selectedDate: new Date(2001, 0, 1) }")
            << false;
    QTest::newRow("TimePicker, the hour")
            << QByteArray("TimePicker { width: 310; height: 300; landscape: false;"
                          " initialTime: ({ hour: 7, minute: 15 }) }")
            << false;
    QTest::newRow("RowsPerPageButton, in a PaginatedDataTable")
            << QByteArray("RowsPerPageButton { value: 5; options: [5, 10] }") << false;
}

void tst_ComposedText::isThereWhenClicked()
{
    QFETCH(QByteArray, code);
    QFETCH(bool, toggles);
    load(code);
    if (QTest::currentTestFailed())
        return;
    Reader reader(m_field);
    QVERIFY(connect(m_button, SIGNAL(clicked()), &reader, SLOT(look())));
    if (toggles)
        QVERIFY(connect(m_button, SIGNAL(toggled()), &reader, SLOT(look())));
    // an action is triggered before clicked() (Qt 6.11.3: qquickabstractbutton.cpp:432-450)
    auto *action = m_button->property("action").value<QObject *>();
    if (action)
        QVERIFY(connect(action, SIGNAL(triggered(QObject*)), &reader, SLOT(look())));
    const QStringList whole(toggles || action ? 2 : 1, QStringLiteral("one two"));

    const QPoint at = m_button->mapToScene(QPointF(m_button->width() / 2, m_button->height() / 2))
                              .toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    QTest::touchEvent(&m_view, m_touch).release(0, at, &m_view);
    QCOMPARE(reader.read, whole);

    // a screen reader presses it without a pointer
    QCoreApplication::processEvents();
    m_field->setProperty("text", QStringLiteral("one "));
    m_field->forceActiveFocus();
    m_field->setProperty("cursorPosition", 4);
    Composer::compose(QStringLiteral("two"));
    reader.read.clear();
    QVERIFY(QMetaObject::invokeMethod(m_button, "click"));
    QCOMPARE(reader.read, whole);
}

void tst_ComposedText::staysWhenTheListScrolls_data()
{
    QTest::addColumn<QByteArray>("code");
    QTest::newRow("FilledButton") << QByteArray("FilledButton { text: \"Label\" }");
    QTest::newRow("ListTile") << QByteArray("ListTile { width: 320; title: \"Label\" }");
}

// A press that turns into a scroll does not end the composing: the user may be looking through
// what a search finds while typing
void tst_ComposedText::staysWhenTheListScrolls()
{
    QFETCH(QByteArray, code);
    load("Flickable { width: 320; height: 100; contentHeight: 1000\n" + code + "\n}");
    if (QTest::currentTestFailed())
        return;
    Composer::commits = 0;
    QPoint at = m_button->mapToScene(QPointF(m_button->width() / 2, m_button->height() / 2))
                        .toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    QVERIFY(m_button->property("pressed").toBool());
    for (int i = 0; i < 30 && m_button->property("pressed").toBool(); ++i) {
        // a Flickable asks the time between the events
        QTest::qWait(10);
        at.ry() -= 3;
        QTest::touchEvent(&m_view, m_touch).move(0, at, &m_view);
    }
    QVERIFY(m_root->childItems().at(1)->property("dragging").toBool());
    QVERIFY(!m_button->property("pressed").toBool());
    QTest::touchEvent(&m_view, m_touch).release(0, at, &m_view);
    QCOMPARE(Composer::commits, 0);
    QCOMPARE(m_field->property("preeditText").toString(), QStringLiteral("two"));
}

// The platform is not asked when no text field has the focus
void tst_ComposedText::onlyWithAFieldInFocus()
{
    load("FilledButton { text: \"Label\" }");
    if (QTest::currentTestFailed())
        return;
    Composer::commits = 0;
    QVERIFY(QMetaObject::invokeMethod(m_button, "click"));
    QCOMPARE(Composer::commits, 1);
    m_button->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(m_button->hasActiveFocus());
    QVERIFY(QMetaObject::invokeMethod(m_button, "click"));
    QCOMPARE(Composer::commits, 1);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ComposedText test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_composedtext.moc"
