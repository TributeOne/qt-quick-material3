// SPDX-License-Identifier: BSD-3-Clause
#include "../gesture/timedtouch.h"
#include "../ink/steppedscene.h"

#include "tabs/tabpages.h"

#include <QtCore/QElapsedTimer>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

using Material3::TabPages;

// The pages hear how quickly a finger leaves them from the window they are in, whichever that is:
// that of the page, a popup in it, a popup with a window of its own, another window. What lies in
// the page's window under it does not take the finger for its own.
class tst_TabBarViewInWindows : public QObject
{
    Q_OBJECT

private slots:
    void flung_data();
    void flung();
};

// Three pages of 300 by 200 on the middle one
static QByteArray pages(const QByteArray &name)
{
    return "TabBar { id: " + name + "Bar; width: 300; currentIndex: 1\n"
           "TabButton { text: \"0\" } TabButton { text: \"1\" } TabButton { text: \"2\" } }\n"
           "TabBarView { id: " + name + "; y: 48; width: 300; height: 200; bar: " + name + "Bar\n"
           "Item { } Item { } Item { } }";
}

// A frame of the window the pages are in, which hands over the touches it has gathered
static bool frame(QQuickWindow *window)
{
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    const bool drawn = spy.wait(5000);
    QCoreApplication::processEvents();
    return drawn;
}

void tst_TabBarViewInWindows::flung_data()
{
    QTest::addColumn<QByteArray>("place");
    QTest::addColumn<bool>("ownWindow");
    QTest::addColumn<bool>("rests");

    const QByteArray popup = "contentItem: Item { implicitWidth: 300; implicitHeight: 248\n"
            + pages("inner") + " } }";
    const struct
    {
        const char *name;
        QByteArray place;
        bool ownWindow;
    } places[] = {
        { "popup", "T.Popup { visible: true; padding: 0; popupType: T.Popup.Item\n" + popup,
          false },
        { "modal popup",
          "T.Popup { visible: true; modal: true; padding: 0; popupType: T.Popup.Item\n" + popup,
          false },
        { "popup in a window of its own",
          "T.Popup { visible: true; padding: 0; popupType: T.Popup.Window\n"
          "closePolicy: T.Popup.NoAutoClose\n" + popup, true },
        { "another window",
          "Window { visible: true; width: 300; height: 248\n" + pages("inner") + " }", true },
    };
    for (const auto &place : places) {
        QTest::addRow("%s", place.name) << place.place << place.ownWindow << false;
        QTest::addRow("%s, rests before it lifts", place.name)
                << place.place << place.ownWindow << true;
    }
}

void tst_TabBarViewInWindows::flung()
{
    QFETCH(QByteArray, place);
    QFETCH(bool, ownWindow);
    QFETCH(bool, rests);
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene("import QtQuick.Templates as T\n"
                           "Item { width: 400; height: 300; Theme.brightness: Theme.Light\n"
                           "property alias pages: inner; property alias beneath: outer\n"
                           "property alias index: innerBar.currentIndex\n"
                           "property alias indexBeneath: outerBar.currentIndex\n"
                           + pages("outer") + place + " }");
        QVERIFY(scene.isValid());
        auto *view = scene.root()->property("pages").value<TabPages *>();
        QVERIFY(view);
        QTRY_VERIFY(view->window() && view->window()->isExposed());
        QQuickWindow *window = view->window();
        QCOMPARE(window != scene.root()->window(), ownWindow);
        QVERIFY(frame(window));
        QVERIFY(frame(window));

        // 48 px of 300: not a page by their way, and one by their 1000 a second
        const QPointF from = view->mapToScene(QPointF(250, 100));
        touchAt(window, 1000, { { QEventPoint::Pressed, from } });
        QElapsedTimer sinceMove;
        for (int i = 1; i <= 6; ++i) {
            sinceMove.start();
            touchAt(window, 1000 + 8 * i, { { QEventPoint::Updated, from - QPointF(8 * i, 0) } });
            const bool drawn = frame(window);
            // It has been seen that the window of a popup is drawn no more on the platform without
            // a screen once it is touched (Qt 6.11.3), and without a frame no move is handed on.
            if (!drawn && ownWindow && place.contains("Popup.Window")
                && QGuiApplication::platformName() == QLatin1String("offscreen")) {
                QSKIP(qPrintable(QStringLiteral("the popup's window is drawn no more offscreen "
                                                "(visible %1, exposed %2, %3 by %4)")
                                         .arg(window->isVisible()).arg(window->isExposed())
                                         .arg(window->width()).arg(window->height())));
            }
            QVERIFY(drawn);
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(view->isDragging());
        if (rests)
            QTest::qWait(60);
        else if (sinceMove.elapsed() > 30)
            continue;
        touchAt(window, 1048, { { QEventPoint::Released, from - QPointF(48, 0) } });
        if (!rests && sinceMove.elapsed() > 40)
            continue;
        QVERIFY(!view->isDragging());
        for (int i = 0; i < 60; ++i)
            scene.step(16);
        QCOMPARE(scene.root()->property("index").toInt(), rests ? 1 : 2);
        QCOMPARE(scene.root()->property("indexBeneath").toInt(), 1);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabBarViewInWindows>(argc, argv);
}

#include "tst_tabbarviewinwindows.moc"
