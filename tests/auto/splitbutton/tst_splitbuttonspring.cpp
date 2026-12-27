// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "splitbutton/splitbuttonshape.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <cmath>
#include <memory>

using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// What moves in a SplitButton, as numbers on the stepped clock (ink/steppedscene.h): the
// inner corners of the button that is pressed and the circle of the checked trailing button
// come and go by the default effects spring of the theme's motion scheme (compose material3:
// SplitButton.kt:697, 777, 889, 1317-1336; internal/AnimatedShape.kt:81-121), and the icon of
// the trailing button follows its shape (SplitButton.kt:930-954; internal/AnimatedShape.kt:
// 140-151). The numbers expected are those of the part's SpringSimulation for the springs of
// Springs.
class tst_SplitButtonSpring : public QObject
{
    Q_OBJECT

private slots:
    void shapeOfAState();
    void pressedLeadingButton_data();
    void pressedLeadingButton();
    void pressedTrailingButtonAndItsIcon();
    void turnsRound();
    void checkedFromWhatIsShown();
    void unseenIsThereAtOnce();
    void destroyedOnTheWay();
};

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-9,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 12)              \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

static double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

// A small split button: 40 high, its inner corners 4 and 12 while pressed
struct Split
{
    explicit Split(const QByteArray &theme, const QByteArray &more = QByteArray())
        : scene("Item { width: 400; height: 200; " + theme
                + "\nSplitButton { objectName: \"button\"; x: 10; y: 20; text: \"Send\"\n"
                  "trailingIconName: \"keyboard_arrow_down\"; checkable: true; "
                + more + " } }")
        , button(scene.find(QStringLiteral("button")))
    {
        scene.step(0);
        scene.step(16);
    }
    QQuickItem *part(const char *name) const
    {
        return button->property(name).value<QQuickItem *>();
    }
    QQuickItem *container(const char *name) const
    {
        return part(name)->property("background").value<QQuickItem *>();
    }
    double corner(const char *partName, const char *name) const
    {
        return container(partName)->property(name).toDouble();
    }
    void press(const char *name, bool down = true) const { part(name)->setProperty("down", down); }

    SteppedScene scene;
    QQuickItem *button;
};

// SplitButton.kt:424-427, 455-467, 494-502, 1323-1328. The leading button has no checked
// shape (checkedShape = null, SplitButton.kt:462): checked, it has the one at rest.
void tst_SplitButtonSpring::shapeOfAState()
{
    using Material3::CornerShape;
    using Material3::CornerSize;
    using Material3::SplitButtonShape;
    const CornerSize full = CornerSize::full();
    const CornerShape leading { full, CornerSize::dp(4), CornerSize::dp(4), full };
    const CornerShape leadingPressed { full, CornerSize::dp(12), CornerSize::dp(12), full };
    const CornerShape trailing { CornerSize::dp(4), full, full, CornerSize::dp(4) };
    const CornerShape trailingPressed { CornerSize::dp(12), full, full, CornerSize::dp(12) };
    QVERIFY(SplitButtonShape::shapeOf(false, 4, 12, false, false) == leading);
    QVERIFY(SplitButtonShape::shapeOf(false, 4, 12, false, true) == leading);
    QVERIFY(SplitButtonShape::shapeOf(false, 4, 12, true, false) == leadingPressed);
    QVERIFY(SplitButtonShape::shapeOf(false, 4, 12, true, true) == leadingPressed);
    QVERIFY(SplitButtonShape::shapeOf(true, 4, 12, false, false) == trailing);
    QVERIFY(SplitButtonShape::shapeOf(true, 4, 12, false, true) == CornerShape::all(full));
    QVERIFY(SplitButtonShape::shapeOf(true, 4, 12, true, false) == trailingPressed);
    QVERIFY(SplitButtonShape::shapeOf(true, 4, 12, true, true) == trailingPressed);
    // the optical offset: 0.11 of the difference of the mean corners of the two sides, each
    // no more than half the height (internal/AnimatedShape.kt:140-151)
    QCOMPARE(SplitButtonShape::opticalOffsetOf(trailing, 48, 40), 0.11 * (4.0 - 20.0));
    QCOMPARE(SplitButtonShape::opticalOffsetOf(leading, 90, 40), 0.11 * (20.0 - 4.0));
    QCOMPARE(SplitButtonShape::opticalOffsetOf(CornerShape::all(full), 48, 40), 0.0);
    // the largest there is, of the largest size, is far from the padding of 43
    const CornerShape xlarge { CornerSize::dp(12), full, full, CornerSize::dp(12) };
    QCOMPARE(SplitButtonShape::opticalOffsetOf(xlarge, 136, 136), 0.11 * (12.0 - 68.0));
}

void tst_SplitButtonSpring::pressedLeadingButton_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spring");
    // MotionSchemeKeyTokens.DefaultEffects (SplitButton.kt:697), in both levels of the style
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ")
                                << Springs::expressiveDefaultEffects;
    QTest::newRow("expressive, standard scheme")
            << QByteArray("Theme.styleVariant: Theme.Material3Expressive; "
                          "Theme.motionScheme: Theme.StandardMotion; ")
            << Springs::standardDefaultEffects;
    // the two schemes have the same default effects spring; what a theme without a scheme
    // gives is in spring/tst_motionscheme.cpp
    QTest::newRow("material 3") << QByteArray() << Springs::standardDefaultEffects;
    QTest::newRow("material 3, expressive scheme")
            << QByteArray("Theme.motionScheme: Theme.ExpressiveMotion; ")
            << Springs::expressiveDefaultEffects;
    QTest::newRow("material 3, standard scheme")
            << QByteArray("Theme.motionScheme: Theme.StandardMotion; ")
            << Springs::standardDefaultEffects;
}

void tst_SplitButtonSpring::pressedLeadingButton()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spring);
    Split s(theme);
    QVERIFY(s.button && s.container("leadingItem"));
    QCOMPARE(s.container("leadingItem")->height(), 40.0);
    QCOMPARE(s.corner("leadingItem", "topRightRadius"), 4.0);
    QCOMPARE(s.corner("leadingItem", "topLeftRadius"), 20.0);
    s.press("leadingItem");
    QVERIFY(s.button->property("moving").toBool());
    QCOMPARE(s.corner("leadingItem", "topRightRadius"), 4.0);
    const SpringSimulation progress(spring, 0.0, 1.0, 0.0, true);
    s.scene.step(0);
    int at = 0;
    for (int step : steps) {
        s.scene.step(step);
        at += step;
        const double inner = lerp(4.0, 12.0, progress.x(at / 1000.0));
        COMPARE_NEAR(s.corner("leadingItem", "topRightRadius"), inner);
        COMPARE_NEAR(s.corner("leadingItem", "bottomRightRadius"), inner);
        COMPARE_NEAR(s.corner("leadingItem", "topLeftRadius"), 20.0);
        COMPARE_NEAR(s.corner("leadingItem", "bottomLeftRadius"), 20.0);
        // the other button keeps its shape
        COMPARE_NEAR(s.corner("trailingItem", "topLeftRadius"), 4.0);
    }
    s.scene.step(1500);
    QCOMPARE(s.corner("leadingItem", "topRightRadius"), 12.0);
    QVERIFY(!s.button->property("moving").toBool());
}

// The trailing button: its start corners, and its icon 0.11 of the difference between the
// corners of its two sides from the middle
void tst_SplitButtonSpring::pressedTrailingButtonAndItsIcon()
{
    Split s("");
    QQuickItem *trailing = s.part("trailingItem");
    QQuickItem *icon = s.part("trailingIconItem");
    QVERIFY(trailing && icon);
    const double middle = (trailing->width() - icon->width()) / 2.0;
    const auto iconX = [&] { return icon->mapToItem(trailing, QPointF(0, 0)).x(); };
    QVERIFY(std::abs(iconX() - (middle + 0.11 * (4.0 - 20.0))) < 1e-5);
    s.press("trailingItem");
    const SpringSimulation progress(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    s.scene.step(0);
    int at = 0;
    for (int step : steps) {
        s.scene.step(step);
        at += step;
        const double inner = lerp(4.0, 12.0, progress.x(at / 1000.0));
        COMPARE_NEAR(s.corner("trailingItem", "topLeftRadius"), inner);
        COMPARE_NEAR(s.corner("trailingItem", "bottomLeftRadius"), inner);
        COMPARE_NEAR(s.corner("trailingItem", "topRightRadius"), 20.0);
        // an item's transform counts in single precision
        QVERIFY(std::abs(iconX() - (middle + 0.11 * (inner - 20.0))) < 1e-5);
    }
    s.scene.step(1500);
    QCOMPARE(s.corner("trailingItem", "topLeftRadius"), 12.0);
}

// Let go on the way: back to the shape the way began with, the progress what was left of it
// (internal/AnimatedShape.kt:84-95), from rest, as the running original does it
// (buttons/cornershapemotion.h)
void tst_SplitButtonSpring::turnsRound()
{
    Split s("");
    s.press("leadingItem");
    const SpringSimulation progress(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    s.scene.step(0);
    s.scene.step(24);
    const double shown = s.corner("leadingItem", "topRightRadius");
    COMPARE_NEAR(shown, lerp(4.0, 12.0, progress.x(0.024)));
    s.press("leadingItem", false);
    COMPARE_NEAR(s.corner("leadingItem", "topRightRadius"), shown);
    QVERIFY(progress.dx(0.024) > 1.0);
    const SpringSimulation back(Springs::expressiveDefaultEffects, 1.0 - progress.x(0.024), 1.0,
                                0.0, true);
    int since = 0;
    double before = shown;
    for (int step : steps) {
        s.scene.step(step);
        since += step;
        const double corner = s.corner("leadingItem", "topRightRadius");
        COMPARE_NEAR(corner, lerp(12.0, 4.0, back.x(since / 1000.0)));
        // never on towards the pressed shape
        QVERIFY(corner < before);
        before = corner;
    }
    s.scene.step(1500);
    QCOMPARE(s.corner("leadingItem", "topRightRadius"), 4.0);
}

// A click checks the trailing button in the moment it is let go: to the circle from what is
// shown, at rest (internal/AnimatedShape.kt:96-120), and back from the circle
void tst_SplitButtonSpring::checkedFromWhatIsShown()
{
    Split s("");
    s.press("trailingItem");
    const SpringSimulation progress(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    s.scene.step(0);
    s.scene.step(24);
    const double shown = lerp(4.0, 12.0, progress.x(0.024));
    s.press("trailingItem", false);
    s.button->setProperty("checked", true);
    COMPARE_NEAR(s.corner("trailingItem", "topLeftRadius"), shown);
    int since = 0;
    for (int step : steps) {
        s.scene.step(step);
        since += step;
        COMPARE_NEAR(s.corner("trailingItem", "topLeftRadius"),
                     lerp(shown, 20.0, progress.x(since / 1000.0)));
        COMPARE_NEAR(s.corner("trailingItem", "topRightRadius"), 20.0);
    }
    s.scene.step(1500);
    QCOMPARE(s.corner("trailingItem", "topLeftRadius"), 20.0);
    QCOMPARE(s.corner("trailingItem", "bottomLeftRadius"), 20.0);
    s.button->setProperty("checked", false);
    s.scene.step(0);
    s.scene.step(24);
    COMPARE_NEAR(s.corner("trailingItem", "topLeftRadius"), lerp(20.0, 4.0, progress.x(0.024)));
}

void tst_SplitButtonSpring::unseenIsThereAtOnce()
{
    Split s("", "visible: false");
    s.press("leadingItem");
    QVERIFY(!s.button->property("moving").toBool());
    QCOMPARE(s.corner("leadingItem", "topRightRadius"), 12.0);
    s.button->setProperty("checked", true);
    QCOMPARE(s.corner("trailingItem", "topLeftRadius"), 20.0);
}

void tst_SplitButtonSpring::destroyedOnTheWay()
{
    auto s = std::make_unique<Split>("");
    s->press("leadingItem");
    s->press("trailingItem");
    s->scene.step(0);
    s->scene.step(16);
    delete s->button;
    s->button = nullptr;
    s->scene.step(16);
    s->scene.step(1500);
    // and the clock goes on for another one
    Split next("");
    next.press("leadingItem");
    next.scene.step(0);
    next.scene.step(1500);
    QCOMPARE(next.corner("leadingItem", "topRightRadius"), 12.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SplitButtonSpring>(argc, argv);
}

#include "tst_splitbuttonspring.moc"
