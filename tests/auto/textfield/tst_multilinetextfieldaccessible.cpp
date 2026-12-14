// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// MultilineTextField as assistive technology sees it: one element, the item that has the focus,
// with the name, the description and the announcements of TextField (tst_textfieldaccessible.cpp)
// and the state of several lines; and SelectableText, a static text. A program of its own that switches accessibility on before
// anything is loaded.
class tst_MultilineTextFieldAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void element();
    void elementOnIos();
    void hint();
    void appValuesWin();
    void errorIsAnnounced();
    void selectableText();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

static QList<std::pair<QObject *, QString>> s_announcements;
static QList<QObject *> s_focused;
static QAccessible::UpdateHandler s_previousHandler = nullptr;

static void recordUpdate(QAccessibleEvent *event)
{
    if (event->type() == QAccessible::Announcement) {
        const auto *announcement = static_cast<QAccessibleAnnouncementEvent *>(event);
        s_announcements.append({ event->object(), announcement->message() });
    }
    if (event->type() == QAccessible::Focus)
        s_focused.append(event->object());
    if (s_previousHandler)
        s_previousHandler(event);
}

void tst_MultilineTextFieldAccessible::initTestCase()
{
    QAccessible::setActive(true);
    s_previousHandler = QAccessible::installUpdateHandler(recordUpdate);
    m_view.resize(320, 300);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_MultilineTextFieldAccessible::cleanupTestCase()
{
    QAccessible::installUpdateHandler(s_previousHandler);
}

void tst_MultilineTextFieldAccessible::init()
{
    s_announcements.clear();
    s_focused.clear();
}

std::unique_ptr<QQuickItem> tst_MultilineTextFieldAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

static void elements(QAccessibleInterface *interface, QList<QAccessibleInterface *> &found)
{
    for (int i = 0; i < interface->childCount(); ++i) {
        found << interface->child(i);
        elements(interface->child(i), found);
    }
}

void tst_MultilineTextFieldAccessible::element()
{
    const std::unique_ptr<QQuickItem> field = create(
            "MultilineTextField { width: 280; labelText: \"Notes\"; helperText: \"For you alone\"\n"
            "prefixIcon: \"menu\"; text: \"one\\ntwo\" }");
    QVERIFY(field);
    field->forceActiveFocus();
    QObject *focused = QGuiApplication::focusObject();
    QCOMPARE(focused, field->property("editor").value<QObject *>());

    // the window has one element, the one with the focus
    QList<QAccessibleInterface *> found;
    elements(QAccessible::queryAccessibleInterface(&m_view), found);
    QCOMPARE(found.size(), 1);
    QAccessibleInterface *interface = found.first();
    QCOMPARE(interface->object(), focused);
    QCOMPARE(interface->role(), QAccessible::EditableText);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Notes"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("For you alone"));
    const QAccessible::State state = interface->state();
    QVERIFY(state.multiLine);
    QVERIFY(state.focusable);
    QVERIFY(state.focused);
    QVERIFY(!state.readOnly);
    QVERIFY(interface->textInterface());
    // Qt tells a line break as the document has it
    QCOMPARE(interface->textInterface()->text(0, 7).replace(QChar::ParagraphSeparator, QLatin1Char('\n')),
             QStringLiteral("one\ntwo"));

    QVERIFY(field->setProperty("errorText", QStringLiteral("Too long")));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Too long"));
    QVERIFY(field->setProperty("readOnly", true));
    QVERIFY(interface->state().readOnly);
}

// iOS takes the item of an element for its frame, and the editor is as high as its whole text
void tst_MultilineTextFieldAccessible::elementOnIos()
{
    const std::unique_ptr<QQuickItem> field = create(
            "MultilineTextField { width: 280; maxLines: 2; labelText: \"Notes\"; helperText: \"Helper\"\n"
            "text: \"1\\n2\\n3\\n4\\n5\\n6\\n7\\n8\\n9\" }");
    QVERIFY(field);
    QObject *lines = nullptr;
    const auto children = field->findChildren<QObject *>();
    for (QObject *child : children) {
        if (child->inherits("Material3::EditorLines"))
            lines = child;
    }
    QVERIFY(lines);
    QVERIFY(lines->setProperty("hasElement", true));
    s_focused.clear();
    field->forceActiveFocus();

    QList<QAccessibleInterface *> found;
    elements(QAccessible::queryAccessibleInterface(&m_view), found);
    QCOMPARE(found.size(), 1);
    QAccessibleInterface *interface = found.first();
    QVERIFY(interface->isValid());
    // told once, of this element: Qt is silent about an editor that is ignored
    QCOMPARE(s_focused, QList<QObject *> { interface->object() });
    QCOMPARE(interface->rect().topLeft(), field->mapToGlobal(QPointF()).toPoint());
    QCOMPARE(interface->rect().size(), field->size().toSize());
    QCOMPARE(interface->role(), QAccessible::EditableText);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Notes"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Helper"));
    // what iOS asks for the value (quiaccessibilityelement.mm:127), after a change too
    QVERIFY(interface->editableTextInterface());
    QCOMPARE(interface->textInterface()->characterCount(), 17);
    QVERIFY(field->setProperty("text", QStringLiteral("another")));
    QCOMPARE(interface->textInterface()->text(0, 7), QStringLiteral("another"));
    QVERIFY(interface->state().multiLine);
    QVERIFY(interface->state().focused);
    QVERIFY(field->setProperty("errorText", QStringLiteral("Too long")));
    QCOMPARE(s_announcements.size(), 1);
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Too long"));
}

void tst_MultilineTextFieldAccessible::hint()
{
    const std::unique_ptr<QQuickItem> field = create(
            "MultilineTextField { width: 280; labelText: \"Notes\"; placeholderText: \"A thought\" }");
    QVERIFY(field);
    auto *editor = field->property("editor").value<QObject *>();
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(editor);
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Notes"));
    field->forceActiveFocus();
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Notes\nA thought"));
    QVERIFY(field->setProperty("text", QStringLiteral("x")));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Notes"));
}

// What an app says about the field is said of the element that has the focus
void tst_MultilineTextFieldAccessible::appValuesWin()
{
    const std::unique_ptr<QQuickItem> field = create(
            "MultilineTextField { id: field; property string name: \"The words of the song\"\n"
            "placeholderText: \"One line per line\"; helperText: \"Helper\"\n"
            "Accessible.name: field.name; Accessible.description: \"Own description\" }");
    QVERIFY(field);
    field->forceActiveFocus();
    QAccessibleInterface *interface =
            QAccessible::queryAccessibleInterface(QGuiApplication::focusObject());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("The words of the song"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Own description"));
    // and goes on being so
    QVERIFY(field->setProperty("name", QStringLiteral("Another name")));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Another name"));
}

void tst_MultilineTextFieldAccessible::errorIsAnnounced()
{
    const std::unique_ptr<QQuickItem> field = create("MultilineTextField { labelText: \"Label\" }");
    QVERIFY(field);
    QVERIFY(s_announcements.isEmpty());
    QVERIFY(field->setProperty("errorText", QStringLiteral("Too long")));
    QCOMPARE(s_announcements.size(), 1);
    QCOMPARE(s_announcements.at(0).first, field->property("editor").value<QObject *>());
    QCOMPARE(s_announcements.at(0).second, QStringLiteral("Too long"));
}

// A text to read, though Qt has a TextArea for one to edit
void tst_MultilineTextFieldAccessible::selectableText()
{
    const std::unique_ptr<QQuickItem> text =
            create("SelectableText { width: 280; text: \"one\" }");
    QVERIFY(text);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(text.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::StaticText);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("one"));
    QVERIFY(interface->state().readOnly);
    QVERIFY(text->setProperty("text", QStringLiteral("two")));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("two"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_MultilineTextFieldAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_multilinetextfieldaccessible.moc"
