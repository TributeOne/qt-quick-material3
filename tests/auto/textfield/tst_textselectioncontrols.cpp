// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"

#include "clipboardkeeper.h"

#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodQueryEvent>
#include <QtCore/QMimeData>
#include <QtCore/QPointer>
#include <QtCore/QScopeGuard>
#include <QtTest/QTest>

#include <memory>

// Theme.selectionControls and what the text controls tell the platform of their selection: on
// iOS, Qt shows no handles, magnifier or menu of its own for a focus object whose hints have
// ImhNoTextHandles, and no menu with ImhNoEditMenu (Qt 6.11.3: qiostextinputoverlay.mm,
// QIOSTextInputOverlay::updateFocusObject()). An input method query cannot be sent from QML,
// so this is a program of its own.
//
// A test that writes the clipboard runs only offscreen, where the clipboard is the process's own
// (Qt 6.11.3: the offscreen platform keeps the default QPlatformClipboard). In a window it is the
// system's, the user's. Should one write it there all the same, the keeper puts back the
// clipboard of the program's start when the test object goes (clipboardkeeper.h).
static bool ownClipboard()
{
    return QGuiApplication::platformName() == QLatin1String("offscreen");
}

static const char notOwnClipboard[] =
        "Writes the clipboard, which is the user's in a window; runs only offscreen.";

// Clipboard data that counts the questions for its content: the formats are its own, so a
// question for them is not one (Qt 6.11.3: qmimedata.cpp:594-599, :612-620)
class ContentCountingMimeData : public QMimeData
{
public:
    mutable int contentReads = 0;

protected:
    QVariant retrieveData(const QString &format, QMetaType type) const override
    {
        ++contentReads;
        return QMimeData::retrieveData(format, type);
    }
};

class tst_TextSelectionControls : public QObject
{
    Q_OBJECT

private slots:
    void hints_data();
    void hints();
    void appBinding_data();
    void appBinding();
    void passwordField_data();
    void passwordField();
    void toolbarFollowsTheClipboard();
    void pasteWithTheClipboardSignalsBlocked();
    void platformControlsLeaveTheClipboard_data();
    void platformControlsLeaveTheClipboard();
    void pasteAsksOnlyTheFormats_data();
    void pasteAsksOnlyTheFormats();

private:
    ClipboardKeeper m_clipboard;
};

void tst_TextSelectionControls::hints_data()
{
    QTest::addColumn<QByteArray>("control");
    QTest::addColumn<QByteArray>("selectionControls");

    for (const QByteArray control : { "TextField", "MultilineTextField", "SelectableText" }) {
        QTest::addRow("%s, platform", control.constData())
                << control << QByteArray("PlatformControls");
        QTest::addRow("%s, style", control.constData()) << control << QByteArray("StyleControls");
    }
}

// The hints the focus object answers: the platform's selection UI goes with the style's
// controls, and the hints the app sets stay
void tst_TextSelectionControls::hints()
{
    QFETCH(QByteArray, control);
    QFETCH(QByteArray, selectionControls);

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 320; height: 240\n"
                      "Theme.selectionControls: Theme."
                              + selectionControls + "\n"
                              + control
                              + " { objectName: \"field\"; width: 280;"
                                " inputMethodHints: Qt.ImhEmailCharactersOnly } }",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY2(window, qPrintable(component.errorString()));
    window->show();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window.get()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);

    field->forceActiveFocus();
    QVERIFY(field->hasActiveFocus());
    // the item that has the input: the editor of a MultilineTextField
    QObject *focusObject = window->focusObject();
    QVERIFY(focusObject);
    if (control == "MultilineTextField")
        QCOMPARE(focusObject, field->property("editor").value<QObject *>());
    else
        QCOMPARE(focusObject, field);

    QInputMethodQueryEvent query(Qt::ImHints | Qt::ImEnabled);
    QCoreApplication::sendEvent(focusObject, &query);
    QVERIFY(query.isAccepted());
    // the rest of the answer is still the input's
    QCOMPARE(query.value(Qt::ImEnabled).toBool(),
             qobject_cast<QQuickItem *>(focusObject)->flags().testFlag(
                     QQuickItem::ItemAcceptsInputMethod));
    const auto hints = Qt::InputMethodHints(query.value(Qt::ImHints).toInt());
    QVERIFY(hints.testFlag(Qt::ImhEmailCharactersOnly));
    const bool style = selectionControls == "StyleControls";
    QCOMPARE(hints.testFlag(Qt::ImhNoTextHandles), style);
    QCOMPARE(hints.testFlag(Qt::ImhNoEditMenu), style);

    // Qt's plugin for iOS asks with QInputMethod::queryFocusObject(), which calls the input's
    // inputMethodQuery() and sends no event when that answers (Qt 6.11.3: qinputmethod.cpp:
    // 385-410, qiostextinputoverlay.mm:1062-1066)
    const auto asked = Qt::InputMethodHints(
            QGuiApplication::inputMethod()->queryFocusObject(Qt::ImHints, QVariant()).toInt());
    QVERIFY(asked.testFlag(Qt::ImhEmailCharactersOnly));
    QCOMPARE(asked.testFlag(Qt::ImhNoTextHandles), style);
    QCOMPARE(asked.testFlag(Qt::ImhNoEditMenu), style);
}

void tst_TextSelectionControls::appBinding_data()
{
    QTest::addColumn<QByteArray>("control");

    for (const QByteArray control : { "TextField", "MultilineTextField", "SelectableText" })
        QTest::newRow(control.constData()) << control;
}

// An app that binds inputMethodHints: each time the binding writes the whole value, the hints of
// the style's controls are added again, and the binding goes on working. A hint the app sets
// itself stays when the style's controls go.
void tst_TextSelectionControls::appBinding()
{
    QFETCH(QByteArray, control);

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 320; height: 240\n"
                      "property int controls: Theme.StyleControls\n"
                      "property bool digits: false\n"
                      "Theme.selectionControls: controls\n"
                              + control
                              + " { objectName: \"field\"; width: 280; inputMethodHints: digits"
                                " ? Qt.ImhDigitsOnly | Qt.ImhNoEditMenu : Qt.ImhNone } }",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY2(window, qPrintable(component.errorString()));
    window->show();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window.get()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    field->forceActiveFocus();
    QVERIFY(field->hasActiveFocus());

    const auto asked = [] {
        return Qt::InputMethodHints(
                QGuiApplication::inputMethod()->queryFocusObject(Qt::ImHints, QVariant()).toInt());
    };
    const Qt::InputMethodHints style = Qt::ImhNoTextHandles | Qt::ImhNoEditMenu;

    QCOMPARE(asked() & style, style);
    QVERIFY(window->setProperty("digits", true));
    QVERIFY(asked().testFlag(Qt::ImhDigitsOnly));
    QCOMPARE(asked() & style, style);
    QVERIFY(window->setProperty("digits", false));
    QVERIFY(!asked().testFlag(Qt::ImhDigitsOnly));
    QCOMPARE(asked() & style, style);

    // the app's own ImhNoEditMenu stays, the style's ImhNoTextHandles goes
    QVERIFY(window->setProperty("digits", true));
    QVERIFY(window->setProperty("controls", int(Material3::Theme::PlatformControls)));
    QCOMPARE(asked() & (style | Qt::ImhDigitsOnly), Qt::ImhDigitsOnly | Qt::ImhNoEditMenu);
    // and the binding still works
    QVERIFY(window->setProperty("digits", false));
    QCOMPARE(asked() & (style | Qt::ImhDigitsOnly), Qt::InputMethodHints());
}

void tst_TextSelectionControls::passwordField_data()
{
    QTest::addColumn<bool>("switchFirst");

    QTest::newRow("password entry first") << false;
    QTest::newRow("style controls first") << true;
}

// A password field on iOS has the hint of PasswordEntry as well (passwordentry.h): each of
// the two adds its own, in whichever order they came
void tst_TextSelectionControls::passwordField()
{
    QFETCH(bool, switchFirst);

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { property int controls: Theme.PlatformControls\n"
                      "Theme.selectionControls: controls\n"
                      "TextField { objectName: \"field\"; echoMode: TextInput.Password\n"
                      "function asOnIos() { PasswordEntry.watch(this) } } }",
                      QUrl());
    std::unique_ptr<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    const auto styleControls = [&window] {
        return window->setProperty("controls", int(Material3::Theme::StyleControls));
    };
    const auto watch = [field] { return QMetaObject::invokeMethod(field, "asOnIos"); };

    if (switchFirst) {
        QVERIFY(styleControls());
        QVERIFY(watch());
    } else {
        QVERIFY(watch());
        QVERIFY(styleControls());
    }

    QInputMethodQueryEvent query(Qt::ImHints);
    QCoreApplication::sendEvent(field, &query);
    QVERIFY(query.isAccepted());
    const auto hints = Qt::InputMethodHints(query.value(Qt::ImHints).toInt());
    QVERIFY(hints.testFlag(Qt::ImhHiddenText));
    QVERIFY(hints.testFlag(Qt::ImhNoEditMenu));
    QVERIFY(hints.testFlag(Qt::ImhNoTextHandles));
    // and Qt's own for a password field
    QVERIFY(hints.testFlag(Qt::ImhSensitiveData));
}

// The toolbar of a cursor offers Paste only while the clipboard has text
// (flutter: widgets/editable_text.dart:2665-2669); its buttons follow a change of the clipboard
// while it shows. A clipboard cannot be emptied from QML.
void tst_TextSelectionControls::toolbarFollowsTheClipboard()
{
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    QGuiApplication::clipboard()->clear();

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 320; height: 240\n"
                      "Theme.selectionControls: Theme.StyleControls\n"
                      "Theme.platform: Theme.Android\n"
                      "TextField { objectName: \"field\"; y: 120; width: 280; text: \"Lorem\" } }",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY2(window, qPrintable(component.errorString()));
    window->show();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window.get()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    field->forceActiveFocus();
    auto *handles = field->property("selectionHandles").value<QObject *>();
    QVERIFY(handles);
    QVERIFY(QMetaObject::invokeMethod(handles, "showToolbar", true, false));

    const auto labels = [handles] { return handles->property("labels").toStringList(); };
    QCOMPARE(labels(), QStringList { QStringLiteral("Select all") });
    QVERIFY(handles->property("toolbar").value<QQuickItem *>());

    QGuiApplication::clipboard()->setText(QStringLiteral("Clipboard text"));
    QTRY_COMPARE(labels(), (QStringList { QStringLiteral("Paste"), QStringLiteral("Select all") }));
}

// An app may block the clipboard's signals, as the gallery does on iOS (QTBUG-149610): Qt's
// canPaste then keeps its first answer. The toolbar asks the clipboard at the source's moments
// instead (clipboardstatus.h): after Copy and Cut, when it shows, when the app is active again.
// Offscreen that is Qt's own rule read anew; UIPasteboard on iOS cannot run here.
void tst_TextSelectionControls::pasteWithTheClipboardSignalsBlocked()
{
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    QClipboard *clipboard = QGuiApplication::clipboard();
    clipboard->clear();
    clipboard->blockSignals(true);
    const auto unblock = qScopeGuard([clipboard] {
        clipboard->blockSignals(false);
        clipboard->clear();
    });

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 320; height: 240\n"
                      "Theme.selectionControls: Theme.StyleControls\n"
                      "Theme.platform: Theme.Android\n"
                      "TextField { objectName: \"field\"; y: 120; width: 280; text: \"Lorem\" } }",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY2(window, qPrintable(component.errorString()));
    window->show();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window.get()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    field->forceActiveFocus();
    auto *handles = field->property("selectionHandles").value<QObject *>();
    QVERIFY(handles);
    const auto labels = [handles] { return handles->property("labels").toStringList(); };
    const auto show = [handles] {
        return QMetaObject::invokeMethod(handles, "showToolbar", true, false);
    };
    const auto hide = [handles] {
        return QMetaObject::invokeMethod(handles, "showToolbar", false, false);
    };

    // Copy (editable_text.dart:2797): on Android the cursor goes to the end, and the toolbar
    // that comes next offers Paste
    QMetaObject::invokeMethod(field, "selectAll");
    QVERIFY(show());
    QCOMPARE(labels(), (QStringList { QStringLiteral("Cut"), QStringLiteral("Copy") }));
    QVERIFY(QMetaObject::invokeMethod(handles, "trigger", QStringLiteral("copy")));
    QCOMPARE(clipboard->text(), QStringLiteral("Lorem"));
    QVERIFY(handles->property("canPaste").toBool());
    QVERIFY(show());
    QCOMPARE(labels(), (QStringList { QStringLiteral("Paste"), QStringLiteral("Select all") }));

    // the toolbar that shows asks (:5193-5202), the one that is there does not
    clipboard->clear();
    QCOMPARE(labels(), (QStringList { QStringLiteral("Paste"), QStringLiteral("Select all") }));
    QVERIFY(hide());
    QVERIFY(show());
    QCOMPARE(labels(), QStringList { QStringLiteral("Select all") });

    // the app active again (text_selection.dart:3851-3862)
    clipboard->setText(QStringLiteral("Ipsum"));
    QCOMPARE(labels(), QStringList { QStringLiteral("Select all") });
    emit qGuiApp->applicationStateChanged(Qt::ApplicationActive);
    QCOMPARE(labels(), (QStringList { QStringLiteral("Paste"), QStringLiteral("Select all") }));

    // Cut (editable_text.dart:2824)
    QVERIFY(hide());
    clipboard->clear();
    QMetaObject::invokeMethod(field, "selectAll");
    QVERIFY(show());
    QVERIFY(!handles->property("canPaste").toBool());
    QVERIFY(QMetaObject::invokeMethod(handles, "trigger", QStringLiteral("cut")));
    QCOMPARE(clipboard->text(), QStringLiteral("Lorem"));
    QVERIFY(handles->property("canPaste").toBool());
}

void tst_TextSelectionControls::platformControlsLeaveTheClipboard_data()
{
    QTest::addColumn<QByteArray>("control");

    for (const QByteArray control : { "TextField", "MultilineTextField", "SelectableText" })
        QTest::newRow(control.constData()) << control;
}

// With the platform's controls the style shows no toolbar, so it does not ask the clipboard: on
// Android reading it shows the system's notice that the app read the clipboard
void tst_TextSelectionControls::platformControlsLeaveTheClipboard()
{
    QFETCH(QByteArray, control);
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    QClipboard *clipboard = QGuiApplication::clipboard();
    clipboard->setText(QStringLiteral("Clipboard text"));
    const auto clear = qScopeGuard([clipboard] { clipboard->clear(); });

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 320; height: 240\n"
                      "Theme.platform: Theme.Android\n"
                              + control + " { objectName: \"field\"; width: 280 } }",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    auto *handles = field->property("selectionHandles").value<QObject *>();
    QVERIFY(handles);
    auto *status = handles->property("clipboardStatus").value<QObject *>();
    QVERIFY(status);
    QCOMPARE(status->property("editor").value<QObject *>(), nullptr);
    clipboard->setText(QStringLiteral("Other text"));
    QCOMPARE(status->property("pasteable").toBool(), false);
}

void tst_TextSelectionControls::pasteAsksOnlyTheFormats_data()
{
    QTest::addColumn<QByteArray>("control");

    for (const QByteArray control : { "TextField", "MultilineTextField" })
        QTest::newRow(control.constData()) << control;
}

// Whether Paste is offered is asked of the clipboard's formats only, never of its content: macOS
// asks the user when an app reads the pasteboard's content (clipboardstatus.h)
void tst_TextSelectionControls::pasteAsksOnlyTheFormats()
{
    QFETCH(QByteArray, control);
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    QClipboard *clipboard = QGuiApplication::clipboard();
    clipboard->clear();
    const auto clear = qScopeGuard([clipboard] { clipboard->clear(); });

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 320; height: 240\n"
                      "Theme.selectionControls: Theme.StyleControls\n"
                      "Theme.platform: Theme.Android\n"
                              + control + " { objectName: \"field\"; width: 280 } }",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    auto *handles = field->property("selectionHandles").value<QObject *>();
    QVERIFY(handles);
    auto *status = handles->property("clipboardStatus").value<QObject *>();
    QVERIFY(status);
    QVERIFY(status->property("editor").value<QObject *>());
    QVERIFY(!status->property("pasteable").toBool());

    // Qt's own canPaste of the editor reads the text when the clipboard tells of the change
    // (Qt 6.11.3: qquicktextinput.cpp:3002-3018), so the count starts after it
    auto *data = new ContentCountingMimeData;
    data->setText(QStringLiteral("Clipboard text"));
    const QPointer<QMimeData> kept(data);
    clipboard->setMimeData(data);
    QVERIFY(kept);
    data->contentReads = 0;
    QVERIFY(QMetaObject::invokeMethod(status, "update"));
    QVERIFY(status->property("pasteable").toBool());
    QCOMPARE(data->contentReads, 0);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_TextSelectionControls test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_textselectioncontrols.moc"
