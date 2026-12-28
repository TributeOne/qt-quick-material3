// SPDX-License-Identifier: BSD-3-Clause
#include "expansionpanel/expansionpanelmotion.h"
#include "expansionpanel/mergeablematerial.h"

#include <QtTest/QTest>

#include <cmath>

using Material3::ExpansionPanelMotion;
using Material3::MergeableMaterial;

// The rules of what moves between the panels of an ExpansionPanelList (mergeable_material.dart)
// and in one (expansion_panel.dart; flutter: widgets/animated_cross_fade.dart,
// rendering/animated_size.dart), without a scene.
class tst_MergeableMaterial : public QObject
{
    Q_OBJECT

private slots:
    void edges();
    void gapComesAndGoes();
    void gapTurnsAround();
    void otherNumberOfSlices();
    void opacity_data();
    void opacity();
    void marginStartsAgain();
    void heightThatChangesOnce();
    void heightThatKeepsChanging();
};

static const QColor line(255, 0, 0);

void tst_MergeableMaterial::edges()
{
    MergeableMaterial material;
    material.update({}, 0, line, true);
    material.update({}, 1, line, true);
    QCOMPARE(material.topRadius(0), 2.0);
    QCOMPARE(material.bottomRadius(0), 2.0);
    QCOMPARE(material.topDivider(0).width, 0.0);
    QCOMPARE(material.bottomDivider(0).width, 0.0);
    material.update({ false, true }, 3, line, true);
    QVERIFY(!material.isRunning());
    QCOMPARE(material.bottomRadius(0), 0.0);
    QCOMPARE(material.bottomDivider(0).width, 0.5);
    QCOMPARE(material.bottomDivider(0).color, line);
    QCOMPARE(material.topDivider(1).width, 0.5);
    QCOMPARE(material.bottomDivider(1).width, 0.0);
    QCOMPARE(material.bottomRadius(1), 2.0);
    QCOMPARE(material.gapShare(1), 1.0);
}

void tst_MergeableMaterial::gapComesAndGoes()
{
    MergeableMaterial material;
    material.update({ false }, 2, line, true);
    material.update({ true }, 2, line, false);
    QVERIFY(material.isRunning());
    QVERIFY(material.hasGap(0));
    QCOMPARE(material.gapShare(0), 0.0);
    material.advance(100);
    // fastOutSlowIn at its half
    QVERIFY(std::abs(material.gapShare(0) - 0.776) < 0.005);
    QCOMPARE(material.bottomRadius(0), 2 * material.gapShare(0));
    material.advance(100);
    QVERIFY(!material.isRunning());
    material.update({ false }, 2, line, false);
    // there until it has closed, with the dividers on their way
    material.advance(199);
    QVERIFY(material.hasGap(0));
    QVERIFY(material.bottomDivider(0).width > 0.49);
    material.advance(1);
    material.update({ false }, 2, line, false);
    QVERIFY(!material.hasGap(0));
    QVERIFY(!material.isRunning());
}

void tst_MergeableMaterial::gapTurnsAround()
{
    MergeableMaterial material;
    material.update({ true }, 2, line, true);
    material.update({ false }, 2, line, false);
    material.advance(50);
    const double share = material.gapShare(0);
    material.update({ true }, 2, line, false);
    QCOMPARE(material.gapShare(0), share);
    material.advance(50);
    QCOMPARE(material.gapShare(0), 1.0);
}

// A slice that comes has its dividers at once, one that stays goes to them
void tst_MergeableMaterial::otherNumberOfSlices()
{
    MergeableMaterial material;
    material.update({}, 1, line, true);
    material.update({ false }, 2, line, false);
    QCOMPARE(material.topDivider(1).width, 0.5);
    QCOMPARE(material.bottomDivider(0).width, 0.0);
    QCOMPARE(material.bottomRadius(0), 0.0);
    QCOMPARE(material.bottomRadius(1), 2.0);
    material.advance(200);
    QCOMPARE(material.bottomDivider(0).width, 0.5);
    material.update({}, 0, line, false);
    QVERIFY(!material.isRunning());
}

void tst_MergeableMaterial::opacity_data()
{
    QTest::addColumn<double>("value");
    QTest::addColumn<double>("opacity");
    QTest::newRow("closed") << 0.0 << 0.0;
    QTest::newRow("before its interval") << 0.4 << 0.0;
    QTest::newRow("the middle of it") << 0.7 << 0.776;
    QTest::newRow("open") << 1.0 << 1.0;
}

void tst_MergeableMaterial::opacity()
{
    QFETCH(double, value);
    QFETCH(double, opacity);
    QVERIFY(std::abs(ExpansionPanelMotion::bodyOpacityAt(value) - opacity) < 0.005);
}

void tst_MergeableMaterial::marginStartsAgain()
{
    ExpansionPanelMotion motion;
    motion.show(false, {});
    motion.update(true, { 0, 16, 0, 16 }, 200);
    motion.advance(100);
    const double top = motion.margin().top();
    QVERIFY(std::abs(top - 16 * 0.776) < 0.1);
    motion.update(false, {}, 200);
    QCOMPARE(motion.margin().top(), top);
    motion.advance(100);
    QVERIFY(std::abs(motion.margin().top() - top * 0.224) < 0.1);
    // the arrow has gone back in the time it had taken
    QCOMPARE(motion.iconTurns(), 0.0);
    QVERIFY(motion.isRunning());
    motion.advance(100);
    QCOMPARE(motion.margin().top(), 0.0);
    QVERIFY(!motion.isRunning());
}

void tst_MergeableMaterial::heightThatChangesOnce()
{
    ExpansionPanelMotion motion;
    motion.showBody(100);
    motion.layOutBody(200, 200);
    // a text that is laid out twice in a step is one change
    motion.layOutBody(180, 200);
    QCOMPARE(motion.bodyHeight(), 100.0);
    motion.advance(100);
    motion.layOutBody(180, 200);
    QVERIFY(std::abs(motion.bodyHeight() - (100 + 80 * 0.776)) < 0.4);
    motion.advance(100);
    QCOMPARE(motion.bodyHeight(), 180.0);
    motion.layOutBody(50, 0);
    QCOMPARE(motion.bodyHeight(), 50.0);
}

void tst_MergeableMaterial::heightThatKeepsChanging()
{
    ExpansionPanelMotion motion;
    motion.showBody(100);
    motion.layOutBody(110, 200);
    QCOMPARE(motion.bodyHeight(), 100.0);
    for (int height = 120; height < 160; height += 10) {
        motion.advance(16);
        motion.layOutBody(height, 200);
        QCOMPARE(motion.bodyHeight(), double(height));
    }
    motion.advance(16);
    motion.layOutBody(150, 200);
    // the frame after the one without a change
    motion.advance(16);
    QVERIFY(!motion.isRunning());
}

QTEST_APPLESS_MAIN(tst_MergeableMaterial)
#include "tst_mergeablematerial.moc"
