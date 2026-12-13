// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QTextCharFormat>
#include <QtTest/QTest>

#include <memory>

// TextField and what an input method sends it. An input method event cannot be sent from
// QML, so this is a program of its own.
//
// On iOS, focusing a second field makes the input method reset the first one, and that
// reset reaches the new field before its focus does: an event with an empty preedit text
// and a text format (Qt 6.11.3: qiosinputcontext.mm, setMarkedText: with an empty string).
// Qt's text input clears its layout with the formats, makes the cursor delegate from the
// empty cursor rectangle of the cleared layout and rebuilds the layout without moving the
// delegate (qquicktextinput.cpp:3695-3710, :859-871; qquicktextutil.cpp:15-29). The style's
// cursor follows the field's cursor rectangle itself.
class tst_TextFieldInputMethod : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cursorAfterReset_data();
    void cursorAfterReset();
    void hints_data();
    void hints();

private:
    QQuickView m_view;
};

// The cursor delegate the field made
static QQuickItem *cursorOf(QQuickItem *field)
{
    const auto children = field->childItems();
    for (QQuickItem *child : children) {
        if (child->property("caretItem").isValid())
            return child;
    }
    return nullptr;
}

void tst_TextFieldInputMethod::initTestCase()
{
    m_view.resize(320, 240);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_TextFieldInputMethod::cursorAfterReset_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QString>("text");

    QTest::newRow("ios, empty") << QByteArray("IOS") << QString();
    QTest::newRow("ios, text") << QByteArray("IOS") << QStringLiteral("Jane");
    QTest::newRow("android, empty") << QByteArray("Android") << QString();
}

void tst_TextFieldInputMethod::cursorAfterReset()
{
    QFETCH(QByteArray, platform);
    QFETCH(QString, text);

    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Column { width: 320; Theme.platform: Theme."
                              + platform
                              + "\n"
                                "TextField { objectName: \"first\"; width: 280; labelText: \"First\" }\n"
                                "TextField { objectName: \"second\"; width: 280; labelText: \"Second\" }\n"
                                "}",
                      QUrl());
    std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(root, qPrintable(component.errorString()));
    root->setParentItem(m_view.contentItem());
    auto *first = root->findChild<QQuickItem *>(QStringLiteral("first"));
    auto *second = root->findChild<QQuickItem *>(QStringLiteral("second"));
    QVERIFY(first);
    QVERIFY(second);
    QVERIFY(second->setProperty("text", text));

    first->forceActiveFocus();
    QVERIFY(first->hasActiveFocus());
    QVERIFY(!cursorOf(second));

    // The reset of the input method, before the focus moves: an empty preedit text with a
    // text format
    QTextCharFormat format;
    format.setFontUnderline(true);
    QInputMethodEvent reset(QString(),
                            { QInputMethodEvent::Attribute(QInputMethodEvent::TextFormat, 0, 0,
                                                           QVariant(format)) });
    QCoreApplication::sendEvent(second, &reset);

    second->forceActiveFocus();
    QVERIFY(second->hasActiveFocus());

    QQuickItem *cursor = cursorOf(second);
    QVERIFY(cursor);
    // Qt places a cursor delegate in the input's own coordinates (qquicktextinput.cpp:
    // 2941-2945); the style's input is the field
    QCOMPARE(cursor->parentItem(), second);
    const QRectF expected = second->property("cursorRectangle").toRectF();
    QVERIFY(expected.isValid());
    QVERIFY(expected.y() > 0);
    QCOMPARE(cursor->x(), expected.x());
    QCOMPARE(cursor->y(), expected.y());
    QCOMPARE(cursor->height(), expected.height());
}

void tst_TextFieldInputMethod::hints_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::addColumn<Qt::InputMethodHints>("expected");

    // textCapitalization none, autocorrect and enableSuggestions on (text_field.dart:279,
    // 296, 299)
    QTest::newRow("default") << QByteArray() << Qt::InputMethodHints(Qt::ImhNoAutoUppercase);
    QTest::newRow("sentences")
            << QByteArray("inputMethodHints: Qt.ImhNone") << Qt::InputMethodHints(Qt::ImhNone);
    QTest::newRow("email") << QByteArray("inputMethodHints: Qt.ImhEmailCharactersOnly")
                           << Qt::InputMethodHints(Qt::ImhEmailCharactersOnly);
    // added by Qt
    QTest::newRow("password")
            << QByteArray("echoMode: TextInput.Password")
            << (Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText | Qt::ImhSensitiveData);
}

// What a platform's keyboard is told of the field: on iOS it begins with capitals unless
// ImhNoAutoUppercase is there, and corrects and suggests unless ImhNoPredictiveText is (Qt
// 6.11.3: qiostextresponder.mm:375-386)
void tst_TextFieldInputMethod::hints()
{
    QFETCH(QByteArray, properties);
    QFETCH(Qt::InputMethodHints, expected);

    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\nTextField { " + properties + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> field(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(field, qPrintable(component.errorString()));
    field->setParentItem(m_view.contentItem());

    QInputMethodQueryEvent query(Qt::ImHints);
    QCoreApplication::sendEvent(field.get(), &query);
    QCOMPARE(Qt::InputMethodHints(query.value(Qt::ImHints).toInt()), expected);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_TextFieldInputMethod test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_textfieldinputmethod.moc"
