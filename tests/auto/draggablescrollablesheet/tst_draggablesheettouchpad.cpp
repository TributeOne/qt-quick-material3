// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtTest/QTest>
#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>

#include <memory>

// The DraggableScrollableSheet under two fingers on a touchpad, which drag it in the source
// as a finger does (flutter 3.47.9: widgets/scroll_configuration.dart:33,
// gestures/monodrag.dart:441-448, 654-727). Qt hands them on as wheel events with a scroll
// phase, on macOS only; a Qt Quick test cannot make such events, so they are made here, with
// their phases and times, in the orders in which Qt's macOS plugin sends them and marked as it
// marks the events of a touchpad (Qt::MouseEventSynthesizedBySystem), which is what makes a
// Flickable take their pixels. The steps of the drag itself and the orders are in
// gesture/tst_touchpadpan.cpp.
//
// The room is 400 x 800: the size 0.5 is 400 px. Behind the sheet lies a MouseArea that
// counts the wheel events that come to it (wheels).
class tst_DraggableSheetTouchpad : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();
    void panMovesTheSheet();
    void mouseWheelDoesNothing();
    void panAboveTheChild();
    void snapAfterAFastPan();
    void snapAfterAFastPanWithALateMomentum();
    void panShrinksTheSheetBelowTheCursor();
    void snapAfterARest();
    void panHoldsASnap();
    void listKeepsThePan();
    void listWithNothingToScroll();

private:
    void load(const QByteArray &sheet);
    bool wheel(qreal y, int dy, Qt::ScrollPhase phase, quint64 time);
    qreal pixels() const { return m_sheet->property("pixels").toReal(); }
    qreal size() const { return m_sheet->property("size").toReal(); }
    int wheels() const { return m_view->rootObject()->property("wheels").toInt(); }

    std::unique_ptr<QQuickView> m_view;
    QObject *m_sheet = nullptr;
};

static const QPointingDevice *touchpad()
{
    static const QPointingDevice device(QStringLiteral("test touchpad"), 4712,
                                        QInputDevice::DeviceType::TouchPad,
                                        QPointingDevice::PointerType::Finger,
                                        QInputDevice::Capability::Position
                                                | QInputDevice::Capability::PixelScroll,
                                        2, 1);
    return &device;
}

// A room with the given sheet, whose id is sheet
void tst_DraggableSheetTouchpad::load(const QByteArray &sheet)
{
    m_view = std::make_unique<QQuickView>();
    QQmlComponent component(m_view->engine());
    component.setData("import QtQuick\nimport Material3\nItem { width: 400; height: 800\n"
                      "property alias sheet: sheet\nproperty int wheels: 0\n"
                      "MouseArea { anchors.fill: parent; onWheel: ++parent.wheels }\n"
                              + sheet + " }",
                      QUrl());
    auto *root = qobject_cast<QQuickItem *>(component.create());
    QVERIFY2(root, qPrintable(component.errorString()));
    m_view->setContent(QUrl(), nullptr, root);
    m_view->resize(400, 800);
    m_view->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_view.get()));
    m_sheet = root->property("sheet").value<QObject *>();
    QVERIFY(m_sheet);
}

void tst_DraggableSheetTouchpad::cleanup()
{
    m_view.reset();
    m_sheet = nullptr;
}

// A wheel event at (200, y) of the window; whether it was accepted
bool tst_DraggableSheetTouchpad::wheel(qreal y, int dy, Qt::ScrollPhase phase, quint64 time)
{
    const QPointF position(200, y);
    QWheelEvent event(position, m_view->mapToGlobal(position), QPoint(0, dy), QPoint(0, dy * 2),
                      Qt::NoButton, Qt::NoModifier, phase, false,
                      Qt::MouseEventSynthesizedBySystem, touchpad());
    event.setTimestamp(time);
    event.ignore();
    QCoreApplication::sendEvent(m_view.get(), &event);
    return event.isAccepted();
}

static QByteArray plainSheet(const QByteArray &properties = {})
{
    return "DraggableScrollableSheet { id: sheet; anchors.fill: parent; " + properties
            + "\nRectangle { width: sheet.availableWidth; height: sheet.availableHeight;"
              " color: \"steelblue\" } }";
}

static QByteArray listSheet(int rows)
{
    return "property alias list: list\n"
           "DraggableScrollableSheet { id: sheet; anchors.fill: parent\n"
           "ListView { id: list; width: sheet.availableWidth; height: sheet.availableHeight\n"
           "model: "
            + QByteArray::number(rows)
            + "; delegate: Item { width: 400; height: 48 } } }";
}

// The sheet follows the fingers once they have gone 18 px, between its ends
void tst_DraggableSheetTouchpad::panMovesTheSheet()
{
    load(plainSheet());
    QCOMPARE(pixels(), 400.0);
    QVERIFY(wheel(600, 0, Qt::ScrollBegin, 1000));
    wheel(600, -10, Qt::ScrollUpdate, 1010);
    QCOMPARE(pixels(), 400.0);
    // begins the drag and is not counted
    wheel(600, -10, Qt::ScrollUpdate, 1020);
    QCOMPARE(pixels(), 400.0);
    // fingers upward, a negative delta: the sheet grows
    wheel(600, -30, Qt::ScrollUpdate, 1030);
    QCOMPARE(pixels(), 430.0);
    wheel(600, 100, Qt::ScrollUpdate, 1040);
    QCOMPARE(pixels(), 330.0);
    wheel(600, 300, Qt::ScrollUpdate, 1050);
    QCOMPARE(pixels(), 200.0);
    wheel(600, -10, Qt::ScrollUpdate, 1060);
    QCOMPARE(pixels(), 210.0);
    // the fingers lift in the move: the system's momentum moves nothing
    QVERIFY(wheel(600, -40, Qt::ScrollMomentum, 1070));
    QVERIFY(wheel(600, -30, Qt::ScrollMomentum, 1080));
    QVERIFY(wheel(600, 0, Qt::ScrollEnd, 1500));
    QTest::qWait(100);
    QCOMPARE(pixels(), 210.0);
    QCOMPARE(wheels(), 0);
}

// A wheel without a phase scrolls a list in the source and never the sheet (flutter 3.47.9:
// widgets/scrollable.dart:954-965)
void tst_DraggableSheetTouchpad::mouseWheelDoesNothing()
{
    load(plainSheet("snap: true"));
    for (int i = 0; i < 5; ++i)
        wheel(600, -120, Qt::NoScrollPhase, 1000 + 10 * i);
    QTest::qWait(100);
    QCOMPARE(size(), 0.5);
    QCOMPARE(wheels(), 5);
}

void tst_DraggableSheetTouchpad::panAboveTheChild()
{
    load(plainSheet());
    wheel(200, 0, Qt::ScrollBegin, 1000);
    wheel(200, -40, Qt::ScrollUpdate, 1010);
    wheel(200, -40, Qt::ScrollUpdate, 1020);
    QCOMPARE(size(), 0.5);
    QCOMPARE(wheels(), 3);
}

// Fingers that lift in the move send the sheet to the next snap size in their direction, at
// the lift: Qt sends the end of the scroll only when the system's momentum has died out,
// seconds later, and the momentum's first event as one more update
void tst_DraggableSheetTouchpad::snapAfterAFastPan()
{
    load(plainSheet("snap: true; snapSizes: [0.5]"));
    wheel(600, 0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, -10, Qt::ScrollUpdate, 1000 + 10 * i);
    QCOMPARE(pixels(), 460.0);
    wheel(600, -10, Qt::ScrollUpdate, 1088);
    wheel(600, -9, Qt::ScrollMomentum, 1096);
    // no end yet, and the momentum goes on
    for (int i = 1; i <= 5; ++i)
        QVERIFY(wheel(600, -9, Qt::ScrollMomentum, 1096 + 8 * i));
    QTRY_COMPARE(size(), 1.0);
    QVERIFY(wheel(600, 0, Qt::ScrollEnd, 2500));
    QCOMPARE(size(), 1.0);

    wheel(600, 0, Qt::ScrollBegin, 3000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, 10, Qt::ScrollUpdate, 3000 + 10 * i);
    wheel(600, 10, Qt::ScrollUpdate, 3088);
    wheel(600, 9, Qt::ScrollMomentum, 3096);
    QTRY_COMPARE(size(), 0.5);
    wheel(600, 0, Qt::ScrollEnd, 4500);
    QCOMPARE(size(), 0.5);
    QCOMPARE(wheels(), 0);
}

// The same when Qt does not see the momentum coming: the end comes at the lift, and the
// momentum begins anew. It does not hold the snap as fingers that come down would.
void tst_DraggableSheetTouchpad::snapAfterAFastPanWithALateMomentum()
{
    load(plainSheet("snap: true; snapAnimationDuration: 400"));
    wheel(600, 0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, -10, Qt::ScrollUpdate, 1000 + 10 * i);
    wheel(600, 0, Qt::ScrollEnd, 1085);
    QVERIFY(wheel(600, -10, Qt::ScrollBegin, 1088));
    for (int i = 1; i <= 5; ++i)
        QVERIFY(wheel(600, -9, Qt::ScrollMomentum, 1088 + 8 * i));
    QTRY_COMPARE(size(), 1.0);
    QVERIFY(wheel(600, 0, Qt::ScrollEnd, 2500));
    QCOMPARE(wheels(), 0);
}

// The cursor stands still while the sheet's top goes down past it: the pan stays the
// sheet's to its end, the page behind hears nothing of it or of its momentum, and the
// sheet snaps. The cursor is at 500, 100 px below the top of the sheet.
void tst_DraggableSheetTouchpad::panShrinksTheSheetBelowTheCursor()
{
    load(plainSheet("snap: true; snapSizes: [0.5]"));
    QVERIFY(wheel(500, 0, Qt::ScrollBegin, 1000));
    wheel(500, 10, Qt::ScrollUpdate, 1010);
    wheel(500, 10, Qt::ScrollUpdate, 1020);
    for (int i = 3; i <= 20; ++i)
        QVERIFY(wheel(500, 10, Qt::ScrollUpdate, 1000 + 10 * i));
    // 180 px down: the sheet's top is at 580
    QCOMPARE(pixels(), 220.0);
    QVERIFY(wheel(500, 10, Qt::ScrollUpdate, 1208));
    QVERIFY(wheel(500, 9, Qt::ScrollMomentum, 1216));
    QVERIFY(wheel(500, 8, Qt::ScrollMomentum, 1224));
    QTRY_COMPARE(size(), 0.25);
    QVERIFY(wheel(500, 0, Qt::ScrollEnd, 2500));
    QCOMPARE(wheels(), 0);
    // the next pan there is the page's
    wheel(500, 0, Qt::ScrollBegin, 3000);
    wheel(500, 10, Qt::ScrollUpdate, 3010);
    wheel(500, 0, Qt::ScrollEnd, 3100);
    QCOMPARE(wheels(), 3);
    QCOMPARE(size(), 0.25);
    // and one on the sheet moves it again
    QVERIFY(wheel(700, 0, Qt::ScrollBegin, 4000));
    for (int i = 1; i <= 4; ++i)
        wheel(700, -10, Qt::ScrollUpdate, 4000 + 10 * i);
    QCOMPARE(pixels(), 220.0);
    wheel(700, 0, Qt::ScrollEnd, 4200);
    QTRY_COMPARE(size(), 0.25);
}

// Fingers that rest before they lift send it to the nearer one
void tst_DraggableSheetTouchpad::snapAfterARest()
{
    load(plainSheet("snap: true; snapSizes: [0.5]"));
    wheel(600, 0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, -10, Qt::ScrollUpdate, 1000 + 10 * i);
    QCOMPARE(pixels(), 460.0);
    wheel(600, 0, Qt::ScrollEnd, 1200);
    QVERIFY(size() != 0.5);
    QTRY_COMPARE(size(), 0.5);
}

// Fingers that come down hold a snap, and lifting them without a drag lets the sheet snap
// again (flutter 3.47.9: widgets/scrollable.dart:863-866, 895-909)
void tst_DraggableSheetTouchpad::panHoldsASnap()
{
    load(plainSheet("snap: true; snapAnimationDuration: 3000"));
    wheel(600, 0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, -40, Qt::ScrollUpdate, 1000 + 10 * i);
    wheel(600, 0, Qt::ScrollEnd, 1085);
    QTest::qWait(100);
    QVERIFY(wheel(600, 0, Qt::ScrollBegin, 2000));
    const qreal held = size();
    QVERIFY(held > 0.5 && held < 1.0);
    QTest::qWait(150);
    QCOMPARE(size(), held);
    wheel(600, 0, Qt::ScrollEnd, 2200);
    QTest::qWait(100);
    QVERIFY(size() > held);
}

// A pan over a Flickable in the sheet that can scroll is the Flickable's
void tst_DraggableSheetTouchpad::listKeepsThePan()
{
    load(listSheet(40));
    QQuickItem *list = m_view->rootObject()->property("list").value<QQuickItem *>();
    QVERIFY(list);
    // fingers downward in the middle of the list: it scrolls back, and the sheet, which
    // would shrink, stays
    list->setProperty("contentY", 500.0);
    wheel(600, 0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        QVERIFY(wheel(600, 10, Qt::ScrollUpdate, 1000 + 10 * i));
    wheel(600, 0, Qt::ScrollEnd, 1085);
    QCOMPARE(size(), 0.5);
    QTRY_VERIFY(list->property("contentY").toReal() < 500.0);
    // and upward
    wheel(600, 0, Qt::ScrollBegin, 3000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, -10, Qt::ScrollUpdate, 3000 + 10 * i);
    wheel(600, 0, Qt::ScrollEnd, 3085);
    QCOMPARE(size(), 0.5);
}

// One with nothing to scroll leaves it to the sheet
void tst_DraggableSheetTouchpad::listWithNothingToScroll()
{
    load(listSheet(3));
    wheel(600, 0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        wheel(600, -10, Qt::ScrollUpdate, 1000 + 10 * i);
    wheel(600, 0, Qt::ScrollEnd, 1200);
    QCOMPARE(pixels(), 460.0);
}

QTEST_MAIN(tst_DraggableSheetTouchpad)
#include "tst_draggablesheettouchpad.moc"
