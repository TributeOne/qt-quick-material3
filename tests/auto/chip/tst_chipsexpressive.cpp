// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "chip/chipmotion.h"

using Material3::ChipMotion;

// Which chips have the springs of Material 3 Expressive: those Compose draws as its selectable
// chip (ChoiceChip as its FilterChip, InputChip as its InputChip; compose material3:
// Chip.kt:3234-3286), whose slots go by the motion scheme. An ActionChip, Compose's assist and
// suggestion chip, is its plain one, which has no AnimatedVisibility (Chip.kt:3186-3231,
// 3355-3416), and a Chip has no counterpart there: their slots keep the 150 ms of the source.
// The springs themselves: tst_chipspring.cpp.
class tst_ChipsExpressive : public QObject
{
    Q_OBJECT

private slots:
    void springs_data();
    void springs();
    void slotOfAnActionChip();
    void selectableIsAskedAtTheNextWay();
};

void tst_ChipsExpressive::springs_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<bool>("springs");
    QTest::newRow("Chip") << QByteArray("Chip") << false;
    QTest::newRow("ActionChip") << QByteArray("ActionChip") << false;
    QTest::newRow("ChoiceChip") << QByteArray("ChoiceChip") << true;
    QTest::newRow("FilterChip") << QByteArray("FilterChip") << true;
    QTest::newRow("InputChip") << QByteArray("InputChip") << true;
}

// The delete slot and the avatar's of the chips of the style itself
void tst_ChipsExpressive::springs()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, springs);
    SteppedScene scene("Item { width: 200; height: 100\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       + type + " { objectName: \"chip\"; text: \"Albums\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find("chip");
    QVERIFY(chip);
    auto *motion = chip->findChild<ChipMotion *>();
    QVERIFY(motion);
    QCOMPARE(motion->isSelectable(), springs);
    chip->setProperty("deletable", true);
    scene.step(0);
    QCOMPARE(motion->usesSprings(), springs);
    // 150 ms later the drawer of the source has opened, and the fade's spring is on its way
    scene.step(150);
    QCOMPARE(motion->isMoving(), springs);
    scene.step(1500);
    QCOMPARE(motion->deleteDrawer(), 1.0);
}

// The curve of the source at half of its 150 ms
void tst_ChipsExpressive::slotOfAnActionChip()
{
    SteppedScene scene("Item { width: 200; height: 100\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "ActionChip { objectName: \"chip\"; text: \"Albums\"\n"
                       "property bool wanted: false\n"
                       "avatar: wanted ? icon : null\n"
                       "Icon { id: icon; name: \"album\" } } }");
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find("chip");
    QVERIFY(chip);
    auto *motion = chip->findChild<ChipMotion *>();
    QVERIFY(motion);
    chip->setProperty("wanted", true);
    scene.step(0);
    scene.step(75);
    QCOMPARE(motion->avatarDrawer(), ChipMotion::avatarDrawerAt(0.5, false));
    scene.step(75);
    QCOMPARE(motion->avatarDrawer(), 1.0);
    QVERIFY(!motion->isMoving());
}

void tst_ChipsExpressive::selectableIsAskedAtTheNextWay()
{
    SteppedScene scene("Item { width: 20; height: 20\n"
                       "Theme.styleVariant: Theme.Material3Expressive }");
    ChipMotion motion(scene.root());
    motion.classBegin();
    motion.setSelectable(false);
    motion.componentComplete();
    motion.setDeletable(true);
    QVERIFY(!motion.usesSprings());
    scene.step(0);
    scene.step(200);
    motion.setSelectable(true);
    QVERIFY(!motion.usesSprings());
    motion.setDeletable(false);
    QVERIFY(motion.usesSprings());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ChipsExpressive>(argc, argv);
}

#include "tst_chipsexpressive.moc"
