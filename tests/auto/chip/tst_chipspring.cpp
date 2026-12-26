// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "chip/chipmotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <algorithm>

using Material3::ChipMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// What moves in a chip of Material 3 Expressive, as numbers: the slots of the avatar and of
// the delete icon open by the fast spatial spring of the theme's motion scheme and close by
// its default effects spring, and what is in them fades in by the slow effects spring and out
// by the fast one (compose material3: Chip.kt:3280-3283, 3453-3498), where the chip of
// Material 3 has its drawers of 150 ms. The numbers expected are those of the part's
// SpringSimulation for the springs of Springs, on the stepped clock (ink/steppedscene.h).
class tst_ChipSpring : public QObject
{
    Q_OBJECT

private slots:
    void leadingSlotFollowsItsSprings_data();
    void leadingSlotFollowsItsSprings();
    void trailingSlotFollowsItsSprings_data();
    void trailingSlotFollowsItsSprings();
    void slotOpensBeyondItsWidth();
    void restsOnTheEnds();
    void turnsRoundWithItsVelocityAndStaysDrawable();
    void checkMarkKeepsItsTime();
    void avatarKeepsTheSlotOpen();
    void disabledContentFadesBeside();
    void madeSelectedIsThereAtOnce();
    void levelChangesAtRunTime();
    void levelChangesOnTheWayThenAnotherInput();
    void backToMaterialThreeOnTheWay();
    void materialThreeHasNoSprings();
    void theChipOfTheStyle();
};

struct Roles
{
    SpringDescription open; // FastSpatial
    SpringDescription close; // DefaultEffects
    SpringDescription in; // SlowEffects
    SpringDescription out; // FastEffects
};
Q_DECLARE_METATYPE(Roles)

static const char expressive[] = "Theme.styleVariant: Theme.Material3Expressive";
static const char expressiveStandard[] = "Theme.styleVariant: Theme.Material3Expressive; "
                                         "Theme.motionScheme: Theme.StandardMotion";
static const char materialThree[] = "Theme.motionScheme: Theme.StandardMotion";

static const Roles expressiveRoles { Springs::expressiveFastSpatial,
                                     Springs::expressiveDefaultEffects,
                                     Springs::expressiveSlowEffects,
                                     Springs::expressiveFastEffects };
static const Roles standardRoles { Springs::standardFastSpatial, Springs::standardDefaultEffects,
                                   Springs::standardSlowEffects, Springs::standardFastEffects };

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<Roles>("roles");
    QTest::newRow("expressive") << QByteArray(expressive) << expressiveRoles;
    QTest::newRow("standard") << QByteArray(expressiveStandard) << standardRoles;
}

// A chip at rest below an item with a theme, on the stepped clock
struct Scene
{
    explicit Scene(const char *theme, bool selected = false, bool deletable = false)
        : stepped(QByteArray("Item { width: 20; height: 20; ") + theme + " }")
        , motion(stepped.root())
    {
        motion.classBegin();
        motion.setSelected(selected);
        motion.setDeletable(deletable);
        motion.componentComplete();
        stepped.step(0);
    }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
    }

    SteppedScene stepped;
    ChipMotion motion;
};

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_ChipSpring::leadingSlotFollowsItsSprings_data()
{
    schemes();
}

void tst_ChipSpring::leadingSlotFollowsItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(Roles, roles);
    Scene s(theme.constData());
    QVERIFY(!s.motion.usesSprings());
    QCOMPARE(s.motion.leadingOpacity(), 1.0);
    s.motion.setSelected(true);
    QVERIFY(s.motion.usesSprings());
    QVERIFY(s.motion.isMoving());
    QCOMPARE(s.motion.avatarDrawer(), 0.0);
    QCOMPARE(s.motion.leadingOpacity(), 0.0);

    // Chip.kt:3280, 3282: expandHorizontally by FastSpatial, fadeIn by SlowEffects
    const SpringSimulation open(roles.open, 0.0, 1.0, 0.0, true);
    const SpringSimulation in(roles.in, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int elapsed = 0;
    for (int step : steps) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.avatarDrawer(), open.x(elapsed / 1000.0));
        QCOMPARE(s.motion.leadingOpacity(), in.x(elapsed / 1000.0));
    }
    s.stepped.step(1500);
    QVERIFY(!s.motion.isMoving());

    // Chip.kt:3281, 3283: shrinkHorizontally by DefaultEffects, fadeOut by FastEffects
    s.motion.setSelected(false);
    const SpringSimulation close(roles.close, 1.0, 0.0, 0.0, true);
    const SpringSimulation out(roles.out, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    elapsed = 0;
    for (int step : steps) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.avatarDrawer(), close.x(elapsed / 1000.0));
        QCOMPARE(s.motion.leadingOpacity(), out.x(elapsed / 1000.0));
    }
}

void tst_ChipSpring::trailingSlotFollowsItsSprings_data()
{
    schemes();
}

void tst_ChipSpring::trailingSlotFollowsItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(Roles, roles);
    Scene s(theme.constData());
    QVERIFY(!s.motion.isDeleteIconShown());
    s.motion.setDeletable(true);
    QVERIFY(s.motion.usesSprings());
    QVERIFY(s.motion.isDeleteIconShown());
    QCOMPARE(s.motion.deleteDrawer(), 0.0);
    QCOMPARE(s.motion.deleteIconOpacity(), 0.0);

    const SpringSimulation open(roles.open, 0.0, 1.0, 0.0, true);
    const SpringSimulation in(roles.in, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int elapsed = 0;
    for (int step : steps) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.deleteDrawer(), open.x(elapsed / 1000.0));
        QCOMPARE(s.motion.deleteIconOpacity(), in.x(elapsed / 1000.0));
    }
    s.stepped.step(1500);
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.deleteDrawer(), 1.0);
    QCOMPARE(s.motion.deleteIconOpacity(), 1.0);

    s.motion.setDeletable(false);
    const SpringSimulation close(roles.close, 1.0, 0.0, 0.0, true);
    const SpringSimulation out(roles.out, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    elapsed = 0;
    for (int step : steps) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.deleteDrawer(), close.x(elapsed / 1000.0));
        QCOMPARE(s.motion.deleteIconOpacity(), out.x(elapsed / 1000.0));
        // the icon is there until its slot is closed and it has faded
        QVERIFY(s.motion.isDeleteIconShown());
    }
    s.stepped.step(1500);
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.deleteDrawer(), 0.0);
    QCOMPARE(s.motion.deleteIconOpacity(), 0.0);
    QVERIFY(!s.motion.isDeleteIconShown());
}

// The expressive spring opens a slot by a tenth more than its width before it rests: Compose
// keeps the animated size only within what the row has room for
// (compose animation 1.12.0: EnterExitTransition.kt:1376)
void tst_ChipSpring::slotOpensBeyondItsWidth()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    s.motion.setDeletable(true);
    s.stepped.step(0);
    double widest = 0.0;
    double widestDelete = 0.0;
    double mostOpaque = 0.0;
    for (int i = 0; i < 600; ++i) {
        s.stepped.step(1);
        widest = std::max(widest, s.motion.avatarDrawer());
        widestDelete = std::max(widestDelete, s.motion.deleteDrawer());
        mostOpaque = std::max({ mostOpaque, s.motion.leadingOpacity(),
                                s.motion.deleteIconOpacity() });
    }
    QVERIFY2(widest > 1.0940 && widest < 1.0949, qPrintable(QString::number(widest, 'g', 10)));
    QCOMPARE(widestDelete, widest);
    QCOMPARE(mostOpaque, 1.0);
}

// On the ends themselves: a slot of a whole number of pixels, an opacity of exactly 0 or 1.
// The clock stops when the last spring is done.
void tst_ChipSpring::restsOnTheEnds()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    const int open = SpringMotion::restTime(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0);
    const int in = SpringMotion::restTime(Springs::expressiveSlowEffects, 0.0, 1.0, 0.0);
    const int last = std::max({ open, in, 195 });
    QVERIFY2(open > 195 && in > 195, qPrintable(QStringLiteral("%1 %2").arg(open).arg(in)));
    s.stepped.step(0);
    for (int i = 0; i < last - 1; ++i)
        s.stepped.step(1);
    QVERIFY(s.motion.isMoving());
    s.stepped.step(1);
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    QCOMPARE(s.motion.leadingOpacity(), 1.0);

    s.motion.setSelected(false);
    const int close = SpringMotion::restTime(Springs::expressiveDefaultEffects, 1.0, 0.0, 0.0);
    const int out = SpringMotion::restTime(Springs::expressiveFastEffects, 1.0, 0.0, 0.0);
    QVERIFY2(close > out, qPrintable(QStringLiteral("%1 %2").arg(close).arg(out)));
    s.stepped.step(0);
    for (int i = 0; i < std::max(close, 195) - 1; ++i)
        s.stepped.step(1);
    QVERIFY(s.motion.isMoving());
    s.stepped.step(1);
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.avatarDrawer(), 0.0);
    QCOMPARE(s.motion.leadingOpacity(), 0.0);
}

// A chip that is selected again while its slot closes: the springs go on from where they are
// with the velocity they have, each with the spring of its new direction. The slot goes on
// closing for a moment and stays above nothing; what the layout and the painter could not
// take, a width below 0 (Compose: constraints.constrain, EnterExitTransition.kt:1376) and an
// opacity outside 0 to 1, would be kept out.
void tst_ChipSpring::turnsRoundWithItsVelocityAndStaysDrawable()
{
    Scene s(expressive, true);
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    s.motion.setSelected(false);
    s.stepped.step(0);
    s.stepped.step(60);
    const SpringSimulation close(Springs::expressiveDefaultEffects, 1.0, 0.0, 0.0, true);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    const double width = close.x(0.060);
    const double widthVelocity = close.dx(0.060);
    const double fade = out.x(0.060);
    const double fadeVelocity = out.dx(0.060);
    QCOMPARE(s.motion.avatarDrawer(), width);
    QCOMPARE(s.motion.leadingOpacity(), fade);
    QVERIFY(width > 0.0 && width < 0.4 && widthVelocity < -5.0);

    s.motion.setSelected(true);
    QCOMPARE(s.motion.avatarDrawer(), width);
    const SpringSimulation open(Springs::expressiveFastSpatial, width, 1.0, widthVelocity, true);
    const SpringSimulation in(Springs::expressiveSlowEffects, fade, 1.0, fadeVelocity, true);
    double lowest = 1.0;
    double lowestFade = 1.0;
    for (int elapsed = 1; elapsed <= 120; ++elapsed) {
        s.stepped.step(1);
        const double x = open.x(elapsed / 1000.0);
        const double a = in.x(elapsed / 1000.0);
        QCOMPARE(s.motion.avatarDrawer(), std::max(0.0, x));
        QCOMPARE(s.motion.leadingOpacity(), std::clamp(a, 0.0, 1.0));
        lowest = std::min(lowest, s.motion.avatarDrawer());
        lowestFade = std::min(lowestFade, s.motion.leadingOpacity());
    }
    // it went on closing for a moment, with the velocity it had
    QVERIFY2(lowest < width && lowest > 0.0, qPrintable(QString::number(lowest, 'g', 10)));
    QVERIFY(lowestFade >= 0.0);
    s.stepped.step(1500);
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    QCOMPARE(s.motion.leadingOpacity(), 1.0);
}

// Compose shows the leading icon whole and at once inside its slot; what the source draws of
// the check mark in 195 ms, its strokes and its fade, stays as it is
void tst_ChipSpring::checkMarkKeepsItsTime()
{
    Scene s(expressive);
    Scene m(materialThree);
    for (bool selected : { true, false }) {
        s.motion.setSelected(selected);
        m.motion.setSelected(selected);
        s.stepped.step(0);
        for (int step : { 15, 45, 60, 74, 1, 40 }) {
            // one driver steps both scenes
            s.stepped.step(step);
            QCOMPARE(s.motion.checkmarkValue(), m.motion.checkmarkValue());
            QCOMPARE(s.motion.checkmarkProgress(), m.motion.checkmarkProgress());
            QCOMPARE(s.motion.checkmarkFade(), m.motion.checkmarkFade());
            QCOMPARE(s.motion.isCheckmarkDrawn(), m.motion.isCheckmarkDrawn());
        }
        s.stepped.step(1500);
    }
}

// The slot is open while the chip has an avatar or is selected (Chip.kt:3454): selecting a
// chip with an avatar begins no way
void tst_ChipSpring::avatarKeepsTheSlotOpen()
{
    Scene s(expressive);
    s.motion.setHasAvatar(true);
    s.stepped.step(0);
    s.stepped.step(1500);
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    s.motion.setSelected(true);
    s.stepped.step(0);
    s.stepped.step(30);
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    QCOMPARE(s.motion.leadingOpacity(), 1.0);
    s.stepped.step(1500);
    s.motion.setHasAvatar(false);
    s.stepped.step(0);
    s.stepped.step(30);
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    s.motion.setSelected(false);
    s.stepped.step(0);
    s.stepped.step(30);
    QVERIFY(s.motion.avatarDrawer() < 1.0);
}

// The source's fade of a chip that is disabled, 75 ms, is on all of the content, and the
// leading slot has both
void tst_ChipSpring::disabledContentFadesBeside()
{
    Scene s(expressive, true);
    s.motion.setEnabled(false);
    s.stepped.step(0);
    s.stepped.step(200);
    const double disabled = 0x61 / 255.0;
    QCOMPARE(s.motion.contentOpacity(), disabled);
    QCOMPARE(s.motion.leadingOpacity(), disabled);
    s.motion.setSelected(false);
    s.stepped.step(0);
    s.stepped.step(20);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    QCOMPARE(s.motion.leadingOpacity(), disabled * out.x(0.020));
    QCOMPARE(s.motion.contentOpacity(), disabled);
}

void tst_ChipSpring::madeSelectedIsThereAtOnce()
{
    Scene s(expressive, true, true);
    QVERIFY(!s.motion.isMoving());
    QVERIFY(!s.motion.usesSprings());
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    QCOMPARE(s.motion.deleteDrawer(), 1.0);
    QCOMPARE(s.motion.leadingOpacity(), 1.0);
    QCOMPARE(s.motion.deleteIconOpacity(), 1.0);
}

// The level and the scheme are asked when a way begins
void tst_ChipSpring::levelChangesAtRunTime()
{
    Scene s(materialThree);
    Scene m(materialThree);
    s.motion.setSelected(true);
    m.motion.setSelected(true);
    QVERIFY(!s.motion.usesSprings());
    s.stepped.step(0);
    s.stepped.step(60);
    QCOMPARE(s.motion.avatarDrawer(), m.motion.avatarDrawer());
    QVERIFY(s.motion.avatarDrawer() > 0.5);
    s.stepped.step(300);

    s.theme()->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    s.motion.setSelected(false);
    m.motion.setSelected(false);
    QVERIFY(s.motion.usesSprings());
    const SpringSimulation close(Springs::standardDefaultEffects, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion.avatarDrawer(), close.x(0.040));
    s.stepped.step(1500);
    QCOMPARE(s.motion.avatarDrawer(), 0.0);

    s.theme()->setMotionScheme(Theme::ExpressiveMotion);
    s.motion.setDeletable(true);
    const SpringSimulation open(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion.deleteDrawer(), open.x(0.040));
    s.stepped.step(1500);

    s.theme()->setStyleVariant(Theme::Material3);
    s.motion.setSelected(true);
    m.motion.setSelected(true);
    QVERIFY(!s.motion.usesSprings());
    s.stepped.step(0);
    for (int step : { 15, 45, 60, 29, 1, 45 }) {
        s.stepped.step(step);
        QCOMPARE(s.motion.avatarDrawer(), m.motion.avatarDrawer());
        QCOMPARE(s.motion.leadingOpacity(), 1.0);
    }
    QCOMPARE(s.motion.deleteDrawer(), 1.0);
    QVERIFY(!s.motion.isMoving());
}

// The level changes while a slot of Material 3 is on its way, and then something else of the
// chip changes: the springs take every slot from where it is shown, and one that is not at
// its end goes on to it
void tst_ChipSpring::levelChangesOnTheWayThenAnotherInput()
{
    Scene s(materialThree);
    s.motion.setSelected(true);
    s.stepped.step(0);
    s.stepped.step(60);
    const double shown = s.motion.avatarDrawer();
    QVERIFY2(shown > 0.5 && shown < 0.7, qPrintable(QString::number(shown)));
    s.theme()->setStyleVariant(Theme::Material3Expressive);
    s.motion.setDeletable(true);
    QVERIFY(s.motion.usesSprings());
    QCOMPARE(s.motion.avatarDrawer(), shown);
    // the slot of the avatar opens on, by the spring that opens it, from rest
    const SpringSimulation open(Springs::standardFastSpatial, shown, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion.avatarDrawer(), open.x(0.040));
    QCOMPARE(s.motion.leadingOpacity(), 1.0);
    s.stepped.step(1500);
    QCOMPARE(s.motion.avatarDrawer(), 1.0);
    QCOMPARE(s.motion.deleteDrawer(), 1.0);
    QVERIFY(!s.motion.isMoving());

    // the other way round: the delete icon's slot closes on
    Scene t(materialThree, false, true);
    t.motion.setDeletable(false);
    t.stepped.step(0);
    t.stepped.step(60);
    const double closing = t.motion.deleteDrawer();
    QVERIFY2(closing > 0.5 && closing < 0.95, qPrintable(QString::number(closing)));
    t.theme()->setStyleVariant(Theme::Material3Expressive);
    t.motion.setSelected(true);
    QCOMPARE(t.motion.deleteDrawer(), closing);
    QVERIFY(t.motion.isDeleteIconShown());
    t.stepped.step(0);
    t.stepped.step(1500);
    QCOMPARE(t.motion.deleteDrawer(), 0.0);
    QVERIFY(!t.motion.isDeleteIconShown());
    QVERIFY(!t.motion.isMoving());
}

// With Material 3 a motion scheme changes nothing, and no spring is made
void tst_ChipSpring::materialThreeHasNoSprings()
{
    Scene s(materialThree);
    ChipMotion plain;
    plain.classBegin();
    plain.componentComplete();
    s.motion.setSelected(true);
    s.motion.setDeletable(true);
    plain.setSelected(true);
    plain.setDeletable(true);
    s.stepped.step(0);
    for (int step : { 15, 45, 60, 29, 1, 45 }) {
        s.stepped.step(step);
        QCOMPARE(s.motion.avatarDrawer(), plain.avatarDrawer());
        QCOMPARE(s.motion.deleteDrawer(), plain.deleteDrawer());
        QCOMPARE(s.motion.deleteIconOpacity(), plain.deleteIconOpacity());
        QCOMPARE(s.motion.leadingOpacity(), plain.contentOpacity());
        QVERIFY(!s.motion.usesSprings());
    }
    QVERIFY(!s.motion.isMoving());
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(&s.motion, false));
}

// A FilterChip in a scene: it is as wide as its slot makes it, beyond its width at rest for a
// moment, and what is in the slot fades; the chip of Material 3 beside it has nothing new
void tst_ChipSpring::theChipOfTheStyle()
{
    SteppedScene stepped(
            "Item {\n"
            "    width: 400; height: 80\n"
            "    FilterChip {\n"
            "        objectName: \"expressive\"\n"
            "        Theme.styleVariant: Theme.Material3Expressive\n"
            "        text: \"Chip\"\n"
            "    }\n"
            "    FilterChip {\n"
            "        objectName: \"plain\"\n"
            "        x: 200\n"
            "        text: \"Chip\"\n"
            "    }\n"
            "}");
    QVERIFY(stepped.isValid());
    QQuickItem *chip = stepped.find(QStringLiteral("expressive"));
    QQuickItem *plain = stepped.find(QStringLiteral("plain"));
    QVERIFY(chip && plain);
    stepped.step(0);
    stepped.step(16);
    const qreal closed = chip->width();
    QCOMPARE(plain->width(), closed);
    auto *motion = chip->findChild<ChipMotion *>();
    auto *plainMotion = plain->findChild<ChipMotion *>();
    QVERIFY(motion && plainMotion);
    QVERIFY(!motion->usesSprings());

    chip->setProperty("checked", true);
    plain->setProperty("checked", true);
    QVERIFY(motion->usesSprings());
    QVERIFY(!plainMotion->usesSprings());
    stepped.step(0);
    stepped.step(1500);
    const qreal open = chip->width();
    QCOMPARE(plain->width(), open);
    QVERIFY(open > closed + 10.0);
    QCOMPARE(motion->leadingOpacity(), 1.0);

    chip->setProperty("checked", false);
    stepped.step(0);
    stepped.step(1500);
    QCOMPARE(chip->width(), closed);

    chip->setProperty("checked", true);
    const SpringSimulation slot(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation fade(Springs::expressiveSlowEffects, 0.0, 1.0, 0.0, true);
    stepped.step(0);
    int elapsed = 0;
    qreal widest = 0.0;
    for (int step : { 8, 8, 16, 32, 36, 39, 60 }) {
        stepped.step(step);
        elapsed += step;
        QCOMPARE(chip->width(), closed + (open - closed) * slot.x(elapsed / 1000.0));
        QCOMPARE(motion->leadingOpacity(), fade.x(elapsed / 1000.0));
        widest = std::max(widest, chip->width());
    }
    QVERIFY2(widest > open + 0.09 * (open - closed), qPrintable(QString::number(widest)));
    stepped.step(1500);
    QCOMPARE(chip->width(), open);
    QVERIFY(!motion->isMoving());
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_ChipSpring::backToMaterialThreeOnTheWay()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    s.stepped.step(0);
    s.stepped.step(40);
    const SpringSimulation open(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    QCOMPARE(s.motion.avatarDrawer(), open.x(0.040));
    s.theme()->setStyleVariant(Theme::Material3);
    s.motion.setSelected(false);
    QVERIFY(s.motion.usesSprings());
    QCOMPARE(s.motion.avatarDrawer(), open.x(0.040));
    const SpringSimulation close(Springs::expressiveDefaultEffects, open.x(0.040), 0.0,
                                 open.dx(0.040), true);
    s.stepped.step(8);
    QCOMPARE(s.motion.avatarDrawer(), close.x(0.008));
    s.stepped.step(1500);
    QCOMPARE(s.motion.avatarDrawer(), 0.0);
    s.motion.setSelected(true);
    QVERIFY(!s.motion.usesSprings());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ChipSpring>(argc, argv);
}

#include "tst_chipspring.moc"
