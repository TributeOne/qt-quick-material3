// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>

#include <memory>

// A tap or a click on a control leaves the focus where it is, as in the source: a text field
// keeps it, and the on-screen keyboard stays. The keyboard still reaches every control. What a
// text field does by itself when something else is pressed is in tst_pressoutside.cpp and is
// turned off here.
//
// The default of Qt's buttons and sliders differs by platform: Qt::TabFocus on macOS,
// Qt::StrongFocus, which a tap gives the focus, everywhere else (Qt 6.11.3:
// qquickabstractbutton.cpp:101-105, qquickslider.cpp:260-264). So pressing a control shows a
// missing focusPolicy on the other platforms only, and everyControlSaysIt() asks the files.
class tst_Focus : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void everyControlSaysIt_data();
    void everyControlSaysIt();
    void aPressLeavesTheFocus_data();
    void aPressLeavesTheFocus();
    void theKeyboardReachesIt_data();
    void theKeyboardReachesIt();

private:
    void controls();
    // a text field above the control `code`, in the window
    void load(const QByteArray &code);

    QQuickView m_view;
    QPointingDevice *m_touch = nullptr;
    std::unique_ptr<QQuickItem> m_root;
    QQuickItem *m_field = nullptr;
    QQuickItem *m_button = nullptr;
};

static const QString moduleFiles = QStringLiteral(":/qt/qml/Material3");

void tst_Focus::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    m_view.resize(360, 320);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_Focus::everyControlSaysIt_data()
{
    QTest::addColumn<QString>("text");

    // the templates that take a press and bring a focus policy of their own
    static const QRegularExpression pressed(
            QStringLiteral("^T\\.(\\w*Button|\\w*Delegate|MenuItem|CheckBox|Switch|Slider|RangeSlider|Dial) \\{"),
            QRegularExpression::MultilineOption);
    int found = 0;
    QDirIterator files(moduleFiles, { QStringLiteral("*.qml") }, QDir::Files,
                       QDirIterator::Subdirectories);
    while (files.hasNext()) {
        QFile file(files.next());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(file.readAll());
        if (!pressed.match(text).hasMatch())
            continue;
        QTest::newRow(qPrintable(files.fileName())) << text;
        ++found;
    }
    // the files are there, and the expression still fits them
    QVERIFY2(found >= 12, qPrintable(QString::number(found)));
}

void tst_Focus::everyControlSaysIt()
{
    QFETCH(QString, text);
    static const QRegularExpression policy(QStringLiteral("^    focusPolicy: .*Qt\\.TabFocus\\b"),
                                           QRegularExpression::MultilineOption);
    // An option of an Autocomplete is the one that must never have the focus, not with the Tab
    // key either: the field keeps it while the list is open (ExcludeFocus, flutter:
    // widgets/autocomplete.dart:658)
    static const QRegularExpression none(QStringLiteral("^    focusPolicy: Qt\\.NoFocus$"),
                                         QRegularExpression::MultilineOption);
    const bool isOption = qstrcmp(QTest::currentDataTag(), "AutocompleteOption.qml") == 0;
    QVERIFY((isOption ? none : policy).match(text).hasMatch());
}

void tst_Focus::controls()
{
    QTest::addColumn<QByteArray>("code");

    QTest::newRow("FilledButton") << QByteArray("FilledButton { text: \"Label\" }");
    QTest::newRow("TextButton") << QByteArray("TextButton { text: \"Label\" }");
    QTest::newRow("OutlinedButton") << QByteArray("OutlinedButton { text: \"Label\" }");
    QTest::newRow("ElevatedButton") << QByteArray("ElevatedButton { text: \"Label\" }");
    QTest::newRow("IconButton") << QByteArray("IconButton { text: \"Label\" }");
    QTest::newRow("FloatingActionButton") << QByteArray("FloatingActionButton { text: \"Label\" }");
    QTest::newRow("BackButton") << QByteArray("BackButton {}");
    QTest::newRow("CloseButton") << QByteArray("CloseButton {}");
    QTest::newRow("CheckBox") << QByteArray("CheckBox {}");
    QTest::newRow("RadioButton") << QByteArray("RadioButton {}");
    QTest::newRow("Switch") << QByteArray("Switch {}");
    QTest::newRow("SegmentedButton")
            << QByteArray("SegmentedButton { selected: [1]; ButtonSegment { label: \"Day\" } "
                          "ButtonSegment { label: \"Week\" } }");
    QTest::newRow("TabButton")
            << QByteArray("TabBar { width: 320; TabButton { text: \"One\" } "
                          "TabButton { text: \"Two\" } }");
    QTest::newRow("MenuItem") << QByteArray("MenuItem { text: \"Label\" }");
    QTest::newRow("ActionChip") << QByteArray("ActionChip { text: \"Label\" }");
    QTest::newRow("ChoiceChip") << QByteArray("ChoiceChip { text: \"Label\" }");
    QTest::newRow("InputChip") << QByteArray("InputChip { text: \"Label\" }");
    QTest::newRow("ItemDelegate") << QByteArray("ItemDelegate { width: 320; text: \"Label\" }");
    QTest::newRow("ListTile") << QByteArray("ListTile { width: 320; title: \"Label\" }");
    QTest::newRow("CheckboxListTile")
            << QByteArray("CheckboxListTile { width: 320; title: \"Label\" }");
    QTest::newRow("RadioListTile")
            << QByteArray("RadioListTile { width: 320; title: \"Label\" }");
    QTest::newRow("SwitchListTile") << QByteArray("SwitchListTile { width: 320; title: \"Label\" }");
    QTest::newRow("ExpansionTile") << QByteArray("ExpansionTile { width: 320; title: \"Label\" }");
    QTest::newRow("ExpansionPanel, the arrow")
            << QByteArray("ExpansionPanelList { width: 320; ExpansionPanel {"
                          " header: Text { text: \"Label\" } body: Text { text: \"Body\" } } }");
    QTest::newRow("ExpansionPanel, the header")
            << QByteArray("ExpansionPanelList { width: 320; ExpansionPanel { canTapOnHeader: true;"
                          " header: Text { text: \"Label\" } body: Text { text: \"Body\" } } }");
    QTest::newRow("Stepper") << QByteArray("Stepper { width: 320; Step { title: \"Label\" } }");
    QTest::newRow("DataColumn, a heading that sorts")
            << QByteArray("DataTable { width: 320; DataColumn { label: \"Label\"; sortable: true } }");
    QTest::newRow("DataRow, one that can be selected")
            << QByteArray("DataTable { width: 320; DataColumn { label: \"Label\" }"
                          " DataRow { selectable: true; DataCell { text: \"Text\" } } }");
    QTest::newRow("CalendarDatePicker, the title")
            << QByteArray("CalendarDatePicker { width: 320; firstDate: new Date(2016, 0, 1);"
                          " lastDate: new Date(2016, 11, 31) }");
    QTest::newRow("YearPicker, a year")
            << QByteArray("YearPicker { width: 320; height: 200; firstDate: new Date(2001, 0, 1);"
                          " lastDate: new Date(2030, 11, 31); selectedDate: new Date(2001, 0, 1) }");
    QTest::newRow("TimePicker, the hour")
            << QByteArray("TimePicker { width: 310; height: 300; landscape: false;"
                          " initialTime: ({ hour: 7, minute: 15 }) }");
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

void tst_Focus::load(const QByteArray &code)
{
    m_root.reset();
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Column { width: 320; spacing: 20\n"
                      "TextField { width: 280; labelText: \"Name\"; releaseFocusOnPressOutside: false }\n"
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
}

void tst_Focus::aPressLeavesTheFocus_data()
{
    controls();
}

void tst_Focus::aPressLeavesTheFocus()
{
    QFETCH(QByteArray, code);
    load(code);
    if (QTest::currentTestFailed())
        return;
    m_field->forceActiveFocus();
    QVERIFY(m_field->hasActiveFocus());
    QSignalSpy clicked(m_button, SIGNAL(clicked()));
    QVERIFY(clicked.isValid());
    const QPoint at = m_button->mapToScene(QPointF(m_button->width() / 2, m_button->height() / 2))
                              .toPoint();

    // Qt gives the focus at the press or at the release, as the platform says
    // (QStyleHints::setFocusOnTouchRelease)
    QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    QVERIFY(m_field->hasActiveFocus());
    QTest::touchEvent(&m_view, m_touch).release(0, at, &m_view);
    QCOMPARE(clicked.count(), 1);
    QVERIFY(m_field->hasActiveFocus());

    QTest::mousePress(&m_view, Qt::LeftButton, {}, at);
    QVERIFY(m_field->hasActiveFocus());
    QTest::mouseRelease(&m_view, Qt::LeftButton, {}, at);
    QCOMPARE(clicked.count(), 2);
    QVERIFY(m_field->hasActiveFocus());
}

void tst_Focus::theKeyboardReachesIt_data()
{
    controls();
}

void tst_Focus::theKeyboardReachesIt()
{
    QFETCH(QByteArray, code);
    load(code);
    if (QTest::currentTestFailed())
        return;

    // macOS without full keyboard access lets Tab reach text fields and lists only
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);

    m_field->forceActiveFocus();
    QVERIFY(m_field->hasActiveFocus());
    QTest::keyClick(&m_view, Qt::Key_Tab);
    QVERIFY(m_button->hasActiveFocus());
    QVERIFY(m_button->property("visualFocus").toBool());

    QSignalSpy clicked(m_button, SIGNAL(clicked()));
    QTest::keyClick(&m_view, Qt::Key_Space);
    QCOMPARE(clicked.count(), 1);
    QTest::keyClick(&m_view, Qt::Key_Return);
    QCOMPARE(clicked.count(), 2);
    // and the focus still shows
    QVERIFY(m_button->property("visualFocus").toBool());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_Focus test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_focus.moc"
