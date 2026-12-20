// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QScreen>
#include <QtQuick/QQuickWindow>
#include <QtCore/QProcess>
#include <QtCore/QProcessEnvironment>
#include <QtTest/QSignalSpy>

#include <algorithm>
#include <cmath>
#include <cstdio>

// A reveal layout's buttons while the content moves by a third of a logical pixel at a time,
// from closed past the open place to the full swipe and the overshoot beyond it: where each
// button is (its slot, the control's x and width), what of it is drawn (its background, the
// control moved in by its insets) and where its icon is. The row sets the layout as wide as
// the content has moved (SwipeableListItem.qml), so the test sets that width itself.
//
// The places depend on the device pixel ratio (SwipeMotion::childPlaces puts the edges on
// whole device pixels), so the program runs once at each of the ratios 1, 2 and 3: started
// without the variable MATERIAL3_SWEEP_TEST_RATIO it starts itself three times, with that
// variable and with QT_SCALE_FACTOR set so that the screen's ratio times the factor is the
// wanted one, and fails when one of them fails. Each run checks that its window got that
// ratio.
static const char ratioVariable[] = "MATERIAL3_SWEEP_TEST_RATIO";

class tst_RevealSweep : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void sweep_data();
    void sweep();
    void heightSweep();
    void tapAtTheSlotEdgePresses_data();
    void tapAtTheSlotEdgePresses();
};

static int wantedRatio()
{
    return qEnvironmentVariableIntValue(ratioVariable);
}

// A layout alone, as the row sets it: its content 400 wide, Indirect. The app's buttons are
// those of the README's example (implicitWidth 64, 2 at each side, its icons); the default
// ones have IconButton's own size.
static QByteArray layoutQml(const QByteArray &platform, bool start, int count, bool appWidth,
                            int height = 68)
{
    static const char *const variants[] = { "Filled", "FilledTonal", "FilledTonal" };
    static const char *const icons[] = { "playlist_play", "queue_music", "add" };
    QByteArray buttons;
    for (int i = 0; i < count; ++i) {
        buttons += "IconButton { objectName: \"b" + QByteArray::number(i)
                + "\"; variant: IconButton." + variants[i] + "; icon.name: \"" + icons[i]
                + "\"\n";
        if (appWidth)
            buttons += "implicitWidth: 64; Layout.leftMargin: 2; Layout.rightMargin: 2\n";
        buttons += "}\n";
    }
    return "import QtQuick.Layouts\n"
           "Item { width: 420; height: 100; Theme.platform: Theme."
            + platform
            + "\n"
              "ListItemRevealLayout { objectName: \"layout\"; fullWidth: 400; height: "
            + QByteArray::number(height)
            + "\n"
              "primaryActionSwipeMode: ListItemRevealLayout.Indirect\n"
              "primaryFirst: "
            + (start ? "true" : "false") + "\n" + buttons + "} }";
}

struct Place
{
    qreal slotX;
    qreal slotWidth;
    qreal drawnX;
    qreal drawnWidth;
    // the icon's middle less the button's, in the button
    qreal iconOffset;
    // whether the icon is seen in the middle: it is drawn, and the button is at least as wide
    // as its paddings (in a narrower one the room inside them is 0 wide, at the left padding)
    bool iconJudged;
};

static Place placeOf(QQuickItem *button)
{
    const qreal left = button->property("leftInset").toReal();
    const qreal right = button->property("rightInset").toReal();
    const auto *icon = button->property("iconItem").value<QQuickItem *>();
    const qreal iconMiddle = icon
            ? icon->mapToItem(button, QPointF(icon->width() / 2, 0)).x()
            : button->width() / 2;
    const qreal paddings = button->property("leftPadding").toReal()
            + button->property("rightPadding").toReal();
    return { button->x(),
             button->width(),
             button->x() + left,
             button->width() - left - right,
             iconMiddle - button->width() / 2,
             icon && icon->opacity() > 0.0 && button->width() >= paddings };
}

void tst_RevealSweep::initTestCase()
{
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    QCOMPARE(scene.root()->window()->effectiveDevicePixelRatio(), qreal(wantedRatio()));
}

void tst_RevealSweep::sweep_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("start");
    QTest::addColumn<int>("count");
    QTest::addColumn<bool>("appWidth");
    for (const QByteArray platform : { QByteArray("IOS"), QByteArray("MacOS") }) {
        for (const bool start : { true, false }) {
            for (const int count : { 1, 2, 3 }) {
                for (const bool appWidth : { true, false }) {
                    QTest::addRow("%s, %s, %d, %s", platform.constData(),
                                  start ? "start" : "end", count, appWidth ? "64" : "default")
                            << platform << start << count << appWidth;
                }
            }
        }
    }
}

// From 0 to the drag's end (the full swipe plus 16) in steps of a third. The original has two
// measures, the share up to intrinsic + 16 and the primary button's growth beyond it
// (ListItemRevealLayout.java:129-135); between them its places jump, and that step is not
// judged. Within each measure, at every step:
// - every edge, of a slot and of a drawn background, is on a whole device pixel;
// - drawn is the slot: the layout gives its buttons no insets;
// - the icon's middle is the button's, within half a device pixel, where the icon is drawn
//   and the button is at least as wide as its paddings;
// - within the share, an edge or a width moves by at most one device pixel (the content moves
//   by at most one, a third of a logical pixel), and nothing goes back: no edge of a button,
//   no gap between two buttons, not the room before the first one nor the room after the last
//   one up to the strip's end. The sweep only grows the offset; the places are a function of
//   it, so nothing grows either while it shrinks;
// - the room before the first button and after the last one is that of the original's sizes
//   (max(6, width * share), margins * min(share, 1), ListItemRevealLayout.java:140-173,
//   328-345), within half a device pixel, where the strip ends at the original's sizes added
//   up and rounded to the device pixels: at the content, while no button is at its smallest;
// - beyond, the primary button grows faster than the content moves, by the original's ratio
//   (rest - width) / (full - intrinsic) (:289-309): while the content moves by a device pixel
//   (the layout follows its place on the device pixels, so a step of the sweep moves it by
//   one or by none), an edge moves by at most that ratio (1 at least) times a device pixel,
//   plus one, and a width or a gap, the distance between two edges that are each rounded, by
//   at most that plus two.
// At open every place is the original's: the children at their own widths, one after the
// other with their margins. Each run prints the places at open and at the drag's end, and the
// places around the first failure of each kind.
void tst_RevealSweep::sweep()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, start);
    QFETCH(int, count);
    QFETCH(bool, appWidth);
    SteppedScene scene(layoutQml(platform, start, count, appWidth));
    QVERIFY(scene.isValid());
    QQuickItem *layout = scene.find(QStringLiteral("layout"));
    QVERIFY(layout);
    QList<QQuickItem *> buttons;
    for (int i = 0; i < count; ++i) {
        buttons << scene.find(QStringLiteral("b%1").arg(i));
        QVERIFY(buttons.last());
    }
    const qreal ratio = layout->window()->effectiveDevicePixelRatio();
    const qreal pixel = 1.0 / ratio;
    const qreal intrinsic = layout->property("intrinsicWidth").toReal();
    const qreal shareEnd = intrinsic + 16.0;
    const qreal step = 1.0 / 3.0;
    const int steps = int(std::lround(416.0 / step));
    // the children's own widths and margins, as the test made them
    const qreal ownWidth = buttons.first()->implicitWidth();
    const qreal margin = appWidth ? 2.0 : 0.0;
    const int primary = start ? 0 : count - 1;
    const qreal rest = 400.0 - count * 2 * margin - (count - 1) * 6.0;
    const qreal beyondRate =
            std::max({ 1.0, (rest - ownWidth) / (400.0 - intrinsic),
                       (std::max(ownWidth, 6.0) - 6.0) / (400.0 - intrinsic) });

    QList<qreal> offsets;
    QList<QList<Place>> series;
    for (int k = 0; k <= steps; ++k) {
        const qreal offset = k * step;
        layout->setWidth(offset);
        QList<Place> places;
        for (QQuickItem *button : std::as_const(buttons))
            places << placeOf(button);
        offsets << offset;
        series << places;
    }

    const auto row = [&](qsizetype k) {
        QString line = QStringLiteral("offset %1 (%2 device px):")
                               .arg(offsets.at(k), 0, 'f', 3)
                               .arg(offsets.at(k) * ratio, 0, 'f', 1);
        for (qsizetype i = 0; i < count; ++i) {
            const Place &p = series.at(k).at(i);
            line += QStringLiteral(" | b%1 slot %2..%3 drawn %4..%5 icon %6")
                            .arg(i)
                            .arg(p.slotX * ratio, 0, 'f', 1)
                            .arg((p.slotX + p.slotWidth) * ratio, 0, 'f', 1)
                            .arg(p.drawnX * ratio, 0, 'f', 1)
                            .arg((p.drawnX + p.drawnWidth) * ratio, 0, 'f', 1)
                            .arg(p.iconOffset * ratio, 0, 'f', 2);
        }
        return line;
    };
    const auto around = [&](qsizetype k) {
        for (qsizetype j = std::max<qsizetype>(0, k - 4); j <= std::min(offsets.size() - 1, k + 4);
             ++j)
            qInfo().noquote() << (j == k ? "->" : "  ") << row(j);
    };
    qInfo().noquote() << "dpr" << ratio << "intrinsic" << intrinsic;
    for (qsizetype k = 0; k < offsets.size(); ++k) {
        if (std::abs(offsets.at(k) - intrinsic) < 1e-6) {
            qInfo().noquote() << "open:" << row(k);
            // the original's places at open
            qreal x = 0.0;
            for (qsizetype i = 0; i < count; ++i) {
                x += margin;
                const Place &p = series.at(k).at(i);
                QCOMPARE(p.slotX, x);
                QCOMPARE(p.slotWidth, ownWidth);
                QCOMPARE(p.drawnX, x);
                QCOMPARE(p.drawnWidth, ownWidth);
                x += ownWidth + margin;
            }
        }
    }
    qInfo().noquote() << "end:" << row(offsets.size() - 1);

    QStringList failures;
    QList<QString> kinds;
    const auto fail = [&](qsizetype k, qsizetype i, const QString &what, qreal by) {
        const QString failure = QStringLiteral("button %1, offset %2, dpr %3: %4 by %5")
                                        .arg(i)
                                        .arg(offsets.at(k), 0, 'f', 3)
                                        .arg(ratio)
                                        .arg(what)
                                        .arg(by * ratio, 0, 'f', 3);
        if (!kinds.contains(what)) {
            kinds << what;
            qInfo().noquote() << failure << "(device px)";
            around(k);
        }
        failures << failure;
    };
    const auto onPixel = [ratio](qreal value) {
        return std::abs(value * ratio - std::round(value * ratio)) < 1e-6;
    };

    // the original's sizes, unrounded, within the share: the room before the first button,
    // after the last one, and the strip's end, the sizes added up and rounded
    // the content's place on the device pixels, where the layout lays out
    const auto placeOf = [ratio](qreal offset) { return std::round(offset * ratio) / ratio; };
    const auto marginShare = [&](qreal offset) {
        return std::min(placeOf(offset) / intrinsic, 1.0);
    };
    const auto before = [&](qreal offset) { return margin * marginShare(offset); };
    const auto trailing = [&](qreal offset) { return margin * marginShare(offset); };
    // while no button is at its smallest (6), the strip ends at the content
    const auto stripEnd = [&](qreal offset) { return placeOf(offset); };

    for (qsizetype k = 0; k < offsets.size(); ++k) {
        const qreal offset = offsets.at(k);
        const bool shareNow = placeOf(offset) <= shareEnd + 1e-9;
        const bool unclamped = ownWidth * placeOf(offset) / intrinsic >= 6.0;
        for (qsizetype i = 0; i < count; ++i) {
            const Place &b = series.at(k).at(i);
            if (!onPixel(b.slotX) || !onPixel(b.slotX + b.slotWidth))
                fail(k, i, QStringLiteral("slot edge off the device pixels"), b.slotX);
            if (std::abs(b.drawnX - b.slotX) > 1e-9 || std::abs(b.drawnWidth - b.slotWidth) > 1e-9)
                fail(k, i, QStringLiteral("drawn is not the slot"), b.drawnWidth - b.slotWidth);
            if (b.iconJudged && std::abs(b.iconOffset) > pixel / 2 + 1e-9)
                fail(k, i, QStringLiteral("icon off the middle"), b.iconOffset);
        }
        if (shareNow) {
            const Place &first = series.at(k).first();
            const Place &last = series.at(k).last();
            if (std::abs(first.slotX - before(offset)) > pixel / 2 + 1e-9)
                fail(k, 0, QStringLiteral("room before the first button"),
                     first.slotX - before(offset));
            const qreal after = stripEnd(offset) - (last.slotX + last.slotWidth);
            if (unclamped && std::abs(after - trailing(offset)) > pixel / 2 + 1e-9)
                fail(k, count - 1, QStringLiteral("room after the last button"),
                     after - trailing(offset));
        }
        if (k == 0)
            continue;
        const bool shareBefore = placeOf(offsets.at(k - 1)) <= shareEnd + 1e-9;
        const bool unclampedBefore = ownWidth * placeOf(offsets.at(k - 1)) / intrinsic >= 6.0;
        if (shareBefore != shareNow)
            continue;
        // the layout follows the content's place on the device pixels: a step of the sweep
        // moves it by a device pixel or not at all
        const qreal edgeAllowed = shareNow ? pixel + 1e-9 : beyondRate * pixel + pixel + 1e-9;
        const qreal sizeAllowed =
                shareNow ? pixel + 1e-9 : beyondRate * pixel + 2 * pixel + 1e-9;
        for (qsizetype i = 0; i < count; ++i) {
            const Place &a = series.at(k - 1).at(i);
            const Place &b = series.at(k).at(i);
            // what moves, by how much at most (an edge's or a size's bound), and whether it
            // may go back within the share
            struct Move
            {
                const char *what;
                qreal by;
                bool edge;
                bool monotonic;
            };
            QList<Move> moves = {
                { "slot left edge", b.slotX - a.slotX, true, true },
                { "slot right edge", (b.slotX + b.slotWidth) - (a.slotX + a.slotWidth), true,
                  true },
                { "slot width", b.slotWidth - a.slotWidth, false, false },
                { "drawn left edge", b.drawnX - a.drawnX, true, true },
                { "drawn right edge", (b.drawnX + b.drawnWidth) - (a.drawnX + a.drawnWidth),
                  true, true },
                { "drawn width", b.drawnWidth - a.drawnWidth, false, false },
            };
            if (i > 0) {
                const Place &a0 = series.at(k - 1).at(i - 1);
                const Place &b0 = series.at(k).at(i - 1);
                moves.append({ "gap",
                               (b.drawnX - b0.drawnX - b0.drawnWidth)
                                       - (a.drawnX - a0.drawnX - a0.drawnWidth),
                               false, true });
            } else {
                moves.append({ "room before", b.drawnX - a.drawnX, false, true });
            }
            if (shareNow && unclamped && unclampedBefore && i == count - 1) {
                moves.append({ "room after",
                               (stripEnd(offsets.at(k)) - b.drawnX - b.drawnWidth)
                                       - (stripEnd(offsets.at(k - 1)) - a.drawnX
                                          - a.drawnWidth),
                               false, true });
            }
            for (const Move &move : std::as_const(moves)) {
                if (std::abs(move.by) > (move.edge ? edgeAllowed : sizeAllowed))
                    fail(k, i, QStringLiteral("%1 jumped").arg(QLatin1String(move.what)), move.by);
                else if (shareNow && move.monotonic && move.by < -1e-9)
                    fail(k, i, QStringLiteral("%1 went back").arg(QLatin1String(move.what)),
                         move.by);
            }
        }
    }
    if (!failures.isEmpty())
        QFAIL(qPrintable(QStringLiteral("%1 (and %2 more)")
                                 .arg(failures.first())
                                 .arg(failures.size() - 1)));
}

// The row's height changes through the one at which a button is as high as its implicit
// height, 48 where the tap targets are padded: 56 with the 4 above and below. The drawn
// height follows the slot's, in steps of a third from 50 to 64.
void tst_RevealSweep::heightSweep()
{
    SteppedScene scene(layoutQml("IOS", true, 2, true, 50));
    QVERIFY(scene.isValid());
    QQuickItem *layout = scene.find(QStringLiteral("layout"));
    QQuickItem *button = scene.find(QStringLiteral("b0"));
    QVERIFY(layout && button);
    layout->setWidth(layout->property("intrinsicWidth").toReal());
    qreal last = -1.0;
    for (int k = 0; k <= 42; ++k) {
        const qreal height = 50.0 + k / 3.0;
        layout->setHeight(height);
        const qreal top = button->property("topInset").toReal();
        const qreal bottom = button->property("bottomInset").toReal();
        const qreal drawn = button->height() - top - bottom;
        QVERIFY2(std::abs(drawn - (height - 8.0)) < 1e-9,
                 qPrintable(QStringLiteral("row %1: slot %2, drawn %3 (insets %4, %5)")
                                    .arg(height, 0, 'f', 3)
                                    .arg(button->height(), 0, 'f', 3)
                                    .arg(drawn, 0, 'f', 3)
                                    .arg(top)
                                    .arg(bottom)));
        QVERIFY(drawn > last);
        last = drawn;
    }
}

void tst_RevealSweep::tapAtTheSlotEdgePresses_data()
{
    QTest::addColumn<bool>("appWidth");
    QTest::addRow("64") << true;
    QTest::addRow("default") << false;
}

// At open on a platform with padded tap targets, a click on the first and on the last pixel
// of a button's slot (a whole logical pixel at open) presses that button
void tst_RevealSweep::tapAtTheSlotEdgePresses()
{
    QFETCH(bool, appWidth);
    SteppedScene scene(layoutQml("IOS", true, 2, appWidth));
    QVERIFY(scene.isValid());
    QQuickItem *layout = scene.find(QStringLiteral("layout"));
    QVERIFY(layout);
    layout->setWidth(layout->property("intrinsicWidth").toReal());
    for (const QString &name : { QStringLiteral("b0"), QStringLiteral("b1") }) {
        QQuickItem *button = scene.find(name);
        QVERIFY(button);
        for (const qreal x : { 0.0, button->width() - 1.0 }) {
            QSignalSpy clicked(button, SIGNAL(clicked()));
            const QPoint at = button->mapToScene({ x, button->height() / 2 }).toPoint();
            QTest::mouseClick(layout->window(), Qt::LeftButton, Qt::NoModifier, at);
            QCOMPARE(clicked.count(), 1);
        }
    }
}

// One run of the tests for each ratio, each in a process of its own: the scale factor is read
// once, when the program starts. Their output is passed on.
static int runForEachRatio(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    const double given = qEnvironmentVariableIsSet("QT_SCALE_FACTOR")
            ? qEnvironmentVariable("QT_SCALE_FACTOR").toDouble()
            : 1.0;
    const double screen = app.primaryScreen()->devicePixelRatio() / (given > 0.0 ? given : 1.0);
    int failed = 0;
    for (const int ratio : { 1, 2, 3 }) {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QString::fromLatin1(ratioVariable), QString::number(ratio));
        environment.insert(QStringLiteral("QT_SCALE_FACTOR"),
                           QString::number(ratio / screen, 'g', 17));
        QProcess run;
        run.setProcessEnvironment(environment);
        run.setProcessChannelMode(QProcess::MergedChannels);
        run.start(QCoreApplication::applicationFilePath(), app.arguments().mid(1));
        const bool finished = run.waitForFinished(-1);
        const QByteArray output = run.readAll();
        std::fwrite(output.constData(), 1, size_t(output.size()), stdout);
        std::fflush(stdout);
        if (!finished || run.exitStatus() != QProcess::NormalExit || run.exitCode() != 0)
            ++failed;
    }
    return failed;
}

int main(int argc, char *argv[])
{
    if (!qEnvironmentVariableIsSet(ratioVariable))
        return runForEachRatio(argc, argv);
    return steppedSceneMain<tst_RevealSweep>(argc, argv);
}

#include "tst_revealsweep.moc"
