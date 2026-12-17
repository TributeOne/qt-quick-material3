// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtCore/QCoreApplication>
#include <QtTest/QTest>

#include <memory>

// The drag of a mouse that goes on from a double click, on macOS with Theme.StyleControls: word
// by word, as the source has it (flutter: widgets/text_selection.dart:3184-3200; MouseSelection,
// mouseselection.h). Qt Quick Test cannot hold the button after a double click (QTest moves the
// clock past the double-click interval after every release), so this sends the editor its
// mouse events, as the window does.
class tst_MouseSelection : public QObject
{
    Q_OBJECT

private slots:
    void doubleClickDragByWords();
};

static void send(QQuickItem *item, QEvent::Type type, QPointF position, Qt::MouseButton button,
                 Qt::MouseButtons buttons)
{
    QMouseEvent event(type, position, item->mapToScene(position), button, buttons,
                      Qt::NoModifier);
    QCoreApplication::sendEvent(item, &event);
}

void tst_MouseSelection::doubleClickDragByWords()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Window { width: 400; height: 200\n"
                      "Theme.platform: Theme.MacOS\n"
                      "Theme.selectionControls: Theme.StyleControls\n"
                      "TextField { objectName: 'field'; x: 20; y: 20; width: 300\n"
                      "text: 'alpha beta gamma delta' } }",
                      QUrl());
    std::unique_ptr<QObject> root(component.create());
    QVERIFY2(root, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(root.get());
    QVERIFY(window);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    auto *field = window->findChild<QQuickItem *>(QStringLiteral("field"));
    QVERIFY(field);
    field->forceActiveFocus();

    auto place = [field](int position) {
        QRectF box;
        QMetaObject::invokeMethod(field, "positionToRectangle", Q_RETURN_ARG(QRectF, box),
                                  Q_ARG(int, position));
        return QPointF(box.x() + 1, box.y() + box.height() / 2);
    };
    const QPointF at = place(8);
    const QPointF to = place(19);
    send(field, QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
    send(field, QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
    send(field, QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
    send(field, QEvent::MouseButtonDblClick, at, Qt::LeftButton, Qt::LeftButton);
    QCOMPARE(field->property("selectedText").toString(), QStringLiteral("beta"));
    for (int i = 1; i <= 10; ++i) {
        const QPointF step = at + (to - at) * i / 10;
        send(field, QEvent::MouseMove, step, Qt::NoButton, Qt::LeftButton);
    }
    // to the end of "delta", which the mouse is in: by words
    QCOMPARE(field->property("selectionStart").toInt(), 6);
    QCOMPARE(field->property("selectionEnd").toInt(), 22);
    send(field, QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    // the next drag goes letter by letter again
    QCOMPARE(field->property("mouseSelectionMode").toInt(), 0);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_MouseSelection test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_mouseselection.moc"
