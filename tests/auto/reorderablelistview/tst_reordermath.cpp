// SPDX-License-Identifier: BSD-3-Clause
#include "reorderablelistview/reordermath.h"

#include <QtTest/QTest>

using Material3::ReorderMath;

// The places of a list whose rows are put into another order (reordermath.h), against the rules
// of the source: flutter 3.47.9, widgets/reorderable_list.dart (RL) and
// widgets/scrollable_helpers.dart (SH).
class tst_ReorderMath : public QObject
{
    Q_OBJECT

private slots:
    void insertIndex_data();
    void insertIndex();
    void insertIndexReversed_data();
    void insertIndexReversed();
    void insertIndexOnTheWay();
    void differentHeights();
    void gapOffset_data();
    void gapOffset();
    void dropStart_data();
    void dropStart();
    void dropIsTheNewPlace_data();
    void dropIsTheNewPlace();
    void dropWithoutTheRowBeside_data();
    void dropWithoutTheRowBeside();
    void newIndex();
    void scroll_data();
    void scroll();
    void scrollDuration();
};

// Rows one after the other from 0 on, or up from 0 in a reversed list
static QList<ReorderMath::Row> column(const QList<double> &extents, double spacing = 0.0,
                                      bool reversed = false)
{
    QList<ReorderMath::Row> rows;
    double at = 0.0;
    for (int i = 0; i < extents.size(); ++i) {
        rows.append({ i, reversed ? -at - extents.at(i) : at, extents.at(i) });
        at += extents.at(i) + spacing;
    }
    return rows;
}

void tst_ReorderMath::insertIndex_data()
{
    QTest::addColumn<double>("start");
    QTest::addColumn<int>("index");

    // Four rows of 100, the one with the index 1 is dragged. Its start in the first half of
    // another row puts it before that one, its end in the second half behind it
    // (RL:1083-1105).
    QTest::newRow("in its place") << 100.0 << 1;
    QTest::newRow("up, not yet half") << 51.0 << 1;
    QTest::newRow("up, half") << 50.0 << 0;
    QTest::newRow("up, whole") << 0.0 << 0;
    QTest::newRow("beyond the first") << -150.0 << 0;
    QTest::newRow("down, not yet half") << 149.0 << 1;
    QTest::newRow("down, half") << 150.0 << 3;
    QTest::newRow("down, whole") << 200.0 << 2;
    QTest::newRow("down, past the third") << 251.0 << 4;
    QTest::newRow("beyond the last") << 550.0 << 4;
}

void tst_ReorderMath::insertIndex()
{
    QFETCH(double, start);
    QFETCH(int, index);
    QCOMPARE(ReorderMath::insertIndex(column({ 100, 100, 100, 100 }), { 1, start, 100.0 }, 1,
                                      false),
             index);
}

void tst_ReorderMath::insertIndexReversed_data()
{
    QTest::addColumn<double>("start");
    QTest::addColumn<int>("index");

    // The same upwards: the row 1 lies from -200 to -100. Its end in the lower half of another
    // row puts it before that one, its start in the upper half behind it (RL:1064-1081).
    QTest::newRow("in its place") << -200.0 << 1;
    QTest::newRow("down, not yet half") << -151.0 << 1;
    QTest::newRow("down, half") << -150.0 << 0;
    QTest::newRow("beyond the first") << 50.0 << 0;
    QTest::newRow("up, not yet half") << -249.0 << 1;
    QTest::newRow("up, half") << -250.0 << 3;
    QTest::newRow("beyond the last") << -650.0 << 4;
}

void tst_ReorderMath::insertIndexReversed()
{
    QFETCH(double, start);
    QFETCH(int, index);
    QCOMPARE(ReorderMath::insertIndex(column({ 100, 100, 100, 100 }, 0.0, true),
                                      { 1, start, 100.0 }, 1, true),
             index);
}

// The rows are asked where they go to, not where they lie: with the gap at 3 the third row is in
// the place of the dragged one, and the way back is as long as the way there.
void tst_ReorderMath::insertIndexOnTheWay()
{
    QList<ReorderMath::Row> rows = column({ 100, 100, 100, 100 });
    rows[2].start = 100.0;
    QCOMPARE(ReorderMath::insertIndex(rows, { 1, 199.0, 100.0 }, 3, false), 3);
    QCOMPARE(ReorderMath::insertIndex(rows, { 1, 150.0, 100.0 }, 3, false), 2);
    QCOMPARE(ReorderMath::insertIndex(rows, { 1, 100.0, 100.0 }, 3, false), 2);
    // no row says anything: it stays
    QCOMPARE(ReorderMath::insertIndex({}, { 1, 100.0, 100.0 }, 3, false), 3);
}

void tst_ReorderMath::differentHeights()
{
    // a low row over a high one goes past it with its start behind the middle
    const QList<ReorderMath::Row> rows = column({ 20, 200, 60 });
    QCOMPARE(ReorderMath::insertIndex(rows, { 0, 60.0, 20.0 }, 0, false), 1);
    QCOMPARE(ReorderMath::insertIndex(rows, { 0, 99.0, 20.0 }, 0, false), 1);
    QCOMPARE(ReorderMath::insertIndex(rows, { 0, 121.0, 20.0 }, 0, false), 2);
}

void tst_ReorderMath::gapOffset_data()
{
    QTest::addColumn<int>("insertIndex");
    QTest::addColumn<QList<double>>("offsets");

    // the row 2 of five is dragged, it is 40 high
    QTest::newRow("to 0") << 0 << QList<double> { 40, 40, 0, 0, 0 };
    QTest::newRow("to 1") << 1 << QList<double> { 0, 40, 0, 0, 0 };
    QTest::newRow("at 2") << 2 << QList<double> { 0, 0, 0, 0, 0 };
    QTest::newRow("at 3") << 3 << QList<double> { 0, 0, 0, 0, 0 };
    QTest::newRow("to 4") << 4 << QList<double> { 0, 0, 0, -40, 0 };
    QTest::newRow("to 5") << 5 << QList<double> { 0, 0, 0, -40, -40 };
}

void tst_ReorderMath::gapOffset()
{
    QFETCH(int, insertIndex);
    QFETCH(QList<double>, offsets);
    for (int i = 0; i < offsets.size(); ++i) {
        QCOMPARE(ReorderMath::gapOffset(i, 2, insertIndex, 40.0, false), offsets.at(i));
        QCOMPARE(ReorderMath::gapOffset(i, 2, insertIndex, 40.0, true), -offsets.at(i));
    }
}

void tst_ReorderMath::dropStart_data()
{
    QTest::addColumn<int>("insertIndex");
    QTest::addColumn<double>("start");

    // rows of 10, 20, 30, 40 with the row 1 dragged, as they lie in their own places
    // (RL:942-976)
    QTest::newRow("its place") << 1 << 10.0;
    QTest::newRow("its place from below") << 2 << 10.0;
    QTest::newRow("before the first") << 0 << -20.0;
    QTest::newRow("after the third") << 3 << 60.0;
    QTest::newRow("after the last") << 4 << 100.0;
}

void tst_ReorderMath::dropStart()
{
    QFETCH(int, insertIndex);
    QFETCH(double, start);
    QCOMPARE(ReorderMath::dropStart(column({ 10, 20, 30, 40 }), { 1, 0.0, 20.0 }, 10.0,
                                    insertIndex, 0.0, false),
             start);
}

void tst_ReorderMath::dropIsTheNewPlace_data()
{
    QTest::addColumn<bool>("reversed");
    QTest::addColumn<double>("spacing");
    QTest::newRow("down") << false << 0.0;
    QTest::newRow("down, spacing") << false << 7.0;
    QTest::newRow("reversed") << true << 0.0;
    QTest::newRow("reversed, spacing") << true << 7.0;
}

// The gap and the drop belong together: with every row at the target of its shift the dropped one
// lies where the list has it once the model has moved it, and so do the others.
void tst_ReorderMath::dropIsTheNewPlace()
{
    QFETCH(bool, reversed);
    QFETCH(double, spacing);
    const QList<double> extents { 10, 20, 30, 40, 50 };
    for (int from = 0; from < extents.size(); ++from) {
        for (int insert = 0; insert <= extents.size(); ++insert) {
            const double gap = extents.at(from) + spacing;
            const QList<ReorderMath::Row> lies = column(extents, spacing, reversed);
            QList<ReorderMath::Row> targets = lies;
            for (ReorderMath::Row &row : targets) {
                if (row.index != from)
                    row.start += ReorderMath::gapOffset(row.index, from, insert, gap, reversed);
            }
            const double drop = ReorderMath::dropStart(targets, { from, 0.0, extents.at(from) },
                                                       lies.at(from).start, insert,
                                                       spacing, reversed);
            const int to = ReorderMath::newIndex(from, insert);
            QList<double> moved = extents;
            moved.move(from, to);
            const QList<ReorderMath::Row> after = column(moved, spacing, reversed);
            QCOMPARE(drop, after.at(to).start);
            targets.move(from, to);
            for (int i = 0; i < targets.size(); ++i) {
                if (i != to)
                    QCOMPARE(targets.at(i).start, after.at(i).start);
            }
        }
    }
}

void tst_ReorderMath::dropWithoutTheRowBeside_data()
{
    dropIsTheNewPlace_data();
}

// The list has made the rows on one side of the gap only: the drop is the same place
void tst_ReorderMath::dropWithoutTheRowBeside()
{
    QFETCH(bool, reversed);
    QFETCH(double, spacing);
    const ReorderMath::Drag drag { 5, 0.0, 25.0 };
    const QList<double> extents { 10, 20, 30, 40, 50, 25, 60 };
    QList<ReorderMath::Row> rows = column(extents, spacing, reversed);
    const double own = rows.at(5).start;
    for (ReorderMath::Row &row : rows) {
        if (row.index != 5)
            row.start += ReorderMath::gapOffset(row.index, 5, 3, 25.0 + spacing, reversed);
    }
    const double all = ReorderMath::dropStart(rows, drag, own, 3, spacing, reversed);
    QCOMPARE(ReorderMath::dropStart(rows.mid(0, 3), drag, own, 3, spacing, reversed), all);
    QCOMPARE(ReorderMath::dropStart(rows.mid(3), drag, own, 3, spacing, reversed), all);
    QCOMPARE(ReorderMath::dropStart(rows.mid(5), drag, own, 3, spacing, reversed), own);
}

void tst_ReorderMath::newIndex()
{
    // the row leaves its place first (RL:1022-1025)
    QCOMPARE(ReorderMath::newIndex(2, 0), 0);
    QCOMPARE(ReorderMath::newIndex(2, 2), 2);
    QCOMPARE(ReorderMath::newIndex(2, 3), 2);
    QCOMPARE(ReorderMath::newIndex(2, 5), 4);
}

void tst_ReorderMath::scroll_data()
{
    QTest::addColumn<double>("position");
    QTest::addColumn<double>("start");
    QTest::addColumn<bool>("reversed");
    QTest::addColumn<double>("target");

    // a view of 300 on a content of 1000, a row of 50 (SH:271-312)
    QTest::newRow("inside") << 100.0 << 200.0 << false << 100.0;
    QTest::newRow("at the edge") << 100.0 << 350.0 << false << 100.0;
    QTest::newRow("5 beyond the end") << 100.0 << 355.0 << false << 105.0;
    QTest::newRow("at most 20") << 100.0 << 500.0 << false << 120.0;
    QTest::newRow("less than a pixel") << 100.0 << 350.9 << false << 100.0;
    QTest::newRow("5 before the start") << 100.0 << 95.0 << false << 95.0;
    QTest::newRow("at most 20 back") << 100.0 << 0.0 << false << 80.0;
    QTest::newRow("to the end") << 690.0 << 1200.0 << false << 700.0;
    QTest::newRow("at the end") << 700.0 << 1200.0 << false << 700.0;
    QTest::newRow("to the start") << 10.0 << -100.0 << false << 0.0;
    QTest::newRow("at the start") << 0.0 << -100.0 << false << 0.0;
    QTest::newRow("reversed, down") << 100.0 << 500.0 << true << 120.0;
    QTest::newRow("reversed, up") << 100.0 << 0.0 << true << 80.0;
}

void tst_ReorderMath::scroll()
{
    QFETCH(double, position);
    QFETCH(double, start);
    QFETCH(bool, reversed);
    QFETCH(double, target);
    QCOMPARE(ReorderMath::scrollTarget(position, 0.0, 700.0, 300.0, { 0, start, 50.0 }, reversed),
             target);
}

void tst_ReorderMath::scrollDuration()
{
    QCOMPARE(ReorderMath::scrollDuration(50.0), 20.0); // RL:611
    QCOMPARE(ReorderMath::scrollDuration(30.0), 33.0);
    QCOMPARE(ReorderMath::scrollDuration(0.0), 0.0);
}

QTEST_APPLESS_MAIN(tst_ReorderMath)

#include "tst_reordermath.moc"
