// SPDX-License-Identifier: BSD-3-Clause
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>
#include <QtGui/QGuiApplication>
#include <QtCore/QAnimationDriver>
#include <QtCore/QTimer>

#include <memory>

// Qt's animations at their own pace, and how often they were moved. A window that draws with the
// graphics card draws a frame each time; the software renderer offscreen leaves out those in
// which nothing changed, so the frames alone would not tell.
class CountingDriver : public QAnimationDriver
{
public:
    CountingDriver()
    {
        m_timer.setInterval(8);
        connect(&m_timer, &QTimer::timeout, this, [this] {
            ++ticks;
            advance();
        });
        connect(this, &QAnimationDriver::started, &m_timer, qOverload<>(&QTimer::start));
        connect(this, &QAnimationDriver::stopped, &m_timer, &QTimer::stop);
    }

    int ticks = 0;

private:
    QTimer m_timer;
};

static CountingDriver *driver = nullptr;

// A scroll bar that is not seen, or stands still, asks for no frame: no animation runs, and the
// window draws nothing.
class tst_ScrollbarIdle : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init() { m_frames = 0; }
    void gone();
    void whileWaiting();
    void alwaysOn();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &code);
    // The frames and the steps of animations of the next so many milliseconds
    int framesIn(int milliseconds)
    {
        m_frames = 0;
        driver->ticks = 0;
        QTest::qWait(milliseconds);
        return m_frames + driver->ticks;
    }

    QQuickView m_view;
    int m_frames = 0;
};

void tst_ScrollbarIdle::initTestCase()
{
    connect(&m_view, &QQuickWindow::frameSwapped, this, [this] { ++m_frames; });
    m_view.resize(100, 400);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
    // what is counted is there: an animation that changes nothing one can see
    const auto running = create("Item { property real value; NumberAnimation on value { from: 0;"
                                " to: 1; duration: 1000; loops: -1 } }");
    QVERIFY(running);
    QVERIFY(framesIn(300) > 3);
}

std::unique_ptr<QQuickItem> tst_ScrollbarIdle::create(const QByteArray &code)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + code, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

static const QByteArray indicatorList =
        "Flickable { width: 100; height: 400; contentHeight: 1000\n"
        "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
        "ScrollIndicator.vertical: ScrollIndicator {} }";

static double opacityIn(const QQuickItem *list)
{
    for (const QQuickItem *child : list->childItems()) {
        if (const auto *look = child->property("background").value<QQuickItem *>())
            return look->opacity();
    }
    return -1.0;
}

void tst_ScrollbarIdle::gone()
{
    const auto list = create(indicatorList);
    QVERIFY(list);
    QTest::qWait(200);
    QCOMPARE(framesIn(300), 0);
    list->setProperty("contentY", 100);
    QTRY_COMPARE(opacityIn(list.get()), 1.0);
    QTRY_COMPARE(opacityIn(list.get()), 0.0);
    QTest::qWait(100);
    QCOMPARE(framesIn(700), 0);
}

// The wait until the bar goes is a pause, for which Qt stops its animation driver
void tst_ScrollbarIdle::whileWaiting()
{
    const auto list = create(indicatorList);
    QVERIFY(list);
    QTest::qWait(200);
    list->setProperty("contentY", 100);
    QTRY_COMPARE(opacityIn(list.get()), 1.0);
    QTest::qWait(30);
    QCOMPARE(framesIn(150), 0);
    QCOMPARE(opacityIn(list.get()), 1.0);
    QTRY_COMPARE(opacityIn(list.get()), 0.0);
}

// A bar that stays, with its track, stands still
void tst_ScrollbarIdle::alwaysOn()
{
    const auto list = create("Flickable { width: 100; height: 400; contentHeight: 1000\n"
                             "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                             "ScrollBar.vertical: ScrollBar { policy: ScrollBar.AlwaysOn\n"
                             "trackVisibility: true } }");
    QVERIFY(list);
    QTRY_COMPARE(opacityIn(list.get()), 1.0);
    QTest::qWait(100);
    QCOMPARE(framesIn(700), 0);
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    CountingDriver counting;
    counting.install();
    driver = &counting;
    tst_ScrollbarIdle test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_idle.moc"
