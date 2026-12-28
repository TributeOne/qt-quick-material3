// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/countingdriver.h"

#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>
#include <QtGui/QGuiApplication>

#include <memory>

static CountingDriver *driver = nullptr;

// An icon that stands still asks for no frame, in an IconButton too: the window is asked for
// none (QEvent::UpdateRequest), and no animation runs, which would have it draw without being
// asked.
class tst_AnimatedIconIdle : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void standsStill_data();
    void standsStill();

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() == QEvent::UpdateRequest)
            ++m_requests;
        return QObject::eventFilter(object, event);
    }

private:
    int requestsIn(int milliseconds)
    {
        m_requests = 0;
        driver->ticks = 0;
        QTest::qWait(milliseconds);
        return m_requests + driver->ticks;
    }

    QQuickView m_view;
    int m_requests = 0;
};

void tst_AnimatedIconIdle::initTestCase()
{
    m_view.installEventFilter(this);
    m_view.resize(100, 100);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_AnimatedIconIdle::standsStill_data()
{
    QTest::addColumn<QByteArray>("code");
    const QByteArray icon = "AnimatedIcon { icon: AnimatedIcons.PlayPause; progress: root.goal\n"
                            "Behavior on progress { NumberAnimation { duration: 100 } } }";
    QTest::newRow("AnimatedIcon")
            << QByteArray("Item { id: root; property real goal: 0\n" + icon + " }");
    QTest::newRow("in an IconButton")
            << QByteArray("Item { id: root; property real goal: 0\n"
                          "IconButton { variant: IconButton.Filled; animatedIcon: "
                          + icon + " } }");
}

void tst_AnimatedIconIdle::standsStill()
{
    QFETCH(QByteArray, code);
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + code, QUrl());
    std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(root, qPrintable(component.errorString()));
    root->setParentItem(m_view.contentItem());
    QTest::qWait(150);
    QCOMPARE(requestsIn(200), 0);
    // on its way it asks for one after the other
    root->setProperty("goal", 1.0);
    QVERIFY(requestsIn(80) > 2);
    QTest::qWait(150);
    QCOMPARE(requestsIn(200), 0);
    // beyond the end what is drawn stays the same, though the progress moves on
    root->setProperty("goal", 1.5);
    QTest::qWait(30);
    root->setProperty("goal", 1.0);
    QTest::qWait(250);
    QCOMPARE(requestsIn(200), 0);
}

int main(int argc, char *argv[])
{
    // no window on the desktop
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QSG_RENDER_LOOP", "basic");
    QGuiApplication app(argc, argv);
    CountingDriver counting;
    counting.install();
    driver = &counting;
    tst_AnimatedIconIdle test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_animatediconidle.moc"
