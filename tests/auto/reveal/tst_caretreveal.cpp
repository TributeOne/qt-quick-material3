// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/easings.h"
#include "reveal/caretreveal.h"
#include "viewinsets/viewinsets.h"

#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <cmath>
#include <functional>

using Material3::CaretReveal;
using Material3::Cubic;
using Material3::ViewInsets;

// Hears of a signal that only has a name here: those of a Flickable
class Listener : public QObject
{
    Q_OBJECT

public:
    explicit Listener(const std::function<void()> &call) : m_call(call) { }

public slots:
    void heard() { m_call(); }

private:
    std::function<void()> m_call;
};

// A text field that keeps the line being edited in view, also above the keyboard, on the
// test's own clock (ink/steppedscene.h). There is no on-screen keyboard here: the test
// assigns ViewInsets.bottom.
//
// The rules are those of the source's EditableText (flutter 3.47.9: widgets/
// editable_text.dart:4557-4653): 20 around the line, 100 ms along fastOutSlowIn at the
// focus and at an edit, at once while the keyboard comes up, nothing while the line shows.
class tst_CaretReveal : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void focus_data();
    void focus();
    void focusAboveTheView();
    void focusUnderATopMargin_data();
    void focusUnderATopMargin();
    void curve_data();
    void curve();
    void lineOfThePlatform_data();
    void lineOfThePlatform();
    void lastField_data();
    void lastField();
    void fromFieldToField();
    void withoutAKeyboard();
    void tabToAFieldOutOfView();
    void padding_data();
    void padding();
    void changedPadding();

    void typing();
    void composing();
    void textSetByTheProgram();
    void typingWhileTheLineShows();

    void keyboardGrows_data();
    void keyboardGrows();
    void platformHearsThePlace_data();
    void platformHearsThePlace();
    void keyboardShrinks();
    void keyboardGoes();
    void firstAskDecides();
    void lowerFlickable();
    void flickableMovesDown();
    void biggerMarginLater();

    void dragWins();
    void otherWriterWins();
    void endsAFlingOfAnotherScroller_data();
    void endsAFlingOfAnotherScroller();
    void goesOnWhileThePageSpringsBack_data();
    void goesOnWhileThePageSpringsBack();
    void theSpringMayGoALittleTooFar();
    void aWriterPastTheEndWins();
    void roundedContentYIsNoOtherWriter();

    void nestedFlickables();
    void nestedFlickableUnderTheKeyboard();
    void listView_data();
    void listView();

    void dialogMovesOutOfTheWay_data();
    void dialogMovesOutOfTheWay();
    void fieldAtTheEndOfADialog_data();
    void fieldAtTheEndOfADialog();
    void dialogGetsLower_data();
    void dialogGetsLower();
    void bottomSheet();

    void readOnly();
    void disabled();
    void revealEnabled();
    void revealEnabledStopsTheScroll();
    void fieldIsDestroyed();
    void fieldIsMoved();
    void flickableIsDestroyed();
    void blurStopsTheScroll();
    void nothingIsLeft();
    void focusReturnsAtOnce_data();
    void focusReturnsAtOnce();
    void appTakesTheFocusMeanwhile_data();
    void appTakesTheFocusMeanwhile();

    void ownTextEdit();
    void ownTextEditLeavesNothing();
    void textAreaWithAFlickable();
    void inputIsReplaced();

    void onScreenAtOnceOverAnAnimatedLook();
};

static constexpr qreal tolerance = 0.01;
static constexpr qreal windowHeight = 600;
static constexpr qreal keyboard = 250;

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const qreal a = (actual);                                                             \
        const qreal e = (expected);                                                           \
        QVERIFY2(std::abs(a - e) < tolerance,                                                 \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a).arg(e)));                \
    } while (false)

// A field at a place of the page
static QByteArray fieldQml(const QByteArray &name, qreal y, const QByteArray &more = {})
{
    return "TextField { objectName: \"" + name + "\"; y: " + QByteArray::number(y)
            + "; width: 300; labelText: \"Name\"; " + more + " }\n";
}

// A page as high as the window that scrolls, with room for the keyboard. The platform is
// one whose cursor is as high as the line.
static QByteArray pageQml(const QByteArray &content,
                          const QByteArray &margin = "bottomMargin: ViewInsets.bottom",
                          const QByteArray &beside = {})
{
    return "Item { width: 360; height: 600; Theme.platform: Theme.Android\n"
           "Flickable { objectName: \"flick\"; anchors.fill: parent; contentHeight: 1200; "
            + margin + "\n" + content + "}\n" + beside
            + "Item { objectName: \"elsewhere\"; activeFocusOnTab: true } }";
}

static ViewInsets *insetsOf(const SteppedScene &scene)
{
    return qmlEngine(scene.root())->singletonInstance<ViewInsets *>("Material3", "ViewInsets");
}

// Draws a frame. No animation moves on: that is SteppedScene::step().
static void frame(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
}

// Time passes in frames of 10 ms
static void pass(SteppedScene &scene, int milliseconds)
{
    scene.step(0);
    for (int time = 0; time < milliseconds; time += 10) {
        scene.step(10);
        frame(scene);
    }
}

static qreal contentY(const QQuickItem *flickable)
{
    return flickable->property("contentY").toReal();
}

// The line of a field of the style, in the window
static QRectF lineOf(const QQuickItem *field)
{
    const auto *line = field->property("inputItem").value<QQuickItem *>();
    return line ? line->mapRectToScene(QRectF(0, 0, line->width(), line->height())) : QRectF();
}

// What is free between the line and the upper edge of a keyboard
static qreal roomBelow(const QQuickItem *field, qreal inset)
{
    return windowHeight - inset - lineOf(field).bottom();
}

static void focusField(QQuickItem *field, Qt::FocusReason reason = Qt::MouseFocusReason)
{
    field->forceActiveFocus(reason);
    QVERIFY(field->hasActiveFocus());
}

// How many are connected to a signal
static int receiverCount(const QObject *object, const char *signal)
{
    struct Access : QObject
    {
        static int of(const QObject *object, const char *signal)
        {
            return (object->*(&Access::receivers))(signal);
        }
    };
    return Access::of(object, signal);
}

void tst_CaretReveal::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
    QTest::qWait(50);
}

void tst_CaretReveal::focus_data()
{
    QTest::addColumn<qreal>("room");
    QTest::addColumn<qreal>("moved");

    QTest::newRow("under the edge") << -80.0 << 100.0;
    QTest::newRow("partly under the edge") << -10.0 << 30.0;
    QTest::newRow("within the padding") << 8.0 << 12.0;
    QTest::newRow("at the padding") << 20.0 << 0.0;
    QTest::newRow("clearly above") << 100.0 << 0.0;
}

// The keyboard is up, and the user goes to a field: as far as needed, and no further
void tst_CaretReveal::focus()
{
    QFETCH(qreal, room);
    QFETCH(qreal, moved);

    SteppedScene scene(pageQml(fieldQml("field", 100)));
    QVERIFY(scene.isValid());
    insetsOf(scene)->setBottom(keyboard);
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    field->setY(field->y() + roomBelow(field, keyboard) - room);
    frame(scene);
    COMPARE_NEAR(roomBelow(field, keyboard), room);

    focusField(field);
    QCOMPARE(contentY(flick), 0.0);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(contentY(flick), moved);
    pass(scene, 100);
    COMPARE_NEAR(contentY(flick), moved);
}

void tst_CaretReveal::focusAboveTheView()
{
    SteppedScene scene(pageQml(fieldQml("field", 200)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    flick->setProperty("contentY", 500);
    frame(scene);
    QVERIFY(lineOf(field).bottom() < 0);
    focusField(field, Qt::BacktabFocusReason);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(lineOf(field).top(), 20);
}

void tst_CaretReveal::focusUnderATopMargin_data()
{
    QTest::addColumn<qreal>("contentY");

    QTest::newRow("above the view") << 500.0;
    QTest::newRow("under the margin") << 200.0;
}

// A bar lies over the begin of the page, which has its height as the top margin: the line
// comes out from under it
void tst_CaretReveal::focusUnderATopMargin()
{
    QFETCH(qreal, contentY);

    SteppedScene scene(pageQml(fieldQml("field", 200), "topMargin: 80"));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    flick->setProperty("contentY", contentY);
    frame(scene);
    QVERIFY(lineOf(field).top() < 80);
    focusField(field, Qt::BacktabFocusReason);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(lineOf(field).top(), 100);
}

void tst_CaretReveal::curve_data()
{
    QTest::addColumn<int>("milliseconds");
    for (const int time : { 0, 20, 50, 70, 100 })
        QTest::addRow("%d", time) << time;
}

// flutter 3.47.9: widgets/editable_text.dart:4558-4559, animation/curves.dart:1867
void tst_CaretReveal::curve()
{
    QFETCH(int, milliseconds);

    SteppedScene scene(pageQml(fieldQml("field", 600)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    const qreal way = 20 - roomBelow(field, 0);
    QVERIFY(way > 50);
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(milliseconds);
    const Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };
    COMPARE_NEAR(contentY(flick), way * fastOutSlowIn.transform(milliseconds / 100.0));
}

void tst_CaretReveal::lineOfThePlatform_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<qreal>("room");

    // The source's caret is 2 higher than the line there (flutter 3.47.9:
    // rendering/editable.dart:2323-2325, 1833-1842), half of it on either side
    QTest::newRow("ios") << QByteArray("IOS") << 21.0;
    QTest::newRow("android") << QByteArray("Android") << 20.0;
}

void tst_CaretReveal::lineOfThePlatform()
{
    QFETCH(QByteArray, platform);
    QFETCH(qreal, room);

    SteppedScene scene(pageQml(fieldQml("field", 700, "Theme.platform: Theme." + platform)));
    QVERIFY(scene.isValid());
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), room);
}

void tst_CaretReveal::lastField_data()
{
    QTest::addColumn<QByteArray>("margin");
    QTest::addColumn<bool>("shows");

    QTest::newRow("with a margin") << QByteArray("bottomMargin: ViewInsets.bottom") << true;
    QTest::newRow("without") << QByteArray() << false;
    // the larger of the two covers, not the sum
    QTest::newRow("a larger margin")
            << QByteArray("bottomMargin: ViewInsets.bottom + 30") << true;
}

// The last field of a page comes above the keyboard only where the page gives the room
void tst_CaretReveal::lastField()
{
    QFETCH(QByteArray, margin);
    QFETCH(bool, shows);

    SteppedScene scene(pageQml(fieldQml("field", 1100), margin));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    insetsOf(scene)->setBottom(keyboard);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    if (shows) {
        const qreal covered = flick->property("bottomMargin").toReal();
        COMPARE_NEAR(roomBelow(field, covered), 20);
    } else {
        COMPARE_NEAR(contentY(flick), 600); // the end of the page
    }
}

void tst_CaretReveal::fromFieldToField()
{
    SteppedScene scene(pageQml(fieldQml("first", 100) + fieldQml("second", 400)
                               + fieldQml("third", 800)));
    QVERIFY(scene.isValid());
    insetsOf(scene)->setBottom(keyboard);
    auto *flick = scene.find(QStringLiteral("flick"));
    for (const char *name : { "first", "second", "third", "first" }) {
        auto *field = scene.find(QLatin1String(name));
        focusField(field, Qt::TabFocusReason);
        frame(scene);
        pass(scene, 100);
        QVERIFY2(lineOf(field).top() >= 20 - tolerance, name);
        QVERIFY2(roomBelow(field, keyboard) >= 20 - tolerance, name);
    }
    auto *first = scene.find(QStringLiteral("first"));
    COMPARE_NEAR(lineOf(first).top(), 20);
    QVERIFY(contentY(flick) > 0);
}

// The desktop: the focus brings a field into view there too
void tst_CaretReveal::withoutAKeyboard()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), 20);
}

void tst_CaretReveal::tabToAFieldOutOfView()
{
    SteppedScene scene(pageQml(fieldQml("first", 100) + fieldQml("second", 900)));
    QVERIFY(scene.isValid());
    focusField(scene.find(QStringLiteral("first")));
    frame(scene);
    QTest::keyClick(scene.root()->window(), Qt::Key_Tab);
    auto *second = scene.find(QStringLiteral("second"));
    QVERIFY(second->hasActiveFocus());
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(second, 0), 20);
}

void tst_CaretReveal::padding_data()
{
    QTest::addColumn<qreal>("padding");
    QTest::newRow("none") << 0.0;
    QTest::newRow("20") << 20.0;
    QTest::newRow("more") << 72.0;
}

void tst_CaretReveal::padding()
{
    QFETCH(qreal, padding);

    SteppedScene scene(pageQml(
            fieldQml("field", 700, "scrollPadding: " + QByteArray::number(padding))));
    QVERIFY(scene.isValid());
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), padding);
}

// A new padding moves nothing by itself; the next look has it
void tst_CaretReveal::changedPadding()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *field = scene.find(QStringLiteral("field"));
    QCOMPARE(field->property("scrollPadding").toReal(), 20.0);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    field->setProperty("scrollPadding", 50);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), 20);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), 50);
}

// The user scrolls the field away, and it stays away until a key brings it back
void tst_CaretReveal::typing()
{
    SteppedScene scene(pageQml(fieldQml("field", 500)));
    QVERIFY(scene.isValid());
    insetsOf(scene)->setBottom(keyboard);
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    const qreal place = contentY(flick);
    QVERIFY(place > 0);

    flick->setProperty("contentY", 0);
    frame(scene);
    pass(scene, 200);
    QCOMPARE(contentY(flick), 0.0);

    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    QCOMPARE(field->property("text").toString(), QStringLiteral("a"));
    frame(scene);
    scene.step(0);
    scene.step(50);
    QVERIFY(contentY(flick) > 0 && contentY(flick) < place);
    scene.step(50);
    COMPARE_NEAR(contentY(flick), place);
}

// What an input method composes counts, before it is the text (the source has it in the
// field's value)
void tst_CaretReveal::composing()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    flick->setProperty("contentY", 0);
    frame(scene);
    QInputMethodEvent event(QStringLiteral("k"), {});
    QCoreApplication::sendEvent(field, &event);
    QCOMPARE(field->property("preeditText").toString(), QStringLiteral("k"));
    QCOMPARE(field->property("text").toString(), QString());
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), 20);
}

void tst_CaretReveal::textSetByTheProgram()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    flick->setProperty("contentY", 0);
    field->setProperty("text", QStringLiteral("a text"));
    frame(scene);
    pass(scene, 200);
    QCOMPARE(contentY(flick), 0.0);
}

void tst_CaretReveal::typingWhileTheLineShows()
{
    SteppedScene scene(pageQml(fieldQml("field", 100)));
    QVERIFY(scene.isValid());
    insetsOf(scene)->setBottom(keyboard);
    auto *flick = scene.find(QStringLiteral("flick"));
    focusField(scene.find(QStringLiteral("field")));
    frame(scene);
    QSignalSpy moved(flick, SIGNAL(contentYChanged()));
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(moved.size(), 0);
}

void tst_CaretReveal::keyboardGrows_data()
{
    QTest::addColumn<QByteArray>("margin");
    QTest::newRow("a page with a margin") << QByteArray("bottomMargin: ViewInsets.bottom");
    QTest::newRow("without") << QByteArray();
}

// The keyboard comes up over the field with the focus: in the frame of each new inset the
// line is above it, without an animation of its own
void tst_CaretReveal::keyboardGrows()
{
    QFETCH(QByteArray, margin);

    SteppedScene scene(pageQml(fieldQml("field", 450), margin));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    const qreal room = roomBelow(field, 0);
    for (qreal inset = 25; inset <= keyboard; inset += 25) {
        insetsOf(scene)->setBottom(inset);
        frame(scene);
        COMPARE_NEAR(roomBelow(field, inset), qMax(20.0, room - inset));
    }
    QVERIFY(contentY(flick) > 100);
    const qreal place = contentY(flick);
    pass(scene, 200);
    QCOMPARE(contentY(flick), place);
}

void tst_CaretReveal::platformHearsThePlace_data()
{
    QTest::addColumn<int>("steps");
    QTest::newRow("at once") << 1;
    QTest::newRow("with the keyboard") << 10;
}

// What the platform draws beside the text, the handles of a selection on iOS, is placed by what
// the input method knows of the field: that is where the field is when it has come to rest
void tst_CaretReveal::platformHearsThePlace()
{
    QFETCH(int, steps);

    SteppedScene scene(pageQml(fieldQml("field", 500)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    focusField(scene.find(QStringLiteral("field")));
    frame(scene);
    pass(scene, 100);
    auto *input = qobject_cast<QQuickItem *>(QGuiApplication::focusObject());
    QVERIFY(input);
    const qreal before = contentY(flick);
    for (int step = 1; step <= steps; ++step) {
        insetsOf(scene)->setBottom(keyboard * step / steps);
        frame(scene);
    }
    for (int i = 0; i < 5; ++i)
        pass(scene, 100);
    QVERIFY(contentY(flick) > before + 100);
    const QPointF known = QGuiApplication::inputMethod()->inputItemTransform().map(QPointF());
    COMPARE_NEAR(known.y(), input->mapToScene(QPointF()).y());
    COMPARE_NEAR(known.x(), input->mapToScene(QPointF()).x());
}

// A keyboard that covers less moves nothing, while the page may stand where it is
void tst_CaretReveal::keyboardShrinks()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    insetsOf(scene)->setBottom(keyboard);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    flick->setProperty("contentY", 100);
    frame(scene);
    QVERIFY(roomBelow(field, keyboard) < 0);
    for (qreal inset = keyboard - 50; inset >= 0; inset -= 50) {
        insetsOf(scene)->setBottom(inset);
        frame(scene);
        pass(scene, 20);
        QCOMPARE(contentY(flick), 100.0);
    }
}

// And back to the end of the page where it may not
void tst_CaretReveal::keyboardGoes()
{
    SteppedScene scene(pageQml(fieldQml("field", 1100)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    insetsOf(scene)->setBottom(keyboard);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QVERIFY(contentY(flick) > 600);
    insetsOf(scene)->setBottom(0);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 600.0);
}

// The focus and the keyboard in one frame: the first that asks decides about the 100 ms
// (flutter 3.47.9: widgets/editable_text.dart:4563-4568)
void tst_CaretReveal::firstAskDecides()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    COMPARE_NEAR(contentY(flick), 0); // it begins with a move that does not show
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 0);
    // the next inset is there at once, also on the way
    insetsOf(scene)->setBottom(keyboard + 10);
    frame(scene);
    COMPARE_NEAR(roomBelow(field, keyboard + 10), 20);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, keyboard + 10), 20);
}

// A page that makes the room itself: its Flickable ends 16 above the keyboard and has no
// margin. Nothing of it is covered, but it gets lower.
void tst_CaretReveal::lowerFlickable()
{
    SteppedScene scene("Item { width: 360; height: 600; Theme.platform: Theme.Android\n"
                       "Flickable { objectName: \"flick\"; width: 360; contentHeight: 570\n"
                       "height: 584 - ViewInsets.bottom\n"
                       + fieldQml("field", 500) + "} }");
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    const qreal room = roomBelow(field, 16);
    for (qreal inset = 25; inset <= keyboard; inset += 25) {
        insetsOf(scene)->setBottom(inset);
        frame(scene);
        COMPARE_NEAR(roomBelow(field, inset + 16), qMax(20.0, room - inset));
    }

    // lower once more, as a page that goes on making room
    flick->setHeight(flick->height() - 40);
    frame(scene);
    COMPARE_NEAR(flick->height() - lineOf(field).bottom(), 20);

    // the source's field does not look at that without a keyboard, and no more does this
    insetsOf(scene)->setBottom(0);
    flick->setProperty("height", 500);
    flick->setProperty("contentY", 0);
    frame(scene);
    flick->setHeight(300);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
}

// What the keyboard covers grows as well when the Flickable goes down
void tst_CaretReveal::flickableMovesDown()
{
    SteppedScene scene("Item { width: 360; height: 600; Theme.platform: Theme.Android\n"
                       "Item { objectName: \"holder\"; width: 360; height: 400\n"
                       "Flickable { objectName: \"flick\"; anchors.fill: parent\n"
                       "contentHeight: 1200\n"
                       + fieldQml("field", 250) + "} } }");
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    insetsOf(scene)->setBottom(200);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    scene.find(QStringLiteral("holder"))->setY(150);
    frame(scene);
    COMPARE_NEAR(roomBelow(field, 200), 20);
    const qreal place = contentY(flick);
    scene.find(QStringLiteral("holder"))->setY(0);
    frame(scene);
    QCOMPARE(contentY(flick), place);
}

// A page that gives its margin later than the keyboard comes
void tst_CaretReveal::biggerMarginLater()
{
    SteppedScene scene(pageQml(fieldQml("field", 1100), ""));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    insetsOf(scene)->setBottom(keyboard);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 600.0);
    flick->setProperty("bottomMargin", keyboard);
    frame(scene);
    COMPARE_NEAR(roomBelow(field, keyboard), 20);
}

// The user's finger during the 100 ms
void tst_CaretReveal::dragWins()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    SteppedScene scene(pageQml(fieldQml("field", 900)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    const qreal end = 20 - roomBelow(field, 0);
    QQuickWindow *window = scene.root()->window();

    QPoint finger(180, 300);
    QTest::touchEvent(window, touch).press(0, finger, window);
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(30);
    QVERIFY(contentY(flick) > 0);
    for (int i = 0; i < 8; ++i) {
        QTest::qWait(10);
        finger.ry() += 10;
        QTest::touchEvent(window, touch).move(0, finger, window);
        frame(scene);
    }
    QVERIFY(flick->property("dragging").toBool());
    const qreal dragged = contentY(flick);
    QVERIFY(dragged < end / 2);
    scene.step(30);
    scene.step(100);
    QCOMPARE(contentY(flick), dragged);

    // a key does not take the page out of the finger's hand
    QTest::keyClick(window, Qt::Key_A);
    frame(scene);
    scene.step(0);
    scene.step(100);
    QCOMPARE(contentY(flick), dragged);
    QTest::touchEvent(window, touch).release(0, finger, window);
}

// Somebody else writes contentY, as a scroller of the app's own does
void tst_CaretReveal::otherWriterWins()
{
    SteppedScene scene(pageQml(fieldQml("field", 900)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    focusField(scene.find(QStringLiteral("field")));
    frame(scene);
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 10);
    flick->setProperty("contentY", halfway - 3.3);
    scene.step(20);
    QCOMPARE(contentY(flick), halfway - 3.3);
    scene.step(100);
    QCOMPARE(contentY(flick), halfway - 3.3);
}

void tst_CaretReveal::endsAFlingOfAnotherScroller_data()
{
    QTest::addColumn<qreal>("start");
    QTest::addColumn<qreal>("speed");

    QTest::newRow("line above, going away") << 500.0 << 6.5;
    QTest::newRow("line above, coming back") << 500.0 << -0.5;
    QTest::newRow("line below, going away") << 100.0 << -1.5;
    // a whole number next to it would be taken for Qt's rounding
    QTest::newRow("the step away from a whole one") << 400 + 1.0 / 128 << 6.0;
    QTest::newRow("on a whole one") << 400.0 << 6.0;
}

// A scroller of the app's flings the page when the user types. It has been at it for a while
// and writes contentY first in every frame, until it hears that somebody else did. So it has
// to hear of it with the key: the source's animateTo() ends the fling (flutter 3.47.9:
// widgets/scroll_position_with_single_context.dart, animateTo -> beginActivity).
void tst_CaretReveal::endsAFlingOfAnotherScroller()
{
    QFETCH(qreal, start);
    QFETCH(qreal, speed);

    SteppedScene scene(pageQml(fieldQml("field", start > 300 ? 200 : 900)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);

    flick->setProperty("contentY", start);
    bool flings = true;
    bool writes = false;
    qreal written = start;
    Listener other([&] {
        const qreal now = contentY(flick);
        // what a native list scroller takes for Qt's rounding
        if (!writes && !(std::abs(now - written) < 1 && now == std::round(now)))
            flings = false;
    });
    connect(flick, SIGNAL(contentYChanged()), &other, SLOT(heard()));
    const auto fling = [&] {
        if (!flings)
            return;
        writes = true;
        written += speed;
        flick->setProperty("contentY", written);
        writes = false;
    };
    scene.step(0);
    for (int i = 0; i < 2; ++i) {
        fling();
        scene.step(10);
        frame(scene);
    }
    QVERIFY(flings);

    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    const qreal before = contentY(flick);
    frame(scene);
    QVERIFY(!flings);
    COMPARE_NEAR(contentY(flick), before); // nothing to be seen yet
    for (int i = 0; i < 12; ++i) {
        fling();
        scene.step(10);
        frame(scene);
    }
    QCOMPARE(field->property("text").toString(), QStringLiteral("a"));
    if (start > 300)
        COMPARE_NEAR(lineOf(field).top(), 20);
    else
        COMPARE_NEAR(roomBelow(field, 0), 20);
}

void tst_CaretReveal::goesOnWhileThePageSpringsBack_data()
{
    QTest::addColumn<bool>("pastTheEnd");
    QTest::addColumn<bool>("springFirst");

    QTest::newRow("before the begin, the spring writes first") << false << true;
    QTest::newRow("before the begin, the spring writes last") << false << false;
    QTest::newRow("past the end, the spring writes first") << true << true;
    QTest::newRow("past the end, the spring writes last") << true << false;
}

// The user types while a scroller of the app's has the page past an end of its content. It
// hears of our write and lets go, and then a page out of its bounds springs back, again after
// every write.
void tst_CaretReveal::goesOnWhileThePageSpringsBack()
{
    QFETCH(bool, pastTheEnd);
    QFETCH(bool, springFirst);

    SteppedScene scene(pageQml(fieldQml("field", pastTheEnd ? 200 : 900)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);

    const qreal last = flick->property("contentHeight").toReal() - flick->height();
    const qreal end = pastTheEnd ? last : 0;
    flick->setProperty("contentY", end + (pastTheEnd ? 80.3 : -80.3));
    bool writes = false;
    qreal place = contentY(flick);
    Listener other([&] {
        if (!writes)
            place = contentY(flick);
    });
    connect(flick, SIGNAL(contentYChanged()), &other, SLOT(heard()));
    const auto spring = [&] {
        if (pastTheEnd ? place <= end : place >= end)
            return;
        place += (end - place) * 0.1;
        writes = true;
        flick->setProperty("contentY", place);
        writes = false;
    };
    scene.step(0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    for (int i = 0; i < 13; ++i) {
        if (springFirst)
            spring();
        scene.step(10);
        if (!springFirst)
            spring();
        frame(scene);
    }
    if (pastTheEnd)
        COMPARE_NEAR(lineOf(field).top(), 20);
    else
        COMPARE_NEAR(roomBelow(field, 0), 20);
}

void tst_CaretReveal::theSpringMayGoALittleTooFar()
{
    SteppedScene scene(pageQml(fieldQml("field", 900)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    flick->setProperty("contentY", -2.3);
    scene.step(0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    flick->setProperty("contentY", 0.6);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 0), 20);
}

// Somebody who takes the page further out, or past the content's other end, is no spring
void tst_CaretReveal::aWriterPastTheEndWins()
{
    for (const qreal elsewhere : { -90.3, 40.3 }) {
        SteppedScene scene(pageQml(fieldQml("field", 900)));
        QVERIFY(scene.isValid());
        auto *flick = scene.find(QStringLiteral("flick"));
        focusField(scene.find(QStringLiteral("field")));
        frame(scene);
        pass(scene, 100);
        flick->setProperty("contentY", -80.3);
        scene.step(0);
        QTest::keyClick(scene.root()->window(), Qt::Key_A);
        frame(scene);
        flick->setProperty("contentY", elsewhere);
        pass(scene, 100);
        QCOMPARE(contentY(flick), elsewhere);
    }
}

// A Flickable puts contentY on a whole pixel when its height or its content's changes (Qt
// 6.11.3: qquickflickable.cpp, fixup()). That is nobody else.
void tst_CaretReveal::roundedContentYIsNoOtherWriter()
{
    SteppedScene scene(pageQml(fieldQml("field", 900.3)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(30);
    const qreal before = contentY(flick);
    QVERIFY(before != std::round(before));
    flick->setProperty("contentHeight", 1300);
    QCOMPARE(contentY(flick), std::round(contentY(flick)));
    QVERIFY(contentY(flick) != before);
    scene.step(70);
    COMPARE_NEAR(roomBelow(field, 0), 20);
}

// The inner one first, then what is left in the one around it, at the same time
void tst_CaretReveal::nestedFlickables()
{
    SteppedScene scene(pageQml("Flickable { objectName: \"inner\"; y: 450; width: 360\n"
                               "height: 200; contentHeight: 500\n"
                               + fieldQml("field", 300) + "}\n"));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *inner = scene.find(QStringLiteral("inner"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(50);
    QVERIFY(contentY(flick) > 0);
    QVERIFY(contentY(inner) > 0);
    scene.step(50);
    // 20 above the inner one's end at 650, which takes the outer one 50 further
    COMPARE_NEAR(inner->mapRectFromScene(lineOf(field)).bottom(), 180);
    COMPARE_NEAR(roomBelow(field, 0), 20);
    COMPARE_NEAR(contentY(flick), 50);
}

// Nothing of the inner one shows: the one around it brings it up
void tst_CaretReveal::nestedFlickableUnderTheKeyboard()
{
    SteppedScene scene(pageQml("Flickable { objectName: \"inner\"; y: 400; width: 360\n"
                               "height: 150; contentHeight: 500\n"
                               + fieldQml("field", 20) + "}\n"));
    QVERIFY(scene.isValid());
    auto *inner = scene.find(QStringLiteral("inner"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    pass(scene, 100);
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    COMPARE_NEAR(roomBelow(field, keyboard), 20);
    QCOMPARE(contentY(inner), 0.0);
}

void tst_CaretReveal::listView_data()
{
    QTest::addColumn<QByteArray>("direction");
    // a list that grows upwards has a negative originY
    QTest::newRow("downwards") << QByteArray("ListView.TopToBottom");
    QTest::newRow("upwards") << QByteArray("ListView.BottomToTop");
}

void tst_CaretReveal::listView()
{
    QFETCH(QByteArray, direction);

    SteppedScene scene("Item { width: 360; height: 600; Theme.platform: Theme.Android\n"
                       "ListView { objectName: \"flick\"; anchors.fill: parent; model: 40\n"
                       "bottomMargin: ViewInsets.bottom\n"
                       "verticalLayoutDirection: "
                       + direction
                       + "\ndelegate: TextField { required property int index\n"
                         "objectName: \"field\" + index; labelText: \"Name\"; width: 300 } } }");
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    QVERIFY(QMetaObject::invokeMethod(flick, "positionViewAtIndex", Q_ARG(int, 20),
                                      Q_ARG(int, 1))); // in the middle
    frame(scene);
    QQuickItem *field = nullptr;
    QVERIFY(QMetaObject::invokeMethod(flick, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, field),
                                      Q_ARG(int, 20)));
    QVERIFY(field);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    for (qreal inset = 50; inset <= 350; inset += 50) {
        insetsOf(scene)->setBottom(inset);
        frame(scene);
        QVERIFY(roomBelow(field, inset) >= 20 - tolerance);
    }
    COMPARE_NEAR(roomBelow(field, 350), 20);

    // scrolled far away, and typed
    flick->setProperty("contentY", contentY(flick) - 300);
    frame(scene);
    QVERIFY(roomBelow(field, 350) < 0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 350), 20);
}

// A popup of the style, whose content scrolls in the height it is given
static QByteArray popupQml(const QByteArray &type, const QByteArray &height,
                           const QByteArray &content)
{
    return "Item { width: 360; height: 600; Theme.platform: Theme.Android\n"
           "function openPopup() { popup.open() }\n"
            + type
            + " id: popup\n"
              "Flickable { objectName: \"flick\"; width: 260; height: parent.height\n"
              "implicitWidth: 260; implicitHeight: "
            + height + "; contentHeight: 600; clip: true\n" + content + "} } }";
}

static const QByteArray dialogType = "Dialog { title: \"Title\";";

static void openPopup(SteppedScene &scene)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openPopup"));
    scene.step(0);
    scene.step(300);
    frame(scene);
}

// Raises the keyboard, in so many steps of one frame of 10 ms each, and looks at every frame
// until what follows the keyboard has arrived
static void raiseKeyboard(SteppedScene &scene, int steps, const std::function<void()> &check)
{
    for (int step = 1; step <= steps + 15; ++step) {
        insetsOf(scene)->setBottom(keyboard * qMin(step, steps) / steps);
        scene.step(step == 1 ? 0 : 10);
        frame(scene);
        check();
    }
}

void tst_CaretReveal::dialogMovesOutOfTheWay_data()
{
    QTest::addColumn<int>("steps");
    QTest::newRow("frame by frame") << 20;
    QTest::newRow("in one step") << 1;
}

// A dialog follows the keyboard in 100 ms of its own. Until it has arrived the keyboard lies
// over it, which is no reason to scroll what is in it.
void tst_CaretReveal::dialogMovesOutOfTheWay()
{
    QFETCH(int, steps);

    SteppedScene scene(popupQml(dialogType, "150", fieldQml("field", 60)));
    QVERIFY(scene.isValid());
    openPopup(scene);
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    QVERIFY(flick && field);
    QCOMPARE(flick->height(), 150.0);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    // the keyboard will lie over the line where it is now
    QVERIFY(roomBelow(field, keyboard) < 20);
    raiseKeyboard(scene, steps, [&] { QCOMPARE(contentY(flick), 0.0); });
    QCOMPARE(flick->height(), 150.0);
    QVERIFY(roomBelow(field, keyboard) > 20);
}

void tst_CaretReveal::fieldAtTheEndOfADialog_data()
{
    dialogMovesOutOfTheWay_data();
}

// The field out of sight in the same dialog: it gets the focus as the keyboard comes
void tst_CaretReveal::fieldAtTheEndOfADialog()
{
    QFETCH(int, steps);

    SteppedScene scene(popupQml(dialogType, "150", fieldQml("field", 400)));
    QVERIFY(scene.isValid());
    openPopup(scene);
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    raiseKeyboard(scene, steps, [] {});
    COMPARE_NEAR(flick->height() - flick->mapRectFromScene(lineOf(field)).bottom(), 20);
    QVERIFY(roomBelow(field, keyboard) > 20);
}

void tst_CaretReveal::dialogGetsLower_data()
{
    dialogMovesOutOfTheWay_data();
}

// A dialog that is too high for the room above the keyboard gets lower, still after the
// keyboard stands
void tst_CaretReveal::dialogGetsLower()
{
    QFETCH(int, steps);

    SteppedScene scene(popupQml(dialogType, "440", fieldQml("field", 340)));
    QVERIFY(scene.isValid());
    openPopup(scene);
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    QCOMPARE(flick->height(), 440.0);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    raiseKeyboard(scene, steps, [&] {
        // in every frame as far as needed for the height of that frame
        const qreal room = flick->height() - flick->mapRectFromScene(lineOf(field)).bottom();
        QVERIFY(room >= 20 - tolerance);
        QVERIFY(contentY(flick) == 0 || room < 20 + tolerance);
    });
    QVERIFY(flick->height() < 250);
    QVERIFY(contentY(flick) > 0);
}

// A bottom sheet stays at the window's lower edge: there the keyboard covers its content
void tst_CaretReveal::bottomSheet()
{
    SteppedScene scene(popupQml("BottomSheet { isScrollControlled: true;", "400",
                                fieldQml("field", 250)));
    QVERIFY(scene.isValid());
    openPopup(scene);
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    COMPARE_NEAR(flick->mapToScene(QPointF(0, flick->height())).y(), windowHeight);
    focusField(field);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    for (qreal inset = 50; inset <= keyboard; inset += 50) {
        insetsOf(scene)->setBottom(inset);
        frame(scene);
        QVERIFY(roomBelow(field, inset) >= 20 - tolerance);
    }
    COMPARE_NEAR(roomBelow(field, keyboard), 20);
}

// A read-only field scrolls nothing, at the focus and under a growing keyboard (the source:
// flutter 3.47.9: widgets/editable_text.dart:4947, not :4650)
void tst_CaretReveal::readOnly()
{
    SteppedScene scene(pageQml(fieldQml("field", 700, "readOnly: true")));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    focusField(scene.find(QStringLiteral("field")));
    frame(scene);
    pass(scene, 100);
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
}

void tst_CaretReveal::disabled()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 0);
    field->setEnabled(false);
    QVERIFY(!field->hasActiveFocus());
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    pass(scene, 100);
    // the margin has changed, at which Qt puts contentY on a whole pixel
    QCOMPARE(contentY(flick), std::round(halfway));
}

// It is asked in the frame that would scroll, not at the focus
void tst_CaretReveal::revealEnabled()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    QCOMPARE(field->property("revealEnabled").toBool(), true);
    focusField(field);
    QVERIFY(field->setProperty("revealEnabled", false));
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    QCOMPARE(contentY(flick), 0.0);

    // on again: nothing by itself, the next look scrolls
    field->setProperty("revealEnabled", true);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    insetsOf(scene)->setBottom(keyboard + 10);
    frame(scene);
    COMPARE_NEAR(roomBelow(field, keyboard + 10), 20);

    // off at the focus, on before the frame
    flick->setProperty("contentY", 0);
    focusField(scene.find(QStringLiteral("elsewhere")));
    field->setProperty("revealEnabled", false);
    focusField(field);
    field->setProperty("revealEnabled", true);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, keyboard + 10), 20);
}

void tst_CaretReveal::revealEnabledStopsTheScroll()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 0);
    field->setProperty("revealEnabled", false);
    pass(scene, 100);
    QCOMPARE(contentY(flick), halfway);
    field->setProperty("revealEnabled", true);
    pass(scene, 100);
    QCOMPARE(contentY(flick), halfway);
}

void tst_CaretReveal::fieldIsDestroyed()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    // with a look due, too
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    delete field;
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    pass(scene, 100);
    // the margin has changed, at which Qt puts contentY on a whole pixel
    QCOMPARE(contentY(flick), std::round(halfway));
}

// The field is moved to another page while the 100 ms run: the first one stops, and what
// comes next counts for the second
void tst_CaretReveal::fieldIsMoved()
{
    SteppedScene scene(pageQml(
            fieldQml("field", 700), {},
            "Flickable { objectName: \"other\"; anchors.fill: parent; contentHeight: 1200 }\n"));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *other = scene.find(QStringLiteral("other"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 0);
    field->setParentItem(other->property("contentItem").value<QQuickItem *>());
    pass(scene, 100);
    QCOMPARE(contentY(flick), halfway);
    focusField(field);
    insetsOf(scene)->setBottom(100);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(roomBelow(field, 100), 20);
    QCOMPARE(contentY(flick), halfway);
}

void tst_CaretReveal::flickableIsDestroyed()
{
    SteppedScene scene(pageQml("Item { objectName: \"holder\"; width: 360; height: 1200\n"
                               "Flickable { objectName: \"inner\"; y: 500; width: 360\n"
                               "height: 300; contentHeight: 600\n"
                               + fieldQml("field", 400) + "} }"));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *inner = scene.find(QStringLiteral("inner"));
    auto *field = scene.find(QStringLiteral("field"));
    focusField(field);
    frame(scene);
    scene.step(0);
    scene.step(50);
    QVERIFY(contentY(inner) > 0);
    field->setParentItem(scene.root());
    delete inner;
    const qreal halfway = contentY(flick);
    pass(scene, 100);
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    // the margin has changed, at which Qt puts contentY on a whole pixel
    QCOMPARE(contentY(flick), std::round(halfway));
}

void tst_CaretReveal::blurStopsTheScroll()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    focusField(scene.find(QStringLiteral("field")));
    frame(scene);
    scene.step(0);
    scene.step(50);
    const qreal halfway = contentY(flick);
    QVERIFY(halfway > 0);
    focusField(scene.find(QStringLiteral("elsewhere")));
    pass(scene, 100);
    QCOMPARE(contentY(flick), halfway);
}

// The connections a field can have to what is around it
static QList<int> connectionsOf(const SteppedScene &scene, const QQuickItem *input)
{
    const QQuickItem *flick = scene.find(QStringLiteral("flick"));
    return {
        receiverCount(flick, SIGNAL(contentYChanged())),
        receiverCount(flick, SIGNAL(movementStarted())),
        receiverCount(flick, SIGNAL(bottomMarginChanged())),
        receiverCount(flick, SIGNAL(heightChanged())),
        receiverCount(flick, SIGNAL(yChanged())),
        receiverCount(scene.root(), SIGNAL(yChanged())),
        receiverCount(scene.root()->window(), SIGNAL(afterAnimating())),
        receiverCount(insetsOf(scene), SIGNAL(bottomChanged())),
        receiverCount(input, SIGNAL(textEdited())),
        receiverCount(input, SIGNAL(preeditTextChanged())),
    };
}

// A field costs nothing before its first focus and after the focus is gone, and while it
// has the focus nothing is done when the page is scrolled
void tst_CaretReveal::nothingIsLeft()
{
    SteppedScene scene(pageQml(fieldQml("field", 700)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    // the style's own binding to the preedit text ends with the first text
    field->setProperty("text", QStringLiteral("a"));
    const QList<int> before = connectionsOf(scene, field);
    QCOMPARE(field->findChildren<CaretReveal *>().size(), 0);

    focusField(field);
    QVERIFY(connectionsOf(scene, field) != before);
    QCOMPARE(field->findChildren<CaretReveal *>().size(), 1);
    frame(scene);
    scene.step(0);
    scene.step(50);
    QVERIFY(connectionsOf(scene, field).constFirst() > before.constFirst());
    pass(scene, 100);
    QCOMPARE(connectionsOf(scene, field).constFirst(), before.constFirst());
    QCOMPARE(receiverCount(scene.root()->window(), SIGNAL(afterAnimating())), before.at(6));

    // with the 100 ms running and a look due
    flick->setProperty("contentY", 0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    scene.step(0);
    scene.step(50);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    focusField(scene.find(QStringLiteral("elsewhere")));
    QCOMPARE(connectionsOf(scene, field), before);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(field->findChildren<CaretReveal *>().size(), 0);
}

void tst_CaretReveal::focusReturnsAtOnce_data()
{
    QTest::addColumn<QByteArray>("input");

    QTest::newRow("TextField") << QByteArray("TextField { labelText: \"Name\"");
    QTest::newRow("MultilineTextField") << QByteArray("MultilineTextField { labelText: \"Name\"");
    QTest::newRow("SearchBar") << QByteArray("SearchBar { text: \"Name\"");
    // which follows its cursor only for the style's controls
    QTest::newRow("SelectableText")
            << QByteArray("SelectableText { Theme.selectionControls: Theme.StyleControls; text: \"Name\"");
}

// The focus goes and comes back before the event loop has deleted what the input made for it:
// only the new one follows the input. Two would each take the other for the one that wins, and
// the one that is left to scroll would be the one that goes.
void tst_CaretReveal::focusReturnsAtOnce()
{
    QFETCH(QByteArray, input);

    SteppedScene scene(pageQml(input + "; objectName: \"field\"; y: 200; width: 300 }\n",
                               "topMargin: 80"));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    const QList<int> before = connectionsOf(scene, field);
    focusField(field);
    const QList<int> followed = connectionsOf(scene, field);
    QVERIFY(followed != before);
    focusField(scene.find(QStringLiteral("elsewhere")));
    flick->setProperty("contentY", 500);

    focusField(field);
    QCOMPARE(connectionsOf(scene, field), followed);
    frame(scene);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    pass(scene, 100);
    // a text that can only be read scrolls nothing (caretreveal.h)
    if (field->property("readOnly").toBool())
        COMPARE_NEAR(contentY(flick), 500);
    else
        QVERIFY2(contentY(flick) < 200, qPrintable(QString::number(contentY(flick))));
}

void tst_CaretReveal::appTakesTheFocusMeanwhile_data()
{
    QTest::addColumn<bool>("destroys");
    QTest::newRow("another item gets it") << false;
    QTest::newRow("the field is destroyed") << true;
}

// The app hears of every move of the page, and may take the focus or the field away then
void tst_CaretReveal::appTakesTheFocusMeanwhile()
{
    QFETCH(bool, destroys);

    for (const bool animated : { true, false }) {
        SteppedScene scene(pageQml(fieldQml("field", 450)));
        QVERIFY(scene.isValid());
        auto *flick = scene.find(QStringLiteral("flick"));
        QPointer<QQuickItem> field = scene.find(QStringLiteral("field"));
        auto *elsewhere = scene.find(QStringLiteral("elsewhere"));
        if (animated)
            insetsOf(scene)->setBottom(keyboard);
        focusField(field);
        frame(scene);
        COMPARE_NEAR(contentY(flick), 0);

        int moves = 0;
        Listener listener([&] {
            ++moves;
            if (destroys)
                delete field.data();
            else
                elsewhere->forceActiveFocus();
        });
        connect(flick, SIGNAL(contentYChanged()), &listener, SLOT(heard()));
        if (!animated)
            insetsOf(scene)->setBottom(keyboard);
        frame(scene);
        pass(scene, 100);
        QCOMPARE(moves, 1);
        QCOMPARE(field.isNull(), destroys);
    }
}

static QByteArray textEditQml(const QByteArray &more = {})
{
    return "TextEdit { id: notes; objectName: \"field\"; y: 100; width: 300; height: 800\n"
           "font.pixelSize: 16; activeFocusOnTab: true\n"
           "text: Array(30).fill(\"a line\").join(\"\\n\")\n"
           "CaretReveal { objectName: \"reveal\"; input: notes; "
            + more + " } }\n";
}

static QRectF cursorOf(const QQuickItem *input)
{
    return input->mapRectToScene(input->property("cursorRectangle").toRectF());
}

// Another input of the app's, with more than one line
void tst_CaretReveal::ownTextEdit()
{
    SteppedScene scene(pageQml(textEditQml()));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *notes = scene.find(QStringLiteral("field"));
    notes->setProperty("cursorPosition", 0);
    focusField(notes);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);

    notes->setProperty("cursorPosition", 20 * 7);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0); // a cursor alone moves nothing
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    COMPARE_NEAR(windowHeight - keyboard - cursorOf(notes).bottom(), 20);

    notes->setProperty("cursorPosition", 0);
    flick->setProperty("contentY", 500);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(cursorOf(notes).top(), 20);
}

void tst_CaretReveal::ownTextEditLeavesNothing()
{
    SteppedScene scene(pageQml(textEditQml()));
    QVERIFY(scene.isValid());
    auto *notes = scene.find(QStringLiteral("field"));
    const QList<int> before = connectionsOf(scene, notes);
    focusField(notes);
    QVERIFY(connectionsOf(scene, notes) != before);
    frame(scene);
    focusField(scene.find(QStringLiteral("elsewhere")));
    QCOMPARE(connectionsOf(scene, notes), before);
}

// Qt's TextArea scrolls its own Flickable to the cursor when the cursor moves, in the whole
// height, keyboard or not (Qt 6.11.3: qquicktextarea.cpp, ensureCursorVisible()). The two
// end in one place and stay there.
void tst_CaretReveal::textAreaWithAFlickable()
{
    SteppedScene scene(
            "import QtQuick.Templates as T\n"
            "Item { width: 360; height: 600\n"
            "Flickable { objectName: \"flick\"; anchors.fill: parent\n"
            "bottomMargin: ViewInsets.bottom\n"
            "T.TextArea.flickable: T.TextArea { id: notes; objectName: \"field\"\n"
            "font.pixelSize: 16; implicitWidth: contentWidth; implicitHeight: contentHeight\n"
            "text: Array(60).fill(\"a line\").join(\"\\n\")\n"
            "CaretReveal { input: notes; scrollPadding: 0 } } } }");
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *notes = scene.find(QStringLiteral("field"));
    QVERIFY(notes);
    focusField(notes);
    notes->setProperty("cursorPosition", 20 * 7); // the 21st line
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    insetsOf(scene)->setBottom(keyboard);
    frame(scene);
    COMPARE_NEAR(windowHeight - keyboard - cursorOf(notes).bottom(), 0);

    for (int i = 0; i < 5; ++i) {
        QTest::keyClick(scene.root()->window(), Qt::Key_Return);
        frame(scene);
        pass(scene, 100);
        COMPARE_NEAR(windowHeight - keyboard - cursorOf(notes).bottom(), 0);
        const qreal place = contentY(flick);
        pass(scene, 100);
        QCOMPARE(contentY(flick), place);
    }

    flick->setProperty("contentY", 0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(windowHeight - keyboard - cursorOf(notes).bottom(), 0);
}

// Another input while the first one has the focus
void tst_CaretReveal::inputIsReplaced()
{
    SteppedScene scene(pageQml(
            "TextInput { id: first; objectName: \"first\"; y: 700; width: 300 }\n"
            "TextInput { id: second; objectName: \"second\"; y: 900; width: 300 }\n"
            "CaretReveal { objectName: \"reveal\"; input: first }\n"));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *second = scene.find(QStringLiteral("second"));
    auto *reveal = scene.find<CaretReveal>(QStringLiteral("reveal"));
    QVERIFY(reveal);
    QCOMPARE(reveal->scrollPadding(), 20.0);
    QCOMPARE(reveal->isRevealEnabled(), true);
    focusField(second);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
    reveal->setInput(second);
    frame(scene);
    pass(scene, 100);
    COMPARE_NEAR(windowHeight - cursorOf(second).bottom(), 20);
    reveal->setInput(nullptr);
    flick->setProperty("contentY", 0);
    QTest::keyClick(scene.root()->window(), Qt::Key_A);
    frame(scene);
    pass(scene, 100);
    QCOMPARE(contentY(flick), 0.0);
}

// The drag of a selection brings the line into view at once and without scrollPadding
// (showCaretOnScreen()), also where an animated look is due in the same frame: here the focus's
void tst_CaretReveal::onScreenAtOnceOverAnAnimatedLook()
{
    SteppedScene scene(pageQml(fieldQml("field", 600)));
    QVERIFY(scene.isValid());
    auto *flick = scene.find(QStringLiteral("flick"));
    auto *field = scene.find(QStringLiteral("field"));
    const qreal way = -roomBelow(field, 0);
    QVERIFY(way > 30);
    focusField(field);
    auto *reveal = field->findChild<CaretReveal *>();
    QVERIFY(reveal);
    reveal->showCaretOnScreen();
    frame(scene);
    COMPARE_NEAR(contentY(flick), way);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CaretReveal>(argc, argv);
}

#include "tst_caretreveal.moc"
