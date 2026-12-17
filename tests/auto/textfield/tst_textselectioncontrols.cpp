// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"

#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodQueryEvent>
#include <QtTest/QTest>

#include <memory>

// Theme.selectionControls and what the text controls tell the platform of their selection: on
// iOS, Qt shows no handles, magnifier or menu of its own for a focus object whose hints have
// ImhNoTextHandles, and no menu with ImhNoEditMenu (Qt 6.11.3: qiostextinputoverlay.mm,
// QIOSTextInputOverlay::updateFocusObject()). An input method query cannot be sent from QML,
// so this is a program of its own.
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

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_TextSelectionControls test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_textselectioncontrols.moc"
