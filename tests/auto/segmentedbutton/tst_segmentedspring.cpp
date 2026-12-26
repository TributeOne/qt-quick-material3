// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <algorithm>
#include <cmath>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// What moves in a segment of a SegmentedButton of Material 3 Expressive, as numbers: the
// label goes from its place without the check to its place beside it, and back, by the fast
// spatial spring of the theme's motion scheme; the check grows from nothing at its lower left
// corner by that spring while it fades in by the default effects spring, and is gone at
// once; a segment's own icon and the check fade into each other by the default effects
// spring (compose material3: SegmentedButton.kt:391, 428-454, 649-670), where the segment of
// Material 3 changes at once. The numbers expected are those of the part's SpringSimulation
// for the springs of Springs, on the stepped clock (ink/steppedscene.h).
class tst_SegmentedSpring : public QObject
{
    Q_OBJECT

private slots:
    void checkComesAndTheLabelGivesWay_data();
    void checkComesAndTheLabelGivesWay();
    void checkGrowsFromTheCornerOfTheLine();
    void checkGoesAtOnceAndTheLabelComesBack();
    void labelIsNeverSeenAtItsNewPlace();
    void turnsRoundWithItsVelocity();
    void ownIconAndCheckFadeIntoEachOther();
    void iconInTheLabelsPlaceGivesWay();
    void levelChangesAtRunTime();
    void backToMaterialThreeOnTheWay();
    void destroyedOnTheWay();
    void materialThreeChangesAtOnce();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

// A button of three segments, a label, a label with an icon and an icon alone
struct Button
{
    explicit Button(const QByteArray &theme)
        : scene("Item { width: 420; height: 120; " + theme
                + "\nSegmentedButton { objectName: \"button\"; x: 10; y: 20; width: 390\n"
                  "multiSelectionEnabled: true; emptySelectionAllowed: true\n"
                  "ButtonSegment { label: \"Day\" }\n"
                  "ButtonSegment { label: \"Week\"; iconName: \"home\" }\n"
                  "ButtonSegment { iconName: \"search\" } } }")
        , item(scene.find(QStringLiteral("button")))
    {
        scene.step(0);
        scene.step(16);
    }
    QQuickItem *segment(int index) const
    {
        QQuickItem *segment = nullptr;
        QMetaObject::invokeMethod(item, "itemAt", Q_RETURN_ARG(QQuickItem *, segment),
                                  Q_ARG(int, index));
        return segment;
    }
    void select(const QList<int> &indexes) const
    {
        item->setProperty("selected", QVariant::fromValue(indexes));
        // the layout of the segments follows
        QCoreApplication::processEvents();
    }
    static QQuickItem *part(const QQuickItem *segment, const char *name)
    {
        return segment->property(name).value<QQuickItem *>();
    }
    // The left edge of the label in its segment
    double labelX(int index) const
    {
        QQuickItem *label = part(segment(index), "labelItem");
        return label->mapToItem(segment(index), QPointF(0, 0)).x();
    }
    bool hasSprings(int index) const
    {
        return !segment(index)->findChildren<SpringMotion *>().isEmpty();
    }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root(), false));
    }

    SteppedScene scene;
    QQuickItem *item;
};

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-6,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 10)              \
                                    .arg(e, 0, 'g', 10)));                                    \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_SegmentedSpring::checkComesAndTheLabelGivesWay_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << expressive << Springs::expressiveFastSpatial
                                << Springs::expressiveDefaultEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardFastSpatial
                              << Springs::standardDefaultEffects;
}

void tst_SegmentedSpring::checkComesAndTheLabelGivesWay()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Button b(theme);
    QVERIFY(b.item && b.segment(0));
    QVERIFY(!b.hasSprings(0));
    const double without = b.labelX(0);
    // where the source has the label beside the check
    Button rest(materialThree);
    rest.select({ 0 });
    const double beside = rest.labelX(0);
    QVERIFY2(beside > without + 5, qPrintable(QStringLiteral("%1 %2").arg(without).arg(beside)));

    b.select({ 0 });
    QVERIFY(b.hasSprings(0));
    QVERIFY(!b.hasSprings(1));
    QQuickItem *check = Button::part(b.segment(0), "iconItem");
    QVERIFY(check);
    COMPARE_NEAR(b.labelX(0), without);
    QCOMPARE(check->scale(), 0.0);
    QCOMPARE(check->opacity(), 0.0);
    QCOMPARE(check->transformOrigin(), QQuickItem::BottomLeft);
    const SpringSimulation shift(spatial, without - beside, 0.0, 0.0, true);
    const SpringSimulation grow(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation fade(effects, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        COMPARE_NEAR(b.labelX(0), beside + shift.x(at / 1000.0));
        QCOMPARE(check->scale(), std::max(0.0, grow.x(at / 1000.0)));
        QCOMPARE(check->opacity(), std::clamp(fade.x(at / 1000.0), 0.0, 1.0));
    }
    b.scene.step(1500);
    COMPARE_NEAR(b.labelX(0), beside);
    QCOMPARE(check->scale(), 1.0);
    QCOMPARE(check->opacity(), 1.0);
}

// ExitTransition.None (SegmentedButton.kt:652): the check is gone at once, and the label
// comes back by the spring
void tst_SegmentedSpring::checkGoesAtOnceAndTheLabelComesBack()
{
    Button b(expressive);
    const double without = b.labelX(0);
    b.select({ 0 });
    b.scene.step(0);
    b.scene.step(1500);
    const double beside = b.labelX(0);
    b.select({});
    QVERIFY(!Button::part(b.segment(0), "iconItem"));
    COMPARE_NEAR(b.labelX(0), beside);
    const SpringSimulation shift(Springs::expressiveFastSpatial, beside - without, 0.0, 0.0,
                                 true);
    b.scene.step(0);
    b.scene.step(40);
    COMPARE_NEAR(b.labelX(0), without + shift.x(0.040));
    // beyond its place for a moment, with the expressive scheme
    double least = without;
    for (int i = 0; i < 400; ++i) {
        b.scene.step(1);
        least = std::min(least, b.labelX(0));
    }
    QVERIFY(least < without - 0.5);
    b.scene.step(1500);
    COMPARE_NEAR(b.labelX(0), without);
}

void tst_SegmentedSpring::turnsRoundWithItsVelocity()
{
    Button b(expressive);
    const double without = b.labelX(0);
    Button rest(materialThree);
    rest.select({ 0 });
    const double beside = rest.labelX(0);
    b.select({ 0 });
    b.scene.step(0);
    b.scene.step(40);
    const SpringSimulation shift(Springs::expressiveFastSpatial, without - beside, 0.0, 0.0,
                                 true);
    const double shown = b.labelX(0);
    COMPARE_NEAR(shown, beside + shift.x(0.040));
    b.select({});
    COMPARE_NEAR(b.labelX(0), shown);
    const SpringSimulation back(Springs::expressiveFastSpatial, shown - without, 0.0,
                                shift.dx(0.040), true);
    b.scene.step(8);
    COMPARE_NEAR(b.labelX(0), without + back.x(0.008));
    // it still goes on for a moment
    QVERIFY(b.labelX(0) > shown);
}

// Crossfade by the default effects spring (SegmentedButton.kt:664-670); nothing moves
void tst_SegmentedSpring::ownIconAndCheckFadeIntoEachOther()
{
    Button b(expressive);
    QQuickItem *icon = Button::part(b.segment(1), "iconItem");
    QVERIFY(icon);
    const double label = b.labelX(1);
    QCOMPARE(icon->property("name").toString(), QStringLiteral("home"));
    b.select({ 1 });
    QCOMPARE(icon->property("name").toString(), QStringLiteral("check"));
    QQuickItem *ghost = b.segment(1)->property("outgoingIconItem").value<QQuickItem *>();
    QVERIFY(ghost);
    QCOMPARE(ghost->property("name").toString(), QStringLiteral("home"));
    QCOMPARE(ghost->mapToItem(b.segment(1), QPointF(0, 0)),
             icon->mapToItem(b.segment(1), QPointF(0, 0)));
    const SpringSimulation fade(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(icon->opacity(), 0.0);
    QCOMPARE(ghost->opacity(), 1.0);
    b.scene.step(0);
    b.scene.step(24);
    QCOMPARE(icon->opacity(), fade.x(0.024));
    QCOMPARE(ghost->opacity(), 1.0 - fade.x(0.024));
    QCOMPARE(icon->scale(), 1.0);
    COMPARE_NEAR(b.labelX(1), label);
    b.scene.step(1500);
    QCOMPARE(icon->opacity(), 1.0);
    QVERIFY(!b.segment(1)->property("outgoingIconItem").value<QQuickItem *>());
    // and back, also on the way: each goes on from the opacity it has
    b.select({});
    b.scene.step(0);
    b.scene.step(24);
    QCOMPARE(icon->property("name").toString(), QStringLiteral("home"));
    QCOMPARE(icon->opacity(), fade.x(0.024));
    b.select({ 1 });
    QCOMPARE(icon->property("name").toString(), QStringLiteral("check"));
    QCOMPARE(icon->opacity(), 1.0 - fade.x(0.024));
    ghost = b.segment(1)->property("outgoingIconItem").value<QQuickItem *>();
    QVERIFY(ghost);
    QCOMPARE(ghost->opacity(), fade.x(0.024));
}

// A segment without a label: its icon is in the label's place and gives way as a label does
void tst_SegmentedSpring::iconInTheLabelsPlaceGivesWay()
{
    Button b(expressive);
    const double without = b.labelX(2);
    Button rest(materialThree);
    rest.select({ 2 });
    const double beside = rest.labelX(2);
    QVERIFY(beside > without + 5);
    b.select({ 2 });
    COMPARE_NEAR(b.labelX(2), without);
    const SpringSimulation shift(Springs::expressiveFastSpatial, without - beside, 0.0, 0.0,
                                 true);
    b.scene.step(0);
    b.scene.step(40);
    COMPARE_NEAR(b.labelX(2), beside + shift.x(0.040));
}

void tst_SegmentedSpring::levelChangesAtRunTime()
{
    Button b(materialThree);
    const double without = b.labelX(0);
    b.select({ 0 });
    QVERIFY(!b.hasSprings(0));
    const double beside = b.labelX(0);
    QVERIFY(beside > without + 5);
    b.theme()->setStyleVariant(Theme::Material3Expressive);
    b.select({});
    QVERIFY(b.hasSprings(0));
    const SpringSimulation shift(Springs::standardFastSpatial, beside - without, 0.0, 0.0, true);
    b.scene.step(0);
    b.scene.step(24);
    COMPARE_NEAR(b.labelX(0), without + shift.x(0.024));
    b.scene.step(1500);
    b.theme()->setStyleVariant(Theme::Material3);
    b.select({ 0 });
    COMPARE_NEAR(b.labelX(0), beside);
    QCOMPARE(Button::part(b.segment(0), "iconItem")->opacity(), 1.0);
    QCOMPARE(Button::part(b.segment(0), "iconItem")->scale(), 1.0);
}

// A way that began with springs ends with them
void tst_SegmentedSpring::backToMaterialThreeOnTheWay()
{
    Button b(expressive);
    const double without = b.labelX(0);
    Button rest(materialThree);
    rest.select({ 0 });
    const double beside = rest.labelX(0);
    b.select({ 0 });
    b.scene.step(0);
    b.scene.step(40);
    const SpringSimulation shift(Springs::expressiveFastSpatial, without - beside, 0.0, 0.0,
                                 true);
    const double shown = b.labelX(0);
    b.theme()->setStyleVariant(Theme::Material3);
    b.select({});
    COMPARE_NEAR(b.labelX(0), shown);
    const SpringSimulation back(Springs::expressiveFastSpatial, shown - without, 0.0,
                                shift.dx(0.040), true);
    b.scene.step(8);
    COMPARE_NEAR(b.labelX(0), without + back.x(0.008));
    b.scene.step(1500);
    COMPARE_NEAR(b.labelX(0), without);
    // at rest the next change is Material 3's
    b.select({ 0 });
    COMPARE_NEAR(b.labelX(0), beside);
}

void tst_SegmentedSpring::destroyedOnTheWay()
{
    Button b(expressive);
    b.select({ 0, 1 });
    b.scene.step(0);
    b.scene.step(20);
    QVERIFY(b.hasSprings(0));
    delete b.item;
    b.scene.step(16);
    b.scene.step(600);
}

void tst_SegmentedSpring::materialThreeChangesAtOnce()
{
    Button b(materialThree);
    const double without = b.labelX(0);
    b.select({ 0, 1, 2 });
    const double beside = b.labelX(0);
    QVERIFY(beside > without + 5);
    QQuickItem *check = Button::part(b.segment(0), "iconItem");
    QCOMPARE(check->scale(), 1.0);
    QCOMPARE(check->opacity(), 1.0);
    b.scene.step(0);
    b.scene.step(40);
    COMPARE_NEAR(b.labelX(0), beside);
    for (int i = 0; i < 3; ++i) {
        QVERIFY(!b.hasSprings(i));
        QVERIFY(!b.segment(i)->property("outgoingIconItem").value<QQuickItem *>());
    }
    b.select({});
    COMPARE_NEAR(b.labelX(0), without);
}

// The shift is there when the selection has been written, before anything else happens: no
// picture can show the label at its new place first, whatever is drawn between
void tst_SegmentedSpring::labelIsNeverSeenAtItsNewPlace()
{
    Button b(expressive);
    const double without = b.labelX(0);
    b.item->setProperty("selected", QVariant::fromValue(QList<int> { 0 }));
    // no event has been worked off
    COMPARE_NEAR(b.labelX(0), without);
    QQuickItem *check = Button::part(b.segment(0), "iconItem");
    QVERIFY(check);
    QCOMPARE(check->opacity(), 0.0);
    // a picture is drawn and the items are polished before the clock goes on
    const QImage first = b.scene.grab();
    COMPARE_NEAR(b.labelX(0), without);
    b.scene.step(0);
    COMPARE_NEAR(b.labelX(0), without);
    b.scene.step(1500);
    const double beside = b.labelX(0);
    QVERIFY(beside > without + 5);
    b.item->setProperty("selected", QVariant::fromValue(QList<int> {}));
    COMPARE_NEAR(b.labelX(0), beside);
    b.scene.grab();
    COMPARE_NEAR(b.labelX(0), beside);
}

// The corner the check grows from is that of a box as high as the label's line, in whose
// middle the icon lies: one pixel below the icon of 18 beside a line of 20 (measured on
// Compose 1.5.0: the track segmented_button/select.expressive of tools/compose_reference,
// where the middle of the check is at 50 - 10 s for the scale s; SegmentedButton.kt:399
// makes the row as high as its content, :415 measures the AnimatedVisibility with that
// height, and :658 scales it about its lower left corner)
void tst_SegmentedSpring::checkGrowsFromTheCornerOfTheLine()
{
    Button b(expressive);
    Button rest(materialThree);
    rest.select({ 0 });
    QQuickItem *restCheck = Button::part(rest.segment(0), "iconItem");
    const QPointF corner = restCheck->mapToItem(rest.segment(0), QPointF(0, 18));
    QQuickItem *label = Button::part(rest.segment(0), "labelItem");
    QCOMPARE(label->height(), 20.0);
    b.select({ 0 });
    QQuickItem *check = Button::part(b.segment(0), "iconItem");
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : { 8, 8, 8, 16, 40 }) {
        b.scene.step(step);
        at += step;
        const double s = grow.x(at / 1000.0);
        // the lower left corner of the scaled icon in the segment
        const QPointF shown = check->mapToItem(b.segment(0), QPointF(0, 18));
        COMPARE_NEAR(shown.x(), corner.x());
        COMPARE_NEAR(shown.y(), corner.y() + (1.0 - s) * 1.0);
    }
    b.scene.step(1500);
    COMPARE_NEAR(check->mapToItem(b.segment(0), QPointF(0, 18)).y(), corner.y());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SegmentedSpring>(argc, argv);
}

#include "tst_segmentedspring.moc"
