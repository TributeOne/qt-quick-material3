// SPDX-License-Identifier: BSD-3-Clause
#include "reveal/reveal.h"
#include "viewinsets/viewinsets.h"

#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>

#include <memory>

using Material3::Reveal;
using Material3::ViewInsets;

// The arithmetic of bringing a part of a Flickable into view, as functions and through the
// singleton Reveal. The expected places follow from the source: the nearest of the two
// ends, or none when the part lies between them (flutter 3.47.9: rendering/viewport.dart:
// 345-381, 1482-1520), bounded by what can be scrolled to (widgets/scroll_position.dart:
// 962-970).
class tst_Reveal : public QObject
{
    Q_OBJECT

private slots:
    void nearest_data();
    void nearest();
    void shownHeight_data();
    void shownHeight();
    void offsetInAFlickable();
    void offsetBelowATopMargin_data();
    void offsetBelowATopMargin();
    void offsetBelowACover_data();
    void offsetBelowACover();
    void coverOfNoFlickable_data();
    void coverOfNoFlickable();
    void offsetOfNoFlickable();
    void offsetFromQml();
};

void tst_Reveal::nearest_data()
{
    QTest::addColumn<qreal>("contentY");
    QTest::addColumn<qreal>("shown");
    QTest::addColumn<qreal>("top");
    QTest::addColumn<qreal>("bottom");
    QTest::addColumn<qreal>("first");
    QTest::addColumn<qreal>("last");
    QTest::addColumn<qreal>("expected");

    QTest::newRow("shows") << 100.0 << 300.0 << 150.0 << 200.0 << 0.0 << 900.0 << 100.0;
    QTest::newRow("at the upper edge")
            << 100.0 << 300.0 << 100.0 << 200.0 << 0.0 << 900.0 << 100.0;
    QTest::newRow("at the lower edge")
            << 100.0 << 300.0 << 350.0 << 400.0 << 0.0 << 900.0 << 100.0;
    QTest::newRow("above") << 100.0 << 300.0 << 60.0 << 110.0 << 0.0 << 900.0 << 60.0;
    QTest::newRow("below") << 100.0 << 300.0 << 380.0 << 430.5 << 0.0 << 900.0 << 130.5;
    QTest::newRow("first bounds") << 100.0 << 300.0 << -15.0 << 40.0 << 0.0 << 900.0 << 0.0;
    QTest::newRow("a top margin") << 100.0 << 300.0 << -15.0 << 40.0 << -30.0 << 900.0 << -15.0;
    QTest::newRow("last bounds") << 100.0 << 300.0 << 800.0 << 850.0 << 0.0 << 500.0 << 500.0;
    QTest::newRow("nothing to scroll") << 0.0 << 300.0 << 380.0 << 430.0 << 0.0 << -200.0 << 0.0;
    // a view beyond its bounds (a pull at its end) stays there while the part shows
    QTest::newRow("beyond, shows") << -50.0 << 300.0 << 0.0 << 40.0 << 0.0 << 900.0 << -50.0;
    // higher than what shows: the nearer end (viewport.dart:369-381)
    QTest::newRow("too high, from above")
            << 0.0 << 50.0 << 100.0 << 164.0 << 0.0 << 900.0 << 100.0;
    QTest::newRow("too high, from below")
            << 500.0 << 50.0 << 100.0 << 164.0 << 0.0 << 900.0 << 114.0;
    QTest::newRow("too high, fills the view")
            << 107.0 << 50.0 << 100.0 << 164.0 << 0.0 << 900.0 << 107.0;
}

void tst_Reveal::nearest()
{
    QFETCH(qreal, contentY);
    QFETCH(qreal, shown);
    QFETCH(qreal, top);
    QFETCH(qreal, bottom);
    QFETCH(qreal, first);
    QFETCH(qreal, last);
    QTEST(Reveal::nearest(contentY, shown, top, bottom, first, last), "expected");
}

void tst_Reveal::shownHeight_data()
{
    QTest::addColumn<qreal>("bottomMargin");
    QTest::addColumn<qreal>("keyboardPart");
    QTest::addColumn<qreal>("expected");

    QTest::newRow("nothing covered") << 0.0 << 0.0 << 400.0;
    QTest::newRow("margin") << 34.0 << 0.0 << 366.0;
    QTest::newRow("keyboard") << 0.0 << 150.0 << 250.0;
    // the larger one, never both
    QTest::newRow("margin for the keyboard") << 150.0 << 150.0 << 250.0;
    QTest::newRow("larger margin") << 180.0 << 150.0 << 220.0;
    QTest::newRow("larger keyboard") << 34.0 << 150.0 << 250.0;
    QTest::newRow("negative margin") << -10.0 << 0.0 << 400.0;
    QTest::newRow("all covered") << 0.0 << 400.0 << 400.0;
}

void tst_Reveal::shownHeight()
{
    QFETCH(qreal, bottomMargin);
    QFETCH(qreal, keyboardPart);
    QTEST(Reveal::shownHeight(400, bottomMargin, keyboardPart), "expected");
}

// A window of 600 with a Flickable from 100 to 500 in it
static std::unique_ptr<QQuickItem> makeScene(QQuickView &view, const QByteArray &type)
{
    QQmlComponent component(view.engine());
    component.setData("import QtQuick\nimport Material3\nItem { width: 300; height: 600\n"
                      "function place(top, bottom) { return Reveal.offset(view, top, bottom) }\n"
                              + type
                              + " { id: view; objectName: \"view\"; y: 100; width: 300;"
                                " height: 400; } }",
                      QUrl());
    std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
    if (!root) {
        qWarning().noquote() << component.errorString();
        return root;
    }
    view.resize(300, 600);
    view.contentItem()->setSize(QSizeF(300, 600));
    root->setParentItem(view.contentItem());
    return root;
}

void tst_Reveal::offsetInAFlickable()
{
    QQuickView view;
    const auto root = makeScene(view, "Flickable");
    QVERIFY(root);
    auto *flickable = root->findChild<QQuickItem *>(QStringLiteral("view"));
    flickable->setProperty("contentHeight", 1000);

    QCOMPARE(Reveal::keyboardPart(flickable, 0), 0.0);
    QCOMPARE(Reveal::keyboardPart(flickable, 80), 0.0); // ends above it
    QCOMPARE(Reveal::keyboardPart(flickable, 250), 150.0);

    QCOMPARE(Reveal::offset(flickable, 380, 400, 0), 0.0);
    QCOMPARE(Reveal::offset(flickable, 380, 420, 0), 20.0);
    QCOMPARE(Reveal::offset(flickable, 380, 420, 80), 20.0);
    QCOMPARE(Reveal::offset(flickable, 380, 420, 250), 170.0);
    // 600 is the end of the content without a margin, 750 with one
    QCOMPARE(Reveal::offset(flickable, 960, 1000, 250), 600.0);
    flickable->setProperty("bottomMargin", 150);
    QCOMPARE(Reveal::offset(flickable, 960, 1000, 250), 750.0);
    QCOMPARE(Reveal::offset(flickable, 380, 420, 250), 170.0);
    // a window without a keyboard: what the margin covers does not show either
    QCOMPARE(Reveal::offset(flickable, 380, 420, 0), 170.0);

    // a list that does not begin at 0: what its top margin covers does not show, so the part
    // stands below it as far as the list goes
    flickable->setProperty("bottomMargin", 0);
    flickable->setProperty("topMargin", 30);
    flickable->setProperty("contentY", 200);
    QCOMPARE(Reveal::offset(flickable, -25, 20, 0), -30.0);
    QCOMPARE(Reveal::offset(flickable, -45, 20, 0), -30.0);
}

void tst_Reveal::offsetBelowATopMargin_data()
{
    QTest::addColumn<qreal>("topMargin");
    QTest::addColumn<qreal>("bottomMargin");
    QTest::addColumn<qreal>("contentY");
    QTest::addColumn<qreal>("top");
    QTest::addColumn<qreal>("bottom");
    QTest::addColumn<qreal>("expected");

    QTest::newRow("no margin, above") << 0.0 << 0.0 << 500.0 << 100.0 << 140.0 << 100.0;
    QTest::newRow("no margin, at the edge") << 0.0 << 0.0 << 500.0 << 500.0 << 540.0 << 500.0;
    QTest::newRow("above") << 60.0 << 0.0 << 500.0 << 100.0 << 140.0 << 40.0;
    QTest::newRow("under the margin") << 60.0 << 0.0 << 500.0 << 510.0 << 550.0 << 450.0;
    QTest::newRow("partly under it") << 60.0 << 0.0 << 500.0 << 540.0 << 580.0 << 480.0;
    QTest::newRow("right below it") << 60.0 << 0.0 << 500.0 << 560.0 << 600.0 << 500.0;
    QTest::newRow("below the view") << 60.0 << 0.0 << 0.0 << 400.0 << 440.0 << 40.0;
    QTest::newRow("at the begin") << 60.0 << 0.0 << 500.0 << 0.0 << 40.0 << -60.0;
    QTest::newRow("at the begin, shows") << 60.0 << 0.0 << -60.0 << 0.0 << 40.0 << -60.0;
    // 200 show between the margins, from 60 to 260, and the part is 300 high: the nearer end
    QTest::newRow("too high, from above") << 60.0 << 140.0 << 0.0 << 300.0 << 600.0 << 240.0;
    QTest::newRow("too high, from below") << 60.0 << 140.0 << 500.0 << 300.0 << 600.0 << 340.0;
    QTest::newRow("too high, fills the room") << 60.0 << 140.0 << 290.0 << 300.0 << 600.0 << 290.0;
    // nothing would show: as without the margin
    QTest::newRow("all covered") << 400.0 << 0.0 << 500.0 << 100.0 << 140.0 << 100.0;
    QTest::newRow("negative margin") << -10.0 << 0.0 << 500.0 << 100.0 << 140.0 << 100.0;
}

// What lies over the begin of a page, a bar say, is its top margin: the part comes out from
// under it
void tst_Reveal::offsetBelowATopMargin()
{
    QFETCH(qreal, topMargin);
    QFETCH(qreal, bottomMargin);
    QFETCH(qreal, contentY);
    QFETCH(qreal, top);
    QFETCH(qreal, bottom);

    QQuickView view;
    const auto root = makeScene(view, "Flickable");
    QVERIFY(root);
    auto *flickable = root->findChild<QQuickItem *>(QStringLiteral("view"));
    flickable->setProperty("contentHeight", 1000);
    flickable->setProperty("topMargin", topMargin);
    flickable->setProperty("bottomMargin", bottomMargin);
    flickable->setProperty("contentY", contentY);
    QTEST(Reveal::offset(flickable, top, bottom, 0), "expected");
}

void tst_Reveal::offsetBelowACover_data()
{
    QTest::addColumn<qreal>("cover");
    QTest::addColumn<qreal>("topMargin");
    QTest::addColumn<qreal>("top");
    QTest::addColumn<qreal>("expected");

    QTest::newRow("above") << 64.0 << 152.0 << 300.0 << 236.0;
    QTest::newRow("under it") << 64.0 << 152.0 << 540.0 << 476.0;
    QTest::newRow("right below it") << 64.0 << 152.0 << 564.0 << 500.0;
    QTest::newRow("below the view") << 64.0 << 152.0 << 900.0 << 540.0;
    QTest::newRow("at the begin") << 64.0 << 152.0 << 0.0 << -64.0;
    QTest::newRow("nothing stays") << 0.0 << 152.0 << 300.0 << 300.0;
    QTest::newRow("without a margin") << 64.0 << 0.0 << 300.0 << 236.0;
    // the margin covers all that shows, and the bar gets lower than that
    QTest::newRow("in a low view") << 64.0 << 400.0 << 300.0 << 236.0;
    // nothing would show: as without a cover
    QTest::newRow("all covered") << 400.0 << 400.0 << 300.0 << 300.0;
    QTest::newRow("negative") << -10.0 << 152.0 << 300.0 << 300.0;
}

// A bar that gets lower tells how much of it stays: that counts, and not the margin, until it is
// taken back
void tst_Reveal::offsetBelowACover()
{
    QFETCH(qreal, cover);
    QFETCH(qreal, topMargin);
    QFETCH(qreal, top);

    QQuickView view;
    const auto root = makeScene(view, "Flickable");
    QVERIFY(root);
    auto *flickable = root->findChild<QQuickItem *>(QStringLiteral("view"));
    flickable->setProperty("contentHeight", 1000);
    flickable->setProperty("topMargin", topMargin);
    flickable->setProperty("contentY", 500);
    const qreal before = Reveal::offset(flickable, top, top + 40, 0);
    Reveal::setCovered(flickable, 10);
    Reveal::setCovered(flickable, cover);
    QTEST(Reveal::offset(flickable, top, top + 40, 0), "expected");
    // what can be scrolled to stays the margin's
    QCOMPARE(Reveal::ends(flickable).first, -topMargin);
    Reveal::resetCovered(flickable);
    QCOMPARE(Reveal::offset(flickable, top, top + 40, 0), before);
}

void tst_Reveal::coverOfNoFlickable_data()
{
    QTest::addColumn<bool>("taken");

    QTest::newRow("told") << false;
    QTest::newRow("taken back") << true;
}

// A Flickable that is gone: nothing happens
void tst_Reveal::coverOfNoFlickable()
{
    QFETCH(bool, taken);
    if (taken)
        Reveal::resetCovered(nullptr);
    else
        Reveal::setCovered(nullptr, 64);
    QCOMPARE(Reveal::offset(nullptr, 380, 420, 0), 0.0);
}

void tst_Reveal::offsetOfNoFlickable()
{
    QQuickView view;
    const auto root = makeScene(view, "Item");
    QVERIFY(root);
    auto *item = root->findChild<QQuickItem *>(QStringLiteral("view"));
    QCOMPARE(Reveal::offset(item, 380, 420, 250), 0.0);
    QCOMPARE(Reveal::offset(nullptr, 380, 420, 250), 0.0);
}

// The singleton takes the keyboard from ViewInsets
void tst_Reveal::offsetFromQml()
{
    QQuickView view;
    const auto root = makeScene(view, "Flickable");
    QVERIFY(root);
    root->findChild<QQuickItem *>(QStringLiteral("view"))->setProperty("contentHeight", 1000);
    auto *insets = view.engine()->singletonInstance<ViewInsets *>("Material3", "ViewInsets");
    QVERIFY(insets);

    QVariant y;
    QVERIFY(QMetaObject::invokeMethod(root.get(), "place", Q_RETURN_ARG(QVariant, y),
                                      Q_ARG(QVariant, 380), Q_ARG(QVariant, 420)));
    QCOMPARE(y.toReal(), 20.0);
    insets->setBottom(250);
    QVERIFY(QMetaObject::invokeMethod(root.get(), "place", Q_RETURN_ARG(QVariant, y),
                                      Q_ARG(QVariant, 380), Q_ARG(QVariant, 420)));
    QCOMPARE(y.toReal(), 170.0);
}

QTEST_MAIN(tst_Reveal)

#include "tst_reveal.moc"
