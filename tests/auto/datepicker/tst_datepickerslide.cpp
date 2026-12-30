// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "../spring/dampedspring.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>

#include <utility>

using namespace Qt::StringLiterals;

// DatePickerSlide at moments of its ways, on the test's own clock (ink/steppedscene.h), against the
// springs that Compose gives the switch between its calendar and its field (compose material3
// 1.5.0: DatePicker.kt:1489-1535).
class tst_DatePickerSlide : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void asTheOriginal_data();
    void asTheOriginal();
    void backAgainOnTheWay();
    void outAgainOnTheWay();
    void anewWhereItComesBack();
    void contentThatGoes();
    void withoutAWay_data();
    void withoutAWay();
    void firstIsNoChange();
    void endsWithSprings_data();
    void endsWithSprings();
    void destroyedOnTheWay_data();
    void destroyedOnTheWay();
};

namespace {

// compose material3 1.5.0: tokens/ExpressiveMotionTokens.kt:22-29, StandardMotionTokens.kt:20-27
constexpr Spring expressiveSpatial { 380.0, 0.8 };
constexpr Spring standardSpatial { 700.0, 0.9 };
constexpr Spring defaultEffects { 1600.0, 1.0 };
constexpr Spring fastEffects { 3800.0, 1.0 };
// compose animation 1.12.0: EnterExitTransition.kt:1253-1261
constexpr Spring backAgain { 400.0, 1.0 };

constexpr double tolerance = 0.0005;

QByteArray slideScene(const char *style, const char *shown, const char *more = "")
{
    return QByteArray("Item { id: root; width: 100; height: 100\n"
                      "Theme.styleVariant: Theme.Material3Expressive\n")
            + style + "\nproperty bool wanted: " + shown
            + "\nproperty string said: \"\"\n"
              "function say(text) { root.said += text + \" \" }\n"
              "Item { id: holder; width: 100; height: 100\n"
              "DatePickerSlide { id: slide; objectName: \"slide\"; shown: root.wanted\n"
              "onThereChanged: root.say(slide.there ? \"there\" : \"gone\")\n"
              "onMovingChanged: root.say(slide.moving ? \"moves\" : \"rests\")\n"
            + more + " } } }";
}

double number(const QObject *slide, const char *name)
{
    return slide->property(name).toDouble();
}

} // namespace

#define COMPARE_AT(slide, wantedAway, wantedOpacity)                                             \
    QVERIFY2(qAbs(number(slide, "away") - (wantedAway)) <= tolerance,                            \
             qPrintable(u"away %1, not %2"_s.arg(number(slide, "away")).arg(wantedAway)));       \
    QVERIFY2(qAbs(number(slide, "opacity") - (wantedOpacity)) <= tolerance,                      \
             qPrintable(u"opacity %1, not %2"_s.arg(number(slide, "opacity")).arg(wantedOpacity)))

void tst_DatePickerSlide::init()
{
    QTest::failOnWarning(QRegularExpression(
            u"TypeError|ReferenceError|Binding loop|invalid context|Cannot set"_s));
}

void tst_DatePickerSlide::asTheOriginal_data()
{
    QTest::addColumn<bool>("in");
    QTest::addColumn<bool>("standard");
    QTest::newRow("in") << true << false;
    QTest::newRow("out") << false << false;
    QTest::newRow("in, standard scheme") << true << true;
    QTest::newRow("out, standard scheme") << false << true;
}

void tst_DatePickerSlide::asTheOriginal()
{
    QFETCH(bool, in);
    QFETCH(bool, standard);

    SteppedScene scene(slideScene(standard ? "Theme.motionScheme: Theme.StandardMotion" : "",
                                  in ? "false" : "true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *slide = scene.find<QObject>(u"slide"_s);
    QVERIFY(slide);
    const double from = in ? 1.0 : 0.0;
    scene.root()->setProperty("wanted", in);
    scene.step(0);
    // it is there from the first moment on, where it comes from
    COMPARE_AT(slide, from, 1.0 - from);
    QVERIFY(slide->property("there").toBool());
    const Spring place = standard ? standardSpatial : expressiveSpatial;
    const Spring fade = in ? defaultEffects : fastEffects;
    int now = 0;
    for (const int time : { 8, 24, 48, 96, 160, 200, 240 }) {
        scene.step(time - now);
        now = time;
        COMPARE_AT(slide, place.at(time / 1000.0, from, 1.0 - from).first,
                   fade.at(time / 1000.0, 1.0 - from, from).first);
    }
    // the expressive spring is beyond its end by now
    if (!standard)
        QVERIFY(in ? number(slide, "away") < 0.0 : number(slide, "away") > 1.0);
    scene.step(1500);
    QCOMPARE(number(slide, "away"), 1.0 - from);
    QCOMPARE(number(slide, "opacity"), from);
    QCOMPARE(slide->property("there").toBool(), in);
    QCOMPARE(slide->property("moving").toBool(), false);
}

// From where it is, with the velocity it has, by the spring of AnimatedContent itself
void tst_DatePickerSlide::backAgainOnTheWay()
{
    SteppedScene scene(slideScene("", "true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *slide = scene.find<QObject>(u"slide"_s);
    QVERIFY(slide);
    scene.root()->setProperty("wanted", false);
    scene.step(0);
    scene.step(40);
    const auto [away, speed] = expressiveSpatial.at(0.04, 0.0, 1.0);
    const auto [opacity, fading] = fastEffects.at(0.04, 1.0, 0.0);
    COMPARE_AT(slide, away, opacity);
    scene.root()->setProperty("wanted", true);
    scene.step(0);
    COMPARE_AT(slide, away, opacity);
    int now = 0;
    for (const int time : { 8, 32, 80, 160 }) {
        scene.step(time - now);
        now = time;
        COMPARE_AT(slide, backAgain.at(time / 1000.0, away, 0.0, speed).first,
                   backAgain.at(time / 1000.0, opacity, 1.0, fading).first);
    }
    scene.step(1500);
    QCOMPARE(number(slide, "away"), 0.0);
    QCOMPARE(number(slide, "opacity"), 1.0);
    QVERIFY(slide->property("there").toBool());
}

void tst_DatePickerSlide::outAgainOnTheWay()
{
    SteppedScene scene(slideScene("", "false"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *slide = scene.find<QObject>(u"slide"_s);
    QVERIFY(slide);
    scene.root()->setProperty("wanted", true);
    scene.step(0);
    scene.step(40);
    const auto [away, speed] = expressiveSpatial.at(0.04, 1.0, 0.0);
    const auto [opacity, fading] = defaultEffects.at(0.04, 0.0, 1.0);
    scene.root()->setProperty("wanted", false);
    scene.step(0);
    scene.step(32);
    COMPARE_AT(slide, expressiveSpatial.at(0.032, away, 1.0, speed).first,
               fastEffects.at(0.032, opacity, 0.0, fading).first);
    scene.step(1500);
    QCOMPARE(number(slide, "away"), 1.0);
    QVERIFY(!slide->property("there").toBool());
}

void tst_DatePickerSlide::anewWhereItComesBack()
{
    SteppedScene scene(slideScene("", "true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    scene.root()->setProperty("said", QString());
    scene.root()->setProperty("wanted", false);
    scene.step(0);
    scene.step(40);
    QCOMPARE(scene.root()->property("said").toString(), u"moves "_s);
    scene.root()->setProperty("wanted", true);
    QCOMPARE(scene.root()->property("said").toString(), u"moves gone there "_s);
    scene.step(0);
    scene.step(1500);
    QCOMPARE(scene.root()->property("said").toString(), u"moves gone there rests "_s);
}

// It gives up the focus, and the Tab key does not come to it, also where it had the focus
void tst_DatePickerSlide::contentThatGoes()
{
    SteppedScene scene(slideScene("FocusScope { id: box; focus: true; width: 9; height: 9\n"
                                  "Item { objectName: \"inner\"; width: 9; height: 9\n"
                                  "focus: true; activeFocusOnTab: true } }",
                                  "true", "content: box\n"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *inner = scene.find(u"inner"_s);
    QVERIFY(inner);
    QVERIFY(inner->hasActiveFocus());
    scene.root()->setProperty("wanted", false);
    QVERIFY(!inner->hasActiveFocus());
    QVERIFY(!inner->activeFocusOnTab());
    QVERIFY(inner->isEnabled());
}

void tst_DatePickerSlide::withoutAWay_data()
{
    QTest::addColumn<QByteArray>("style");
    QTest::addColumn<bool>("hidden");
    QTest::newRow("Material 3") << QByteArray("Theme.styleVariant: Theme.Material3") << false;
    QTest::newRow("nobody sees it") << QByteArray() << true;
}

void tst_DatePickerSlide::withoutAWay()
{
    QFETCH(QByteArray, style);
    QFETCH(bool, hidden);

    QByteArray page = slideScene("", "true");
    if (!style.isEmpty())
        page.replace("Theme.styleVariant: Theme.Material3Expressive", style);
    SteppedScene scene(page);
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *slide = scene.find<QObject>(u"slide"_s);
    QVERIFY(slide);
    if (hidden)
        scene.root()->setVisible(false);
    scene.root()->setProperty("said", QString());
    scene.root()->setProperty("wanted", false);
    QCOMPARE(number(slide, "away"), 1.0);
    QCOMPARE(number(slide, "opacity"), 0.0);
    scene.root()->setProperty("wanted", true);
    QCOMPARE(number(slide, "away"), 0.0);
    QCOMPARE(number(slide, "opacity"), 1.0);
    QCOMPARE(scene.root()->property("said").toString(), u"gone there "_s);
}

void tst_DatePickerSlide::firstIsNoChange()
{
    for (const char *shown : { "true", "false" }) {
        SteppedScene scene(slideScene("", shown));
        QVERIFY2(scene.isValid(), "the page does not load");
        const auto *slide = scene.find<QObject>(u"slide"_s);
        QVERIFY(slide);
        const bool there = QByteArray(shown) == "true";
        QCOMPARE(slide->property("there").toBool(), there);
        QCOMPARE(slide->property("moving").toBool(), false);
        QCOMPARE(number(slide, "away"), there ? 0.0 : 1.0);
        QCOMPARE(number(slide, "opacity"), there ? 1.0 : 0.0);
    }
}

// The level goes back to Material 3 on the way: the way ends as it began, but the next change is
// one of Material 3, on the way too
void tst_DatePickerSlide::endsWithSprings_data()
{
    QTest::addColumn<bool>("again");
    QTest::newRow("goes on") << false;
    QTest::newRow("changes again") << true;
}

void tst_DatePickerSlide::endsWithSprings()
{
    QFETCH(bool, again);

    SteppedScene scene(slideScene("property bool plain: false", "true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *slide = scene.find<QObject>(u"slide"_s);
    QVERIFY(slide);
    scene.root()->setProperty("wanted", false);
    scene.step(0);
    scene.step(40);
    QObject *theme = nullptr;
    for (QObject *child : scene.root()->children()) {
        if (child->property("styleVariant").isValid())
            theme = child;
    }
    QVERIFY(theme);
    theme->setProperty("styleVariant", 0);
    scene.root()->setProperty("said", QString());
    if (again) {
        scene.root()->setProperty("wanted", true);
        COMPARE_AT(slide, 0.0, 1.0);
        QCOMPARE(scene.root()->property("said").toString(), u"gone there rests "_s);
    } else {
        scene.step(0);
        scene.step(40);
        COMPARE_AT(slide, expressiveSpatial.at(0.08, 0.0, 1.0).first,
                   fastEffects.at(0.08, 1.0, 0.0).first);
        QVERIFY(slide->property("moving").toBool());
        scene.step(1500);
        QVERIFY(!slide->property("moving").toBool());
        scene.root()->setProperty("wanted", true);
    }
    QVERIFY(!slide->property("moving").toBool());
    scene.root()->setProperty("wanted", false);
    QVERIFY(!slide->property("moving").toBool());
    QVERIFY(!slide->property("there").toBool());
}

void tst_DatePickerSlide::destroyedOnTheWay_data()
{
    QTest::addColumn<QByteArray>("signal");
    QTest::newRow("moving") << QByteArray("movingChanged");
    QTest::newRow("away") << QByteArray("awayChanged");
    QTest::newRow("opacity") << QByteArray("opacityChanged");
    QTest::newRow("there") << QByteArray("thereChanged");
    QTest::newRow("shown") << QByteArray("shownChanged");
}

// By C++, at once: destroy() of QML waits for the end of the turn
void tst_DatePickerSlide::destroyedOnTheWay()
{
    QFETCH(QByteArray, signal);

    SteppedScene scene(slideScene("", "false"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *slide = scene.find<QObject>(u"slide"_s);
    QVERIFY(slide);
    QObject outside;
    const QMetaObject *meta = slide->metaObject();
    const QMetaMethod told = meta->method(meta->indexOfSignal(signal + "()"));
    QVERIFY(told.isValid());
    bool gone = false;
    connect(slide, &QObject::destroyed, &outside, [&gone] { gone = true; });
    struct Ends : QObject
    {
        using QObject::QObject;
        int qt_metacall(QMetaObject::Call call, int id, void **arguments) override
        {
            id = QObject::qt_metacall(call, id, arguments);
            if (id == 0 && call == QMetaObject::InvokeMetaMethod)
                delete std::exchange(target, nullptr);
            return id;
        }
        QObject *target = nullptr;
    } ends;
    ends.target = slide;
    // the first number behind those of QObject: Ends has no meta-object of its own
    QVERIFY(QMetaObject::connect(slide, told.methodIndex(), &ends,
                                 QObject::staticMetaObject.methodCount()));
    slide->setProperty("shown", true);
    if (!gone) {
        scene.step(0);
        scene.step(40);
    }
    QVERIFY(gone);
    scene.step(40);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DatePickerSlide>(argc, argv);
}

#include "tst_datepickerslide.moc"
