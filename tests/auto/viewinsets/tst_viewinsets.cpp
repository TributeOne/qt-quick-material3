// SPDX-License-Identifier: BSD-3-Clause
#include "viewinsets/viewinsets.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtCore/QRectF>

#include <memory>

namespace Material3 {

// The keyboard of a test: Qt reports no on-screen keyboard with the platform plugin
// offscreen or on the desktop, so the test gives the singleton the inset it would measure
class ViewInsetsTestAccess
{
public:
    static void setMeasured(ViewInsets *insets, qreal bottom) { insets->setMeasured(bottom); }
};

} // namespace Material3

using Material3::ViewInsets;
using Material3::ViewInsetsTestAccess;

// The singleton ViewInsets: the inset of the on-screen keyboard as a function of what Qt
// reports, and the singleton as QML gets it. With the platform plugin offscreen and on the
// desktop there is no on-screen keyboard: QInputMethod is never visible there and cannot be
// made so, so the singleton's bottom is 0 and only the function sees a keyboard; the test
// hands the singleton a measured inset itself.
//
// An app may assign bottom (a toolkit that knows the keyboard frame by frame, say); the
// value holds until it is reset, as a property of Theme does, and bottom follows the
// keyboard again then.
//
// The source's inset is the height of the part of the view that the docked keyboard
// covers (flutter 3.47.9: engine/src/flutter/shell/platform/darwin/ios/framework/Source/
// FlutterKeyboardInsetManager.mm:226-245).
class tst_ViewInsets : public QObject
{
    Q_OBJECT

private slots:
    void keyboardInset_data();
    void keyboardInset();
    void singleton();
    void followsTheKeyboard();
    void assignedValueHolds();
    void resetFollowsTheKeyboardAgain();
    void assignedFromQml();
    void boundFromQml();
};

void tst_ViewInsets::keyboardInset_data()
{
    QTest::addColumn<bool>("visible");
    QTest::addColumn<qreal>("keyboardHeight");
    QTest::addColumn<QRectF>("window");
    QTest::addColumn<QRectF>("screen");
    QTest::addColumn<qreal>("inset");

    const QRectF phone(0, 0, 390, 844);
    QTest::newRow("hidden") << false << 336.0 << phone << phone << 0.0;
    QTest::newRow("whole screen") << true << 336.0 << phone << phone << 336.0;
    // Qt reports an empty rectangle when it does not know the keyboard's geometry
    QTest::newRow("unknown geometry") << true << 0.0 << phone << phone << 0.0;
    QTest::newRow("window ends above the screen's edge")
            << true << 336.0 << QRectF(0, 0, 390, 744) << phone << 236.0;
    QTest::newRow("window above the keyboard")
            << true << 336.0 << QRectF(0, 0, 390, 400) << phone << 0.0;
    QTest::newRow("window lower than the keyboard is high")
            << true << 336.0 << QRectF(0, 600, 390, 244) << phone << 244.0;
    QTest::newRow("screen not at the origin")
            << true << 336.0 << QRectF(1200, 100, 390, 844) << QRectF(1200, 100, 390, 844)
            << 336.0;
}

void tst_ViewInsets::keyboardInset()
{
    QFETCH(bool, visible);
    QFETCH(qreal, keyboardHeight);
    QFETCH(QRectF, window);
    QFETCH(QRectF, screen);
    QFETCH(qreal, inset);

    QCOMPARE(ViewInsets::keyboardInset(visible, keyboardHeight, window, screen), inset);
}

// QML finds the singleton under its name; without an on-screen keyboard its bottom is 0
void tst_ViewInsets::singleton()
{
    QQmlEngine engine;
    auto *insets = engine.singletonInstance<ViewInsets *>("Material3", "ViewInsets");
    QVERIFY(insets);
    QCOMPARE(insets->bottom(), 0.0);

    QQmlComponent component(&engine);
    component.setData("import QtQml\nimport Material3\n"
                      "QtObject { property real inset: ViewInsets.bottom }",
                      QUrl());
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    QCOMPARE(object->property("inset").toDouble(), 0.0);
}

// By default bottom is what is measured, and tells of each change
void tst_ViewInsets::followsTheKeyboard()
{
    ViewInsets insets;
    QSignalSpy changed(&insets, &ViewInsets::bottomChanged);
    ViewInsetsTestAccess::setMeasured(&insets, 336);
    QCOMPARE(insets.bottom(), 336.0);
    QCOMPARE(changed.count(), 1);
    ViewInsetsTestAccess::setMeasured(&insets, 336);
    QCOMPARE(changed.count(), 1);
    ViewInsetsTestAccess::setMeasured(&insets, 0);
    QCOMPARE(insets.bottom(), 0.0);
    QCOMPARE(changed.count(), 2);
}

// An assigned value holds whatever is measured meanwhile
void tst_ViewInsets::assignedValueHolds()
{
    ViewInsets insets;
    QSignalSpy changed(&insets, &ViewInsets::bottomChanged);
    insets.setBottom(120);
    QCOMPARE(insets.bottom(), 120.0);
    QCOMPARE(changed.count(), 1);
    ViewInsetsTestAccess::setMeasured(&insets, 336);
    QCOMPARE(insets.bottom(), 120.0);
    QCOMPARE(changed.count(), 1);
    // 0 is a value of its own, not the way back to the keyboard
    insets.setBottom(0);
    QCOMPARE(insets.bottom(), 0.0);
    QCOMPARE(changed.count(), 2);
}

// A reset makes bottom follow the keyboard again, at once
void tst_ViewInsets::resetFollowsTheKeyboardAgain()
{
    ViewInsets insets;
    insets.setBottom(120);
    ViewInsetsTestAccess::setMeasured(&insets, 336);
    QSignalSpy changed(&insets, &ViewInsets::bottomChanged);
    insets.resetBottom();
    QCOMPARE(insets.bottom(), 336.0);
    QCOMPARE(changed.count(), 1);
    ViewInsetsTestAccess::setMeasured(&insets, 200);
    QCOMPARE(insets.bottom(), 200.0);
    // a reset that changes nothing tells of nothing
    insets.setBottom(200);
    insets.resetBottom();
    QCOMPARE(changed.count(), 2);
}

// QML assigns a number, and undefined resets
void tst_ViewInsets::assignedFromQml()
{
    QQmlEngine engine;
    auto *insets = engine.singletonInstance<ViewInsets *>("Material3", "ViewInsets");
    QVERIFY(insets);
    ViewInsetsTestAccess::setMeasured(insets, 336);

    QQmlComponent component(&engine);
    component.setData("import QtQml\nimport Material3\n"
                      "QtObject {\n"
                      "property real seen: ViewInsets.bottom\n"
                      "function assign(value: real) { ViewInsets.bottom = value }\n"
                      "function reset() { ViewInsets.bottom = undefined }\n"
                      "}",
                      QUrl());
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    QCOMPARE(object->property("seen").toDouble(), 336.0);
    QVERIFY(QMetaObject::invokeMethod(object.get(), "assign", Q_ARG(double, 80)));
    QCOMPARE(insets->bottom(), 80.0);
    QCOMPARE(object->property("seen").toDouble(), 80.0);
    QVERIFY(QMetaObject::invokeMethod(object.get(), "reset"));
    QCOMPARE(insets->bottom(), 336.0);
    QCOMPARE(object->property("seen").toDouble(), 336.0);
}

// What an app with a value of its own writes: a Binding on the singleton. When the Binding
// is no longer in effect it writes back the value it found (Qt's RestoreBindingOrValue),
// which then is an assigned value too: undefined hands bottom back to the keyboard
void tst_ViewInsets::boundFromQml()
{
    QQmlEngine engine;
    auto *insets = engine.singletonInstance<ViewInsets *>("Material3", "ViewInsets");
    QVERIFY(insets);
    ViewInsetsTestAccess::setMeasured(insets, 336);

    QQmlComponent component(&engine);
    component.setData("import QtQml\nimport Material3\n"
                      "QtObject {\n"
                      "id: root\n"
                      "property real keyboard: 40\n"
                      "property bool active: true\n"
                      "property Binding binding: Binding {\n"
                      "target: ViewInsets; property: \"bottom\"\n"
                      "value: root.keyboard; when: root.active\n"
                      "}\n"
                      "}",
                      QUrl());
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    QCOMPARE(insets->bottom(), 40.0);
    object->setProperty("keyboard", 60.0);
    QCOMPARE(insets->bottom(), 60.0);
    ViewInsetsTestAccess::setMeasured(insets, 300);
    QCOMPARE(insets->bottom(), 60.0);
    object->setProperty("active", false);
    QCOMPARE(insets->bottom(), 336.0);
    ViewInsetsTestAccess::setMeasured(insets, 250);
    QCOMPARE(insets->bottom(), 336.0);
    insets->resetBottom();
    QCOMPARE(insets->bottom(), 250.0);
}

QTEST_MAIN(tst_ViewInsets)

#include "tst_viewinsets.moc"
