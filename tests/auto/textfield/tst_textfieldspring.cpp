// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/QQmlProperty>
#include <QtQml/qqml.h>
#include <QtCore/QEasingCurve>

#include <algorithm>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// What moves in a text field of Material 3 Expressive, as numbers: the label's way and the
// width of the border by the fast spatial spring of the theme's motion scheme, the colors of
// the label and of the border and the opacity of the prefix by its fast effects spring, the
// hint's opacity by its fast or its slow effects spring (compose material3:
// internal/TextFieldImpl.kt:2036-2134, TextField.kt:776-800), where the field of Material 3
// has 167 ms, and 20 ms for the hint. The numbers expected are those of the part's
// SpringSimulation for the springs of Springs, on the stepped clock (ink/steppedscene.h).
// The decoration is asked itself: the style's TextField and MultilineTextField give it their
// states.
class tst_TextFieldSpring : public QObject
{
    Q_OBJECT

private slots:
    void labelFloatsByTheSpatialSpring_data();
    void labelFloatsByTheSpatialSpring();
    void labelGoesBeyondAndTheGapDoesNotGoBelowNone();
    void filledLabelIsCarriedBelowItsRest();
    void underlineIsDrawnAsWideAsItsSpring();
    void restsOnTheEnds_data();
    void restsOnTheEnds();
    void labelTurnsRoundWithItsVelocity();
    void colorsByTheEffectsSpring_data();
    void colorsByTheEffectsSpring();
    void colorChangedOnTheWayGoesOnFromTheColorShown();
    void borderWidthByTheSpatialSpring();
    void disabledBorderIsThereAtOnce();
    void hintBySlowAndFastEffects_data();
    void hintBySlowAndFastEffects();
    void hintOfAFocusedFieldIsBackAtOnce();
    void everySpringGoesToItsEndAfterTheLevelChanged();
    void borderBecomingEnabledIsThereAtOnce();
    void borderBecomingEnabledAsTheFirstChange();
    void prefixByTheFastEffectsSpring();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void backToMaterialThreeOnTheWay();
    void destroyedOnTheWay();
    void materialThreeHasNoSprings();
    void theTextFieldOfTheStyle();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::addColumn<SpringDescription>("slowEffects");
    QTest::newRow("expressive") << expressive << Springs::expressiveFastSpatial
                                << Springs::expressiveFastEffects
                                << Springs::expressiveSlowEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardFastSpatial
                              << Springs::standardFastEffects << Springs::standardSlowEffects;
}

// Curves.fastOutSlowIn, the curve of the other level (input_decorator.dart:43)
static double fastOutSlowIn(double t)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ 0.4, 0.0 }, { 0.2, 1.0 }, { 1.0, 1.0 });
    return curve.valueForProgress(t);
}

// A decoration in a scene and what it shows
struct Field
{
    explicit Field(const QByteArray &theme, const QByteArray &more = {},
                   const QByteArray &label = "labelText: \"Label\"; ")
        : scene("Item { width: 300; height: 120; Theme.brightness: Theme.Light; " + theme
                + "\nTextFieldDecoration { objectName: \"field\"; width: 280; " + label
                + "hintText: \"Hint\"; outlined: true; " + more
                + "\nComponent.onCompleted: completed = true } }")
        , item(scene.find(QStringLiteral("field")))
    {
        scene.step(0);
    }
    void set(const char *name, const QVariant &value) const { item->setProperty(name, value); }
    double real(const char *name) const { return item->property(name).toDouble(); }
    QColor color(const char *name) const { return item->property(name).value<QColor>(); }
    QQuickItem *part(const char *name) const { return item->property(name).value<QQuickItem *>(); }
    QColor labelColor() const
    {
        return part("labelItem")->childItems().constFirst()->property("color").value<QColor>();
    }
    QColor scheme(const char *name) const
    {
        return QQmlProperty::read(item, QStringLiteral("Theme.colorScheme.") + QLatin1String(name),
                                  qmlContext(item))
                .value<QColor>();
    }
    bool hasSprings() const { return !item->findChildren<SpringMotion *>().isEmpty(); }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root(), false));
    }

    SteppedScene scene;
    QQuickItem *item;
};

static double clamped(double value)
{
    return std::clamp(value, 0.0, 1.0);
}

#define COMPARE_COLOR(actual, expected)                                                       \
    do {                                                                                      \
        const QColor a = (actual);                                                            \
        const QColor e = (expected);                                                          \
        /* within a step of the 8 bits a color is drawn in */                                 \
        QVERIFY2(qAbs(a.redF() - e.redF()) < 0.003 && qAbs(a.greenF() - e.greenF()) < 0.003   \
                         && qAbs(a.blueF() - e.blueF()) < 0.003                               \
                         && qAbs(a.alphaF() - e.alphaF()) < 0.003,                            \
                 qPrintable(a.name(QColor::HexArgb) + QStringLiteral(", expected ")           \
                            + e.name(QColor::HexArgb)));                                      \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_TextFieldSpring::labelFloatsByTheSpatialSpring_data()
{
    schemes();
}

void tst_TextFieldSpring::labelFloatsByTheSpatialSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    Field f(theme);
    QVERIFY(f.item);
    QVERIFY(!f.hasSprings());
    QCOMPARE(f.real("floatProgress"), 0.0);
    QQuickItem *label = f.part("labelItem");
    const double restY = label->y();
    f.set("focused", true);
    QVERIFY(f.hasSprings());
    QCOMPARE(f.real("floatProgress"), 0.0);
    const SpringSimulation up(spatial, 0.0, 1.0, 0.0, true);
    f.scene.step(0);
    int at = 0;
    for (int step : steps) {
        f.scene.step(step);
        at += step;
        QCOMPARE(f.real("floatProgress"), up.x(at / 1000.0));
    }
    f.scene.step(1500);
    QCOMPARE(f.real("floatProgress"), 1.0);
    const double floatedY = label->y();
    QVERIFY(floatedY < restY - 10);

    f.set("focused", false);
    const SpringSimulation down(spatial, 1.0, 0.0, 0.0, true);
    f.scene.step(0);
    at = 0;
    for (int step : steps) {
        f.scene.step(step);
        at += step;
        QCOMPARE(f.real("floatProgress"), down.x(at / 1000.0));
        // the source's way between its two places, also below 0; the floated one of an
        // outlined field is half the border's width lower, which is 1 without the focus
        // (input_decorator.dart:1645-1688)
        QCOMPARE(label->y(), restY + (floatedY - 0.5 - restY) * down.x(at / 1000.0));
    }
}

// Nothing keeps the label between its two places (TextFieldImpl.kt:1153, 1805); the gap of
// the outline has no width below none
void tst_TextFieldSpring::labelGoesBeyondAndTheGapDoesNotGoBelowNone()
{
    Field f(expressive);
    f.set("focused", true);
    f.scene.step(0);
    double highest = 0.0;
    for (int i = 0; i < 600; ++i) {
        f.scene.step(1);
        highest = std::max(highest, f.real("floatProgress"));
    }
    // exp(-pi ratio / sqrt(1 - ratio^2)) of the way, the damping ratio 0.6
    QVERIFY2(highest > 1.0940 && highest < 1.0949, qPrintable(QString::number(highest, 'g', 10)));
    f.set("focused", false);
    f.scene.step(0);
    double lowest = 1.0;
    int below = 0;
    for (int i = 0; i < 600; ++i) {
        f.scene.step(1);
        lowest = std::min(lowest, f.real("floatProgress"));
        QVERIFY(f.real("gapExtent") >= 0.0);
        if (f.real("floatProgress") < 0.0)
            ++below;
    }
    QVERIFY2(lowest < -0.0940 && lowest > -0.0949, qPrintable(QString::number(lowest, 'g', 10)));
    QVERIFY(below > 20);
    QCOMPARE(f.real("floatProgress"), 0.0);
}

void tst_TextFieldSpring::restsOnTheEnds_data()
{
    schemes();
}

void tst_TextFieldSpring::restsOnTheEnds()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    Field f(theme);
    f.set("focused", true);
    f.scene.step(0);
    const int done = SpringMotion::restTime(spatial, 0.0, 1.0, 0.0);
    for (int i = 0; i < done - 1; ++i)
        f.scene.step(1);
    QVERIFY(f.real("floatProgress") != 1.0);
    f.scene.step(1);
    QCOMPARE(f.real("floatProgress"), 1.0);
    f.scene.step(400);
    QCOMPARE(f.real("borderWidth"), 2.0);
    QCOMPARE(f.color("borderColor"), f.scheme("primary"));
    QCOMPARE(f.labelColor(), f.scheme("primary"));
}

void tst_TextFieldSpring::labelTurnsRoundWithItsVelocity()
{
    Field f(expressive);
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(40);
    const SpringSimulation up(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    QCOMPARE(f.real("floatProgress"), up.x(0.040));
    f.set("focused", false);
    QCOMPARE(f.real("floatProgress"), up.x(0.040));
    const SpringSimulation down(Springs::expressiveFastSpatial, up.x(0.040), 0.0, up.dx(0.040),
                                true);
    f.scene.step(8);
    QCOMPARE(f.real("floatProgress"), down.x(0.008));
    // it still rises for a moment
    QVERIFY(f.real("floatProgress") > up.x(0.040));
}

void tst_TextFieldSpring::colorsByTheEffectsSpring_data()
{
    schemes();
}

// The label's color and the border's from that of the one state to that of the other
// (TextFieldImpl.kt:2094, 2125)
void tst_TextFieldSpring::colorsByTheEffectsSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    Field f(theme);
    const QColor label = f.labelColor();
    const QColor border = f.color("borderColor");
    QCOMPARE(label, f.scheme("onSurfaceVariant"));
    QCOMPARE(border, f.scheme("outline"));
    f.set("focused", true);
    COMPARE_COLOR(f.labelColor(), label);
    COMPARE_COLOR(f.color("borderColor"), border);
    const SpringSimulation fade(effects, 0.0, 1.0, 0.0, true);
    f.scene.step(0);
    int at = 0;
    for (int step : { 8, 8, 9, 16, 33, 1 }) {
        f.scene.step(step);
        at += step;
        const double share = clamped(fade.x(at / 1000.0));
        COMPARE_COLOR(f.labelColor(), Material3::mixColors(label, f.scheme("primary"), share));
        COMPARE_COLOR(f.color("borderColor"),
                      Material3::mixColors(border, f.scheme("primary"), share));
    }
}

// Another state on the way: from the color that is shown, at rest
void tst_TextFieldSpring::colorChangedOnTheWayGoesOnFromTheColorShown()
{
    Field f(expressive);
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(24);
    const QColor shown = f.labelColor();
    QVERIFY(shown != f.scheme("primary") && shown != f.scheme("onSurfaceVariant"));
    f.set("focused", false);
    COMPARE_COLOR(f.labelColor(), shown);
    const SpringSimulation fade(Springs::expressiveFastEffects, 0.0, 1.0, 0.0, true);
    f.scene.step(16);
    COMPARE_COLOR(f.labelColor(),
                  Material3::mixColors(shown, f.scheme("onSurfaceVariant"), fade.x(0.016)));
    f.scene.step(1500);
    QCOMPARE(f.labelColor(), f.scheme("onSurfaceVariant"));
}

// TextFieldImpl.kt:2133-2138: from 1 to 2 and back, beyond both on the way
void tst_TextFieldSpring::borderWidthByTheSpatialSpring()
{
    Field f(expressive);
    QCOMPARE(f.real("borderWidth"), 1.0);
    f.set("focused", true);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 1.0, 2.0, 0.0, true);
    f.scene.step(0);
    int at = 0;
    double widest = 0.0;
    for (int step : steps) {
        f.scene.step(step);
        at += step;
        QCOMPARE(f.real("borderWidth"), grow.x(at / 1000.0));
        widest = std::max(widest, f.real("borderWidth"));
    }
    QVERIFY(widest > 2.05);
    f.scene.step(1500);
    QCOMPARE(f.real("borderWidth"), 2.0);
}

// TextFieldImpl.kt:2126-2141: no way to or from a disabled border
void tst_TextFieldSpring::disabledBorderIsThereAtOnce()
{
    Field f(expressive);
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(1500);
    f.set("enabled", false);
    QCOMPARE(f.color("borderColor"), f.color("borderColorOfState"));
    QCOMPARE(f.real("borderWidth"), 1.0);
    f.scene.step(0);
    f.scene.step(16);
    QCOMPARE(f.color("borderColor"), f.color("borderColorOfState"));
    QCOMPARE(f.real("borderWidth"), 1.0);
}

void tst_TextFieldSpring::hintBySlowAndFastEffects_data()
{
    schemes();
}

// placeholderOpacity (TextFieldImpl.kt:2046-2071): slowly in when an empty field gets the
// focus and when a field without the focus is emptied, fast otherwise
void tst_TextFieldSpring::hintBySlowAndFastEffects()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    QFETCH(SpringDescription, slowEffects);
    Field f(theme);
    QQuickItem *hint = f.part("hintItem");
    QVERIFY(hint);
    QCOMPARE(hint->opacity(), 0.0);
    // an empty field gets the focus
    f.set("focused", true);
    const SpringSimulation slowIn(slowEffects, 0.0, 1.0, 0.0, true);
    f.scene.step(0);
    int at = 0;
    for (int step : { 8, 8, 9, 16, 33 }) {
        f.scene.step(step);
        at += step;
        QCOMPARE(hint->opacity(), clamped(slowIn.x(at / 1000.0)));
    }
    f.scene.step(1500);
    QCOMPARE(hint->opacity(), 1.0);
    // and loses it
    f.set("focused", false);
    const SpringSimulation fastOut(effects, 1.0, 0.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(24);
    QCOMPARE(hint->opacity(), clamped(fastOut.x(0.024)));
    f.scene.step(1500);
    QCOMPARE(hint->opacity(), 0.0);

    // a field without a label and without the focus is emptied
    Field g(theme, "empty: false", "");
    QQuickItem *other = g.part("hintItem");
    QCOMPARE(other->opacity(), 0.0);
    g.set("empty", true);
    g.scene.step(0);
    g.scene.step(24);
    QCOMPARE(other->opacity(), clamped(slowIn.x(0.024)));
    QVERIFY(other->isVisible());
    g.scene.step(1500);
    QCOMPARE(other->opacity(), 1.0);
    // and filled again: the hint of a field with a text is not shown, at once
    g.set("empty", false);
    QVERIFY(!other->isVisible());
}

// A field with the focus is emptied: Compose's phase stays the focused one and the
// placeholder is back at once (TextFieldImpl.kt:127-132, 186-190, 2066-2070)
void tst_TextFieldSpring::hintOfAFocusedFieldIsBackAtOnce()
{
    Field f(expressive, "empty: false; focused: true");
    QQuickItem *hint = f.part("hintItem");
    QVERIFY(!hint->isVisible());
    f.set("empty", true);
    QVERIFY(hint->isVisible());
    QCOMPARE(hint->opacity(), 1.0);
    f.scene.step(0);
    f.scene.step(8);
    QCOMPARE(hint->opacity(), 1.0);
    // typed and emptied again, with the springs there
    f.set("empty", false);
    QVERIFY(!hint->isVisible());
    f.scene.step(0);
    f.scene.step(8);
    f.set("empty", true);
    QVERIFY(hint->isVisible());
    QCOMPARE(hint->opacity(), 1.0);
    // without the focus it goes by the fast spring, and is seen on its way
    f.set("focused", false);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(24);
    QVERIFY(hint->isVisible());
    QCOMPARE(hint->opacity(), clamped(out.x(0.024)));
}

// The level changes while the field of Material 3 is on its way, and what changes then is
// not the focus: every spring goes to its end, not only the one the change is about
void tst_TextFieldSpring::everySpringGoesToItsEndAfterTheLevelChanged()
{
    Field f(materialThree);
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(60);
    const double width = f.real("borderWidth");
    QVERIFY2(width > 1.1 && width < 1.9, qPrintable(QString::number(width)));
    f.theme()->setStyleVariant(Theme::Material3Expressive);
    f.set("empty", false);
    QVERIFY(f.hasSprings());
    QCOMPARE(f.real("borderWidth"), width);
    const SpringSimulation grow(Springs::standardFastSpatial, width, 2.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(16);
    QCOMPARE(f.real("borderWidth"), grow.x(0.016));
    f.scene.step(3000);
    QCOMPARE(f.real("floatProgress"), 1.0);
    QCOMPARE(f.real("borderWidth"), 2.0);
    QCOMPARE(f.color("borderColor"), f.scheme("primary"));
    QCOMPARE(f.labelColor(), f.scheme("primary"));
}

// TextFieldImpl.kt:2126-2132: a border that becomes enabled starts on its end
void tst_TextFieldSpring::borderBecomingEnabledIsThereAtOnce()
{
    Field f(expressive, "enabled: false");
    f.set("empty", false);
    QVERIFY(f.hasSprings());
    f.scene.step(0);
    f.scene.step(400);
    const QColor disabled = f.color("borderColor");
    f.set("enabled", true);
    QVERIFY(f.color("borderColorOfState") != disabled);
    QCOMPARE(f.color("borderColor"), f.color("borderColorOfState"));
    f.scene.step(0);
    f.scene.step(8);
    QCOMPARE(f.color("borderColor"), f.color("borderColorOfState"));
    QCOMPARE(f.real("borderWidth"), 1.0);
}

// affixOpacity (TextFieldImpl.kt:2074-2088)
void tst_TextFieldSpring::prefixByTheFastEffectsSpring()
{
    Field f(expressive, "prefixText: \"$\"");
    QQuickItem *prefix = f.part("prefixItem");
    QVERIFY(prefix);
    QCOMPARE(prefix->opacity(), 0.0);
    f.set("focused", true);
    const SpringSimulation in(Springs::expressiveFastEffects, 0.0, 1.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(24);
    QCOMPARE(prefix->opacity(), clamped(in.x(0.024)));
    f.scene.step(1500);
    QCOMPARE(prefix->opacity(), 1.0);
    f.set("focused", false);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(24);
    QCOMPARE(prefix->opacity(), clamped(out.x(0.024)));
}

void tst_TextFieldSpring::levelChangesAtRunTime()
{
    Field f(materialThree);
    f.set("focused", true);
    QVERIFY(!f.hasSprings());
    f.scene.step(0);
    f.scene.step(83);
    QVERIFY(qAbs(f.real("floatProgress") - fastOutSlowIn(83.0 / 167.0)) < 0.001);
    f.scene.step(200);
    QCOMPARE(f.real("floatProgress"), 1.0);

    f.theme()->setStyleVariant(Theme::Material3Expressive);
    QVERIFY(!f.hasSprings());
    f.set("focused", false);
    QVERIFY(f.hasSprings());
    const SpringSimulation down(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(24);
    QCOMPARE(f.real("floatProgress"), down.x(0.024));
    f.scene.step(1500);

    f.theme()->setMotionScheme(Theme::ExpressiveMotion);
    f.set("focused", true);
    const SpringSimulation up(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(40);
    QCOMPARE(f.real("floatProgress"), up.x(0.040));
    f.scene.step(1500);

    f.theme()->setStyleVariant(Theme::Material3);
    f.set("focused", false);
    f.scene.step(0);
    f.scene.step(83);
    QVERIFY(qAbs(f.real("floatProgress") - (1.0 - fastOutSlowIn(83.0 / 167.0))) < 0.001);
    QVERIFY(qAbs(f.real("borderWidth") - (2.0 - fastOutSlowIn(83.0 / 167.0))) < 0.001);
    f.scene.step(200);
    QCOMPARE(f.real("floatProgress"), 0.0);
    QCOMPARE(f.labelColor(), f.scheme("onSurfaceVariant"));
}

// The level changes while the label of Material 3 is on its way, and the focus goes then:
// the springs begin with what is shown
void tst_TextFieldSpring::levelChangesOnTheWay()
{
    Field f(materialThree);
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(60);
    const double shown = f.real("floatProgress");
    const double width = f.real("borderWidth");
    const QColor label = f.labelColor();
    const QColor border = f.color("borderColor");
    QVERIFY2(shown > 0.1 && shown < 0.9, qPrintable(QString::number(shown)));
    f.theme()->setStyleVariant(Theme::Material3Expressive);
    f.set("focused", false);
    QVERIFY(f.hasSprings());
    QCOMPARE(f.real("floatProgress"), shown);
    QCOMPARE(f.real("borderWidth"), width);
    COMPARE_COLOR(f.labelColor(), label);
    COMPARE_COLOR(f.color("borderColor"), border);
    const SpringSimulation down(Springs::standardFastSpatial, shown, 0.0, 0.0, true);
    const SpringSimulation thin(Springs::standardFastSpatial, width, 1.0, 0.0, true);
    const SpringSimulation fade(Springs::standardFastEffects, 0.0, 1.0, 0.0, true);
    f.scene.step(0);
    f.scene.step(16);
    QCOMPARE(f.real("floatProgress"), down.x(0.016));
    QCOMPARE(f.real("borderWidth"), thin.x(0.016));
    COMPARE_COLOR(f.labelColor(),
                  Material3::mixColors(label, f.scheme("onSurfaceVariant"), fade.x(0.016)));
}

// The other way round: a way that began with springs ends with them, and at rest the
// durations of Material 3 have the field again
void tst_TextFieldSpring::backToMaterialThreeOnTheWay()
{
    Field f(expressive);
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(40);
    const SpringSimulation up(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const QColor label = f.labelColor();
    QCOMPARE(f.real("floatProgress"), up.x(0.040));
    f.theme()->setStyleVariant(Theme::Material3);
    f.set("focused", false);
    QVERIFY(f.item->property("sprung").toBool());
    QCOMPARE(f.real("floatProgress"), up.x(0.040));
    COMPARE_COLOR(f.labelColor(), label);
    const SpringSimulation down(Springs::expressiveFastSpatial, up.x(0.040), 0.0, up.dx(0.040),
                                true);
    f.scene.step(8);
    QCOMPARE(f.real("floatProgress"), down.x(0.008));
    f.scene.step(1500);
    QCOMPARE(f.real("floatProgress"), 0.0);
    QCOMPARE(f.labelColor(), f.scheme("onSurfaceVariant"));
    f.set("focused", true);
    QVERIFY(!f.item->property("sprung").toBool());
    f.scene.step(0);
    f.scene.step(83);
    QVERIFY(qAbs(f.real("floatProgress") - fastOutSlowIn(83.0 / 167.0)) < 0.001);
}

void tst_TextFieldSpring::destroyedOnTheWay()
{
    Field f(expressive, "prefixText: \"$\"");
    f.set("focused", true);
    f.scene.step(0);
    f.scene.step(30);
    QVERIFY(f.hasSprings());
    delete f.item;
    f.scene.step(16);
    f.scene.step(600);
}

void tst_TextFieldSpring::materialThreeHasNoSprings()
{
    Field f(materialThree, "prefixText: \"$\"");
    const QColor label = f.labelColor();
    f.set("focused", true);
    f.scene.step(0);
    int at = 0;
    for (int step : { 15, 45, 60, 46 }) {
        f.scene.step(step);
        at += step;
        const double share = fastOutSlowIn(at / 167.0);
        QVERIFY(qAbs(f.real("floatProgress") - share) < 0.001);
        QVERIFY(qAbs(f.real("borderWidth") - (1.0 + share)) < 0.001);
        QVERIFY(qAbs(f.part("prefixItem")->opacity() - share) < 0.001);
        QVERIFY(qAbs(f.labelColor().redF()
                     - (label.redF() + (f.scheme("primary").redF() - label.redF()) * share))
                < 0.01);
    }
    f.scene.step(1);
    QCOMPARE(f.real("floatProgress"), 1.0);
    QCOMPARE(f.part("hintItem")->opacity(), 1.0);
    QVERIFY(!f.hasSprings());
    QVERIFY(!f.item->property("sprung").toBool());
}

// The style's TextField gives its decoration the focus: the label floats by the spring
void tst_TextFieldSpring::theTextFieldOfTheStyle()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 300; height: 120\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "TextField { objectName: \"field\"; x: 10; y: 30; width: 280; "
                       "labelText: \"Label\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QVERIFY(field);
    QQuickItem *label = field->property("labelItem").value<QQuickItem *>();
    QVERIFY(label);
    scene.step(0);
    scene.step(16);
    const double restY = label->y();
    field->forceActiveFocus();
    if (!field->hasActiveFocus())
        QSKIP("The window of the scene has no focus.");
    const SpringSimulation up(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    scene.step(0);
    scene.step(40);
    const double early = label->y();
    scene.step(1500);
    scene.step(16);
    const double floatedY = label->y();
    QVERIFY(floatedY < restY - 5);
    QVERIFY2(qAbs(early - (restY + (floatedY - restY) * up.x(0.040))) < 0.01,
             qPrintable(QStringLiteral("%1 %2 %3").arg(restY).arg(early).arg(floatedY)));
}

// The same when becoming enabled is the first thing that changes under that level
void tst_TextFieldSpring::borderBecomingEnabledAsTheFirstChange()
{
    Field f(expressive, "enabled: false");
    QVERIFY(!f.hasSprings());
    const QColor disabled = f.color("borderColor");
    f.set("enabled", true);
    QVERIFY(f.hasSprings());
    QVERIFY(f.color("borderColorOfState") != disabled);
    QCOMPARE(f.color("borderColor"), f.color("borderColorOfState"));
    f.scene.step(0);
    f.scene.step(8);
    QCOMPARE(f.color("borderColor"), f.color("borderColorOfState"));
    QCOMPARE(f.real("borderWidth"), 1.0);
}

// Below 0 the label is carried on beyond its resting place and grows from its start, as
// Compose's is (TextFieldImpl.kt:1153, 1951): in a filled field too
void tst_TextFieldSpring::filledLabelIsCarriedBelowItsRest()
{
    SteppedScene scene("Item { width: 300; height: 120; Theme.brightness: Theme.Light\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "TextFieldDecoration { objectName: \"field\"; width: 280; "
                       "labelText: \"Label\"; filled: true; focused: true\n"
                       "Component.onCompleted: completed = true } }");
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QQuickItem *label = field->property("labelItem").value<QQuickItem *>();
    scene.step(0);
    const double floatedY = label->y();
    const double floatedX = label->x();
    field->setProperty("focused", false);
    scene.step(0);
    scene.step(1500);
    const double restY = label->y();
    const double restX = label->x();
    QVERIFY(restY > floatedY + 5);
    field->setProperty("focused", true);
    scene.step(0);
    scene.step(1500);
    field->setProperty("focused", false);
    const SpringSimulation down(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    scene.step(0);
    int below = 0;
    for (int at = 8; at <= 240; at += 8) {
        scene.step(8);
        const double p = down.x(at / 1000.0);
        below += p < 0.0;
        QVERIFY(qAbs(label->y() - (restY + (floatedY - restY) * p)) < 1e-9);
        QVERIFY(qAbs(label->x() - (restX + (floatedX - restX) * p)) < 1e-9);
    }
    QVERIFY(below > 5);
}

// The underline has the width of its spring also between whole pixels: its edges are
// antialiased while springs move the field, as Compose's indicator is drawn
// (TextFieldImpl.kt:2133-2138; its track shows 2.08 on a way from 1 to 2)
void tst_TextFieldSpring::underlineIsDrawnAsWideAsItsSpring()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 300; height: 120\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "TextField { objectName: \"field\"; x: 10; y: 30; width: 280; "
                       "filled: true; labelText: \"Label\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QQuickItem *line = field->property("indicatorItem").value<QQuickItem *>();
    QVERIFY(line);
    scene.step(0);
    scene.step(16);
    QCOMPARE(line->height(), 1.0);
    QVERIFY(!line->antialiasing());
    field->forceActiveFocus();
    if (!field->hasActiveFocus())
        QSKIP("The window of the scene has no focus.");
    scene.step(0);
    double widest = 0.0;
    for (int i = 0; i < 40; ++i) {
        scene.step(8);
        widest = std::max(widest, line->height());
        if (i < 20)
            QVERIFY(line->antialiasing());
    }
    QVERIFY2(widest > 2.05 && widest < 2.1, qPrintable(QString::number(widest)));
    // at rest its edges lie on whole pixels again, as those of a field that never moved
    scene.step(1500);
    QCOMPARE(line->height(), 2.0);
    QVERIFY(!line->antialiasing());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TextFieldSpring>(argc, argv);
}

#include "tst_textfieldspring.moc"
