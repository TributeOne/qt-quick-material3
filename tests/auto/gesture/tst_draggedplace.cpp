// SPDX-License-Identifier: BSD-3-Clause
// What moves the content of a Flickable while a finger, or two on a touchpad, rest on it: another
// page, more or fewer of them, another size, a layout turned around. Each row is played three
// times: with the change made before the press, which is how the source has it and what is wanted,
// with a plain Flickable, and with a DraggedPlace. No row may be worse with it than without, and
// each says whether it helps there.
#include "swipes.h"

#include "gesture/draggedplace.h"
#include "gesture/pointervelocity.h"
#include "viewinsets/viewinsets.h"

#include <QtCore/QRegularExpression>
#include <QtQml/QQmlEngine>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

using Material3::DraggedPlace;
using Material3::ReleaseVelocity;
using Material3::ViewInsets;

static const double nothing = 0.001;

struct Names
{
    const char *place, *content, *margin, *start, *size, *dragging, *moving;
};
static const Names along[2] = {
    { "contentX", "contentWidth", "rightMargin", "leftMargin", "width", "draggingHorizontally",
      "movingHorizontally" },
    { "contentY", "contentHeight", "bottomMargin", "topMargin", "height", "draggingVertically",
      "movingVertically" }
};

struct Ends
{
    double content, start, wide;
};
struct Change
{
    const char *name;
    Ends before, after;
    double from, to;
    int sign = 1;
};
enum How { Slow, Fling, Momentum, Lost, NotInteractive, Hidden, Deleted, OwnMargin, Wider };
static const char *const hows[] = { "slow", "fling", "momentum", "finger lost", "interactive false",
                                    "hidden", "helper deleted", "own margin", "own margin before" };
struct Case
{
    bool pad = false;
    bool over = false;
    Change change;
    int direction = 1;
    How how = Slow;
    bool inTheDrag = false;
    bool vertical = false;
    bool caret = false;
};
Q_DECLARE_METATYPE(Case)

enum Variant { Wanted, Plain, Helped };

struct Result
{
    bool valid = false;
    bool active = true;
    // before the change, and after it: of the first step that counts what was before it
    double way = 0;
    QList<double> steps;
    QList<double> after;
    double rests = 0;
    double outer = 0;
    int started = 0, ended = 0, dragged = 0;
    // of DraggedPlace: the farthest that moved() came apart from the one before, from the change to
    // the lift, and the place the drag began at
    double farthestJump = 0, began = 0;
    // the times the place was not the one that moved() told last
    int untold = 0;
    // what was left changed
    QString left;
};

static Result play(const Case &c, Variant variant, double wayBefore)
{
    Result result;
    const Names &names = along[c.vertical];
    SteppedScene scene(
            "Item { id: scene; property real own: 0; width: 500; height: 600\n"
            "Theme.platform: Theme.Android\n"
            "Flickable { objectName: \"outer\"; width: 500; height: 600; contentHeight: "
            + QByteArray(c.caret ? "1200" : "600")
            + "; interactive: " + (c.caret ? "true" : "false")
            + "; bottomMargin: ViewInsets.bottom\n"
              "Flickable { objectName: \"view\"; width: 300; height: 300; clip: true\n"
              "contentWidth: 300; contentHeight: 300; flickableDirection: Flickable."
            + (c.vertical ? "VerticalFlick; bottomMargin" : "HorizontalFlick; rightMargin")
            + ": scene.own; boundsBehavior: Flickable."
            + (c.over ? "DragAndOvershootBounds" : "StopAtBounds")
            + (c.caret ? "\nTextField { objectName: \"field\"; width: 300; labelText: \"T\" }" : "")
            + " } } }");
    if (!scene.isValid())
        return result;
    auto *view = scene.find(QStringLiteral("view"));
    auto *outer = scene.find(QStringLiteral("outer"));
    auto *field = c.caret ? scene.find(QStringLiteral("field")) : nullptr;
    auto *insets = qmlEngine(scene.root())->singletonInstance<ViewInsets *>("Material3",
                                                                            "ViewInsets");
    const auto place = [&] { return view->property(names.place).toDouble(); };
    // as a part does it: size, margin, content, place
    const auto lay = [&](const Ends &ends, double at) {
        view->setProperty(names.size, ends.wide);
        view->setProperty(names.start, ends.start);
        view->setProperty(names.content, ends.content);
        view->setProperty(names.place, at);
    };
    const Change &change = c.change;
    double at = change.from;
    const double own = c.how == OwnMargin ? 20 : c.how == Wider ? 150 : 0;
    if (variant == Wanted) {
        scene.root()->setProperty("own", 2 * own);
        at = change.to + (change.sign - 1) * wayBefore;
        lay(change.after, at);
    } else {
        scene.root()->setProperty("own", own);
        lay(change.before, at);
    }
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const auto pass = [&](int frames) {
        for (int i = 0; i < frames; ++i) {
            scene.step(16);
            player.draw();
        }
    };
    if (field) {
        insets->setBottom(250);
        field->setY(at + 100);
        field->forceActiveFocus(Qt::TabFocusReason);
        pass(20);
        // the look at the focus may have moved it
        view->setProperty(names.place, at);
        outer->setProperty("contentY", 0.0);
    }
    pass(2);
    ReleaseVelocity fingers;
    fingers.setTracker(ReleaseVelocity::ScrollView);
    fingers.setItem(view);
    std::unique_ptr<DraggedPlace> helper;
    double heard = place();
    bool listens = false;
    const auto look = [&](QList<double> &to) {
        to << place();
        result.untold += helper && std::abs(heard - to.constLast()) > nothing;
    };
    if (variant == Helped) {
        helper = std::make_unique<DraggedPlace>();
        helper->follow(view, c.vertical ? Qt::Vertical : Qt::Horizontal, &fingers);
        QObject::connect(helper.get(), &DraggedPlace::moved, view, [&] {
            if (listens)
                result.farthestJump = std::max(result.farthestJump, std::abs(place() - heard));
            heard = place();
        });
    }
    QSignalSpy started(view, SIGNAL(movementStarted()));
    QSignalSpy ended(view, SIGNAL(movementEnded()));
    QSignalSpy dragged(view, SIGNAL(draggingChanged()));

    const int each = c.how == Fling ? 12 : 6;
    const int count = c.how == Fling ? 9 : 14;
    const int milliseconds = c.how == Fling ? 8 : 16;
    const int changeAt = c.inTheDrag ? 7 : 0;
    const QPointF press(150, c.vertical && c.direction < 0 ? 170 : 250);
    const auto way = [&](double pixels) {
        return c.vertical ? QPointF(0, pixels * c.direction) : QPointF(pixels * c.direction, 0);
    };
    ulong time = SwipePlayer::later();
    if (c.pad)
        panAt(window, time, Qt::ScrollBegin, QPoint(), press);
    else
        touchAt(window, time, QEventPoint::Pressed, press);
    player.draw();

    const auto changeNow = [&](int step) {
        if (step != changeAt)
            return;
        result.way = place() - change.from;
        if (variant != Wanted) {
            if (c.how == Wider)
                scene.root()->setProperty("own", 2 * own);
            const double to = change.to + change.sign * result.way;
            lay(change.after, to);
            if (field)
                field->setY(field->y() + change.to - change.from);
        }
        pass(2);
        // what is laid out in a polish is there with it
        scene.frame();
        result.steps.clear();
        look(result.steps);
        listens = true;
    };
    changeNow(0);
    time += 500;
    bool down = true;
    for (int i = 1; i <= count; ++i) {
        time += ulong(milliseconds);
        if (down && c.pad)
            panAt(window, time, Qt::ScrollUpdate, (-way(each)).toPoint(), press);
        else if (down)
            touchAt(window, time, QEventPoint::Updated, press - way(each * i));
        player.draw();
        look(result.steps);
        changeNow(i);
        if (i == 6 && c.how == OwnMargin && variant != Wanted)
            scene.root()->setProperty("own", 2 * own);
        if (i == 8) {
            if (c.how == Lost) {
                QWindowSystemInterface::handleTouchCancelEvent<
                        QWindowSystemInterface::SynchronousDelivery>(window, time,
                                                                     timedTouchDevice());
                down = false;
            } else if (c.how == NotInteractive) {
                view->setProperty("interactive", false);
            } else if (c.how == Hidden) {
                view->setVisible(false);
            } else if (c.how == Deleted) {
                result.began = helper ? helper->dragBegan() : 0;
                helper.reset();
            }
        }
    }
    listens = false;
    if (helper)
        result.began = helper->dragBegan();
    const QPointF last = press - way(each * count);
    if (c.pad) {
        for (int i = 0; c.how == Momentum && i < 20; ++i) {
            time += 16;
            panAt(window, time, Qt::ScrollMomentum, (-way(6)).toPoint(), press);
            scene.step(16);
            player.draw();
            look(result.after);
        }
        panAt(window, time + (c.how == Momentum ? 16 : 200), Qt::ScrollEnd, QPoint(), press);
    } else if (down) {
        touchAt(window, time + (c.how == Fling ? 4 : 200), QEventPoint::Released, last);
    }
    look(result.after);
    if (c.how == Hidden)
        view->setVisible(true);
    view->setProperty("interactive", true);
    for (int i = 0; i < 400 && (i < 20 || view->property("moving").toBool()); ++i) {
        pass(1);
        look(result.after);
    }
    result.active = !scene.lostActivation();
    result.rests = place();
    result.outer = outer->property("contentY").toDouble();
    result.started = int(started.size());
    result.ended = int(ended.size());
    result.dragged = int(dragged.size());
    const auto same = [&](const char *name, double wanted) {
        const double is = view->property(name).toDouble();
        if (std::abs(is - wanted) > nothing)
            result.left += QStringLiteral("%1 %2 not %3 ")
                                   .arg(QLatin1String(name)).arg(is).arg(wanted);
    };
    same(names.margin, 2 * own);
    same(names.content, change.after.content);
    same(names.start, change.after.start);
    same(names.size, change.after.wide);
    same("originX", 0);
    same("originY", 0);
    // what is bound to it goes on
    scene.root()->setProperty("own", 7);
    same(names.margin, 7);
    if (field)
        insets->setBottom(0);
    result.valid = true;
    return result;
}

// How far from how it is to be
struct Off
{
    // the steps that do not follow the finger, the farthest place, the place it rests at, the
    // signals too many or too few, the page around it
    int steps = 0;
    double farthest = 0, rests = 0, outer = 0;
    int signals_ = 0;
    bool left = false;
};

static Off offOf(const Result &is, const Result &wanted)
{
    Off off;
    const qsizetype count = std::min(is.steps.size(), wanted.steps.size());
    for (qsizetype i = 0; i < count; ++i) {
        off.farthest = std::max(off.farthest, std::abs(is.steps.at(i) - wanted.steps.at(i)));
        if (i > 0
            && std::abs(is.steps.at(i) - is.steps.at(i - 1) - wanted.steps.at(i)
                        + wanted.steps.at(i - 1)) > 1)
            ++off.steps;
    }
    for (qsizetype i = 0; i < std::min(is.after.size(), wanted.after.size()); ++i)
        off.farthest = std::max(off.farthest, std::abs(is.after.at(i) - wanted.after.at(i)));
    off.rests = std::abs(is.rests - wanted.rests);
    off.outer = std::abs(is.outer - wanted.outer);
    off.signals_ = std::abs(is.started - wanted.started) + std::abs(is.ended - wanted.ended)
            + std::abs(is.dragged - wanted.dragged);
    off.left = !is.left.isEmpty();
    return off;
}

static const char *verdict(const Off &off, const Off &plain)
{
    const bool worse = off.steps > plain.steps || off.farthest > plain.farthest + 1
            || off.rests > plain.rests + 1 || off.outer > plain.outer + 1
            || off.signals_ > plain.signals_ || (off.left && !plain.left);
    if (worse)
        return "WORSE";
    const bool better = off.steps < plain.steps || off.farthest < plain.farthest - 1
            || off.rests < plain.rests - 1 || off.outer < plain.outer - 1
            || off.signals_ < plain.signals_;
    return better ? "better" : "same";
}

static QString told(const Result &is, const Off &off)
{
    QStringList steps;
    for (qsizetype i = 1; i < std::min<qsizetype>(is.steps.size(), 5); ++i)
        steps << QString::number(is.steps.at(i) - is.steps.at(0), 'f', 0);
    return QStringLiteral("%1; wrong %2, off %3, rests %4 (%5), signals %6/%7/%8 %9")
            .arg(steps.join(u' ')).arg(off.steps).arg(off.farthest, 0, 'f', 0)
            .arg(is.rests, 0, 'f', 0).arg(off.rests, 0, 'f', 0).arg(is.started).arg(is.ended)
            .arg(is.dragged).arg(is.left);
}

class tst_DraggedPlace : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        SteppedScene scene("Item { width: 100; height: 100 }");
        QVERIFY(scene.isValid());
        QTest::qWait(50);
    }
    void underAFinger_data();
    void underAFinger();
    void atOddPlaces_data();
    void atOddPlaces();
    void endedByThePart_data();
    void endedByThePart();
    void swallowedByThePart_data();
    void swallowedByThePart();
    void putBack();
    void writtenBeforeTheDrag();
    void quickFlick();
    void touchpadHiddenAndShown();
    void letsGo_data();
    void letsGo();
    void goesInASignal_data();
    void goesInASignal();
};

void tst_DraggedPlace::underAFinger_data()
{
    QTest::addColumn<Case>("c");
    QTest::addColumn<bool>("helps");
    const Ends six { 1800, 0, 300 };
    const Change none { "nothing", six, six, 600, 600 };
    const Change inside { "a page inside the ends", six, six, 600, 1200 };
    const Change more { "last page, one more before it", six, { 2100, 0, 300 }, 1500, 1800 };
    const Change wider { "last page, wider", six, { 2400, 0, 400 }, 1500, 2000 };
    const Change widerBefore { "page before the last, wider", six, { 2400, 0, 400 }, 1200, 1600 };
    const Change fewerAfter { "one less, not at the new end", six, { 1500, 0, 300 }, 600, 900 };
    const Change margin { "beyond the old margin", six, six, 1500, 1700 };
    const Change fewer { "last page, one less before it", six, { 1500, 0, 300 }, 1500, 1200 };
    const Change between { "between the old end and the new one", six, { 2100, 0, 300 }, 1500,
                           1650 };
    const Ends turned { 300, 1500, 300 };
    const Change there { "turned around", six, turned, 600, -600, -1 };
    const Change back { "turned back", turned, six, -600, 600, -1 };
    // It helps where the place is between the ends of the press, with their margins of now. Not
    // where a page goes away and the content lies at the new end, the 8 rows of a last
    // page with one less before it that a finger pulls back to an earlier one: they are as in a
    // plain Flickable, since the same write lets a finger that pulls on past that end go too far.
    const auto add = [&](const Case &c) {
        const QByteArrayView name(c.change.name);
        const bool helps = name == inside.name || name == fewerAfter.name || name == margin.name
                || (name == there.name && !c.inTheDrag && c.how == Slow);
        QTest::addRow("%s, %s, %s%s, %s, %s%s%s", c.pad ? "touchpad" : "finger",
                      c.over ? "over the ends" : "stops at the ends", c.change.name,
                      c.inTheDrag ? " in the drag" : "",
                      c.direction > 0 ? "to later" : "to earlier", hows[c.how],
                      c.vertical ? ", vertical" : "", c.caret ? ", caret" : "")
                << c << helps;
    };
    for (const bool over : { false, true }) {
        for (const int direction : { 1, -1 }) {
            for (const bool pad : { false, true }) {
                for (const Change &change :
                     { none, inside, more, wider, widerBefore, fewer, fewerAfter })
                    add({ pad, over, change, direction });
            }
            for (const Change &change : { none, inside, more, wider, fewer, back, between })
                add({ false, over, change, direction, Fling });
            for (const Change &change : { none, inside, more, wider, fewer })
                add({ true, over, change, direction, Momentum });
            for (const How how : { Lost, NotInteractive, Hidden, Deleted, OwnMargin })
                add({ false, over, inside, direction, how });
            add({ false, over, margin, direction, Wider });
            for (const Change &change : { more, wider, fewer, there, back })
                add({ false, over, change, direction, Slow, true });
            for (const Change &change : { there, back, between })
                add({ false, over, change, direction });
            for (const Change &change : { inside, more }) {
                for (const bool caret : { false, true })
                    add({ false, over, change, direction, Slow, false, true, caret });
            }
        }
    }
}

void tst_DraggedPlace::underAFinger()
{
    QFETCH(Case, c);
    QFETCH(bool, helps);
    const Result plain = play(c, Plain, 0);
    const Result wanted = play(c, Wanted, plain.way);
    const Result helped = play(c, Helped, 0);
    QVERIFY(plain.valid && wanted.valid && helped.valid);
    if (!plain.active || !wanted.active || !helped.active) {
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))
            QFAIL("The application lost the activation offscreen.");
        QSKIP("The application lost the activation during a press; rerun.");
    }
    const Off byPlain = offOf(plain, wanted);
    const Off byHelped = offOf(helped, wanted);
    const QByteArray all = QStringLiteral("wanted %1 | plain %2 | helped %3")
                                   .arg(told(wanted, {}), told(plain, byPlain),
                                        told(helped, byHelped)).toUtf8();
    QVERIFY2(helped.left.isEmpty(), all);
    // moved() has told every place that was there after an event or a frame
    QVERIFY2(helped.untold == 0, qPrintable(QString::number(helped.untold)));
    // Where there is nothing to drag the wanted one has not moved
    if (!wanted.dragged) {
        const auto moved = [&](double at) { return std::abs(at - wanted.steps.at(0)) > nothing; };
        QVERIFY2(std::none_of(wanted.steps.cbegin(), wanted.steps.cend(), moved), all);
        QVERIFY2(std::none_of(wanted.after.cbegin(), wanted.after.cend(), moved), all);
    }
    QVERIFY2(QByteArrayView(verdict(byHelped, byPlain)) == (helps ? "better" : "same"), all);
    if (helps || QByteArrayView(c.change.name) == "nothing") {
        // it goes as if nothing had happened under the finger
        QVERIFY2(byHelped.steps == 0 && byHelped.farthest < 1 && byHelped.rests < 1
                         && byHelped.signals_ == 0,
                 all);
        const int each = c.how == Fling ? 12 : 6;
        QVERIFY2(helped.farthestJump < each + 1, qPrintable(QString::number(helped.farthestJump)));
        QVERIFY2(std::abs(helped.began - helped.steps.at(0)) < nothing,
                 qPrintable(QString::number(helped.began)));
    }
}

// A part around a Flickable, which may keep the events of a finger for itself
class Part : public QQuickItem
{
public:
    explicit Part(QQuickItem *parent) : QQuickItem(parent)
    {
        setSize(QSizeF(500, 600));
        setFiltersChildMouseEvents(true);
    }
    bool swallowsMoves = false;
    bool swallowsLifts = false;

protected:
    bool childMouseEventFilter(QQuickItem *, QEvent *event) override
    {
        const bool swallows = (event->type() == QEvent::TouchUpdate && swallowsMoves)
                || (event->type() == QEvent::TouchEnd && swallowsLifts);
        if (swallows)
            event->accept();
        return swallows;
    }
};

// Six pages in a part, with a DraggedPlace and a finger
struct Pages
{
    explicit Pages(double wide = 300, double scale = 1)
        : scene("Item { width: 500; height: 600\n"
                "Flickable { objectName: \"view\"; width: "
                + QByteArray::number(wide) + "; height: 300; contentWidth: 6 * width; scale: "
                + QByteArray::number(scale)
                + "\ntransformOrigin: Item.TopLeft; contentHeight: 300\n"
                  "flickableDirection: Flickable.HorizontalFlick\n"
                  "boundsBehavior: Flickable.StopAtBounds }\n"
                  "Flickable { objectName: \"other\"; y: 300; width: 300; height: 300\n"
                  "contentWidth: 1800; contentHeight: 300; contentX: 300 } }")
    {
        if (!scene.isValid())
            return;
        view = scene.find(QStringLiteral("view"));
        other = scene.find(QStringLiteral("other"));
        part = std::make_unique<Part>(scene.root());
        view->setParentItem(part.get());
        fingers.setTracker(ReleaseVelocity::ScrollView);
        fingers.setItem(view);
        helper = std::make_unique<DraggedPlace>();
        helper->follow(view, Qt::Horizontal, &fingers);
        QObject::connect(helper.get(), &DraggedPlace::moved, view, [this] { heard << place(); });
        player = std::make_unique<SwipePlayer>(scene.root()->window());
        draw();
    }

    double place() const { return view->property("contentX").toDouble(); }
    void go(double to) { view->setProperty("contentX", to); }
    void draw()
    {
        scene.step(16);
        player->draw();
    }
    void press()
    {
        at = 250;
        time = SwipePlayer::later();
        touchAt(scene.root()->window(), time, QEventPoint::Pressed, QPointF(at, 150));
        player->draw();
        time += 500;
    }
    // 6 to an earlier place of the window, as every step here
    void move()
    {
        time += 16;
        at -= 6;
        touchAt(scene.root()->window(), time, QEventPoint::Updated, QPointF(at, 150));
        player->draw();
    }
    // The event alone, with no frame after it: the window holds a move back
    void hold(QEventPoint::State state)
    {
        time += 4;
        if (state == QEventPoint::Updated)
            at -= 6;
        touchAt(scene.root()->window(), time, state, QPointF(at, 150));
    }
    void lift()
    {
        time += 200;
        touchAt(scene.root()->window(), time, QEventPoint::Released, QPointF(at, 150));
        player->draw();
    }

    SteppedScene scene;
    QQuickItem *view = nullptr;
    QQuickItem *other = nullptr;
    std::unique_ptr<Part> part;
    std::unique_ptr<SwipePlayer> player;
    ReleaseVelocity fingers;
    std::unique_ptr<DraggedPlace> helper;
    // the places that moved() came at
    QList<double> heard;
    double at = 0;
    ulong time = 0;
};

#define VERIFY_ACTIVE(pages)                                                                       \
    if ((pages).scene.lostActivation()) {                                                          \
        if (QGuiApplication::platformName() == QLatin1String("offscreen"))                         \
            QFAIL("The application lost the activation offscreen.");                               \
        QSKIP("The application lost the activation during a press; rerun.");                       \
    }

// The finger drags on from there, and moved() tells of nothing else
static void dragsOnFrom(Pages &pages, double from, double each)
{
    QSignalSpy dragged(pages.view, SIGNAL(draggingChanged()));
    pages.heard.clear();
    double before = pages.place();
    QCOMPARE(before, from);
    for (int i = 0; i < 14; ++i) {
        pages.move();
        const double step = pages.place() - before;
        QVERIFY2(std::abs(step) < 0.01 || std::abs(step - each) < 0.01,
                 qPrintable(QStringLiteral("move %1: %2").arg(i).arg(step)));
        before = pages.place();
    }
    QCOMPARE(int(dragged.size()), 1);
    QCOMPARE(pages.helper->dragBegan(), from);
    QVERIFY2(before > from + 5 * each, qPrintable(QString::number(before)));
    QVERIFY(!pages.heard.isEmpty());
    double told = from;
    for (const double at : std::as_const(pages.heard)) {
        QVERIFY2(std::abs(at - told - each) < 0.01, qPrintable(QString::number(at)));
        told = at;
    }
}

void tst_DraggedPlace::atOddPlaces_data()
{
    QTest::addColumn<double>("wide");
    QTest::addColumn<double>("scale");
    QTest::addColumn<double>("page");
    for (const double wide : { 300.0, 333.0, 301.3 }) {
        for (const double scale : { 1.0, 1.25, 1.5 }) {
            for (const double page : { 1.0, 5.0 / 3.0 }) {
                QTest::addRow("%g wide, scale %g, from page %g", wide, scale, page)
                        << wide << scale << page;
            }
        }
    }
}

// The place of the press is known again on parts of a pixel
void tst_DraggedPlace::atOddPlaces()
{
    QFETCH(double, wide);
    QFETCH(double, scale);
    QFETCH(double, page);
    Pages pages(wide, scale);
    QVERIFY(pages.scene.isValid());
    pages.go(page * wide);
    pages.draw();
    pages.press();
    pages.go(3 * wide);
    pages.scene.frame();
    dragsOnFrom(pages, 3 * wide, 6 / scale);
    if (QTest::currentTestFailed())
        return;
    pages.lift();
    VERIFY_ACTIVE(pages);
}

void tst_DraggedPlace::endedByThePart_data()
{
    QTest::addColumn<bool>("drags");
    QTest::newRow("in a drag") << true;
    QTest::newRow("before a drag") << false;
}

// A part ends a drag while the finger is down and brings the content back to where the press was:
// that is no first step
void tst_DraggedPlace::endedByThePart()
{
    QFETCH(bool, drags);
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    QSignalSpy dragged(pages.view, SIGNAL(draggingChanged()));
    pages.press();
    if (drags) {
        for (int i = 0; i < 14; ++i)
            pages.move();
        QVERIFY(pages.view->property("dragging").toBool());
        QVERIFY(pages.place() > 610);
    }
    QSignalSpy pressed(&pages.fingers, &ReleaseVelocity::pressed);
    QSignalSpy lifted(&pages.fingers, &ReleaseVelocity::lifted);
    pages.view->setProperty("interactive", false);
    pages.view->setProperty("interactive", true);
    const QPointF at(pages.at, 150);
    QWheelEvent end(at, pages.scene.root()->window()->mapToGlobal(at), QPoint(), QPoint(),
                    Qt::NoButton, Qt::NoModifier, Qt::ScrollEnd, false,
                    Qt::MouseEventSynthesizedByApplication);
    QCoreApplication::sendEvent(pages.view, &end);
    QVERIFY(!pages.view->property("dragging").toBool());
    // it is no finger's
    QCOMPARE(int(pressed.size()), 0);
    QCOMPARE(int(lifted.size()), 0);

    for (const double to : { 700.0, 650.0, 610.0, 600.0 }) {
        pages.heard.clear();
        pages.go(to);
        QCOMPARE(pages.place(), to);
        // Before a drag the last one looks like its first step, and comes with the next turn
        if (drags || to != 600)
            QCOMPARE(pages.heard, QList<double> { to });
        QCoreApplication::processEvents();
        QCOMPARE(pages.heard, QList<double> { to });
        pages.move();
        QCOMPARE(pages.place(), to);
    }
    pages.heard.clear();
    for (int i = 0; i < 5; ++i) {
        pages.move();
        pages.draw();
        QCOMPARE(pages.place(), 600.0);
    }
    pages.lift();
    pages.scene.frame();
    QCOMPARE(pages.place(), 600.0);
    QVERIFY(pages.heard.isEmpty());
    QCOMPARE(int(dragged.size()), drags ? 2 : 0);
    VERIFY_ACTIVE(pages);
}

void tst_DraggedPlace::swallowedByThePart_data()
{
    QTest::addColumn<bool>("drags");
    QTest::addColumn<bool>("lift");
    QTest::newRow("its moves in a drag") << true << false;
    QTest::newRow("its moves in a drag, and the lift") << true << true;
    QTest::newRow("its moves before a drag") << false << false;
    QTest::newRow("its moves before a drag, and the lift") << false << true;
}

// A part takes the finger from the Flickable, as the calendar does, and keeps the rest of it for
// itself: the next one begins anew. Without the first a plain Flickable stays pressed, and drags on
// from the old press with the next finger: it hears of no touch that is taken from it (Qt 6.11.3:
// qquickflickable.cpp has mouseUngrabEvent() alone, :2969, and takes no press while it is pressed,
// :1650).
void tst_DraggedPlace::swallowedByThePart()
{
    QFETCH(bool, drags);
    QFETCH(bool, lift);
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    pages.press();
    for (int i = 0; drags && i < 14; ++i)
        pages.move();
    QCOMPARE(pages.view->property("dragging").toBool(), drags);
    pages.view->setProperty("interactive", false);
    pages.view->setProperty("interactive", true);
    QVERIFY(!pages.view->property("dragging").toBool());
    pages.part->swallowsMoves = true;
    pages.part->swallowsLifts = lift;
    pages.move();
    pages.go(900);
    pages.scene.frame();
    for (int i = 0; i < 14; ++i) {
        pages.move();
        QCOMPARE(pages.place(), 900.0);
    }
    pages.lift();
    pages.scene.frame();
    QCOMPARE(pages.place(), 900.0);
    pages.part->swallowsMoves = pages.part->swallowsLifts = false;

    // the place of the first press is one like any other now
    pages.heard.clear();
    pages.go(600);
    QCOMPARE(pages.heard, QList<double> { 600.0 });
    pages.go(900);
    pages.press();
    pages.go(1200);
    pages.scene.frame();
    dragsOnFrom(pages, 1200, 6);
    if (QTest::currentTestFailed())
        return;
    pages.lift();
    VERIFY_ACTIVE(pages);
}

// The moves up to the one with which a drag begins, less that one
static int movesBeforeTheDrag()
{
    Pages pages;
    pages.go(600);
    pages.draw();
    pages.press();
    int moves = 0;
    while (moves < 30 && !pages.view->property("dragging").toBool()) {
        pages.move();
        ++moves;
    }
    return moves - 1;
}

// The content comes back to where the press was with no drag: moved() is there before the frame,
// with no turn of the event loop before it
void tst_DraggedPlace::putBack()
{
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    pages.press();
    pages.go(900);
    pages.scene.frame();
    pages.heard.clear();
    pages.go(600);
    pages.player->draw();
    QCOMPARE(pages.heard, QList<double> { 600.0 });
    dragsOnFrom(pages, 600, 6);
    if (QTest::currentTestFailed())
        return;
    pages.lift();
    VERIFY_ACTIVE(pages);
}

// A move that the window holds back begins the drag in the frame, and the app has written the place
// of the press before it: that is no first step, the app's place stays
void tst_DraggedPlace::writtenBeforeTheDrag()
{
    const int moves = movesBeforeTheDrag();
    QVERIFY2(moves > 0 && moves < 29, qPrintable(QString::number(moves)));
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    pages.press();
    pages.go(900);
    pages.scene.frame();
    for (int i = 0; i < moves; ++i)
        pages.move();
    QCOMPARE(pages.place(), 900.0);
    QVERIFY(!pages.view->property("dragging").toBool());
    pages.heard.clear();
    pages.hold(QEventPoint::Updated);
    QVERIFY(!pages.view->property("dragging").toBool());
    pages.go(600);
    pages.player->draw();
    QVERIFY(pages.view->property("dragging").toBool());
    QCOMPARE(pages.place(), 600.0);
    QCOMPARE(pages.heard, QList<double> { 600.0 });
    QCOMPARE(pages.helper->dragBegan(), 600.0);
    pages.move();
    QCOMPARE(pages.place(), 606.0);
    pages.lift();
    VERIFY_ACTIVE(pages);
}

// The move that begins the drag and the lift come between two frames: the window hands on the move
// with the lift
void tst_DraggedPlace::quickFlick()
{
    const int moves = movesBeforeTheDrag();
    QVERIFY2(moves > 0 && moves < 29, qPrintable(QString::number(moves)));
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    pages.press();
    pages.go(900);
    pages.scene.frame();
    for (int i = 0; i < moves; ++i)
        pages.move();
    QCOMPARE(pages.place(), 900.0);
    QSignalSpy dragged(pages.view, SIGNAL(draggingChanged()));
    pages.heard.clear();
    pages.hold(QEventPoint::Updated);
    QCOMPARE(int(dragged.size()), 0);
    pages.hold(QEventPoint::Released);
    QCOMPARE(int(dragged.size()), 2);
    QCOMPARE(pages.helper->dragBegan(), 900.0);
    for (int i = 0; i < 20; ++i)
        pages.draw();
    for (const double at : std::as_const(pages.heard))
        QVERIFY2(at > 899, qPrintable(QString::number(at)));
    QVERIFY(pages.place() > 899);
    // the drag has used up the press: its place is one like any other
    pages.heard.clear();
    pages.go(600);
    QCOMPARE(pages.heard, QList<double> { 600.0 });
    VERIFY_ACTIVE(pages);
}

// Two fingers on a touchpad scroll on after the pages were hidden and are there again
void tst_DraggedPlace::touchpadHiddenAndShown()
{
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    QQuickWindow *window = pages.scene.root()->window();
    const QPointF at(250, 150);
    ulong time = SwipePlayer::later();
    panAt(window, time, Qt::ScrollBegin, QPoint(), at);
    pages.player->draw();
    pages.view->setVisible(false);
    pages.scene.frame();
    pages.view->setVisible(true);
    pages.scene.frame();
    pages.go(900);
    pages.scene.frame();
    pages.heard.clear();
    time += 500;
    for (int i = 0; i < 14; ++i) {
        panAt(window, time += 16, Qt::ScrollUpdate, QPoint(-6, 0), at);
        pages.player->draw();
        QVERIFY2(pages.place() > 899, qPrintable(QString::number(pages.place())));
    }
    QVERIFY(pages.view->property("dragging").toBool());
    QCOMPARE(pages.helper->dragBegan(), 900.0);
    QVERIFY2(pages.place() > 930, qPrintable(QString::number(pages.place())));
    panAt(window, time + 200, Qt::ScrollEnd, QPoint(), at);
    pages.draw();
    VERIFY_ACTIVE(pages);
}

void tst_DraggedPlace::letsGo_data()
{
    QTest::addColumn<QString>("how");
    for (const char *how : { "nothing", "another", "deleted in moved()", "the flickable deleted" })
        QTest::newRow(how) << QString::fromLatin1(how);
}

// It lets go of the Flickable under a finger
void tst_DraggedPlace::letsGo()
{
    QFETCH(QString, how);
    Pages pages;
    QVERIFY(pages.scene.isValid());
    pages.go(600);
    pages.draw();
    pages.press();
    pages.go(900);
    pages.scene.frame();
    pages.heard.clear();
    if (how == QLatin1String("nothing")) {
        pages.helper->follow(nullptr, Qt::Horizontal, nullptr);
    } else if (how == QLatin1String("another")) {
        pages.helper->follow(pages.other, Qt::Horizontal, &pages.fingers);
    } else if (how == QLatin1String("deleted in moved()")) {
        connect(pages.helper.get(), &DraggedPlace::moved, this, [&] { pages.helper.reset(); });
        // the one that comes a turn late
        pages.go(600);
        QVERIFY(pages.helper);
        QCoreApplication::processEvents();
        QVERIFY(!pages.helper);
        pages.heard.clear();
        pages.go(900);
    } else {
        delete std::exchange(pages.view, nullptr);
        QCoreApplication::processEvents();
        pages.lift();
        QVERIFY(pages.heard.isEmpty());
        return;
    }
    // now it is a plain one
    for (int i = 0; i < 14; ++i)
        pages.move();
    QVERIFY(pages.view->property("dragging").toBool());
    QVERIFY2(pages.place() < 700, qPrintable(QString::number(pages.place())));
    QVERIFY(pages.heard.isEmpty());
    pages.lift();
    if (how == QLatin1String("another")) {
        const QMetaObject::Connection told =
                connect(pages.helper.get(), &DraggedPlace::moved, this,
                        [&] { pages.heard << pages.other->property("contentX").toDouble(); });
        pages.heard.clear();
        pages.other->setProperty("contentX", 600.0);
        QVERIFY(pages.heard.contains(600.0));
        disconnect(told);
    }
    VERIFY_ACTIVE(pages);
}

void tst_DraggedPlace::goesInASignal_data()
{
    QTest::addColumn<QByteArray>("in");
    QTest::addColumn<QByteArray>("way");
    for (const char *in : { "pressed", "lifted", "moved" }) {
        for (const char *way : { "delete", "destroy", "loader inactive", "loader" }) {
            // a Flickable cannot go at once in its own signal, which moved() comes in
            if (qstrcmp(in, "moved") != 0 || qstrcmp(way, "delete") != 0)
                QTest::addRow("%s(), %s", in, way) << QByteArray(in) << QByteArray(way);
        }
    }
}

// The pages go in one of the signals, with what is the part's own, as an app lets them go. One that
// destroy() or a Loader lets go stays for a while, and its functions are gone (as in
// motion/tst_goneontheway.cpp).
void tst_DraggedPlace::goesInASignal()
{
    QFETCH(QByteArray, in);
    QFETCH(QByteArray, way);
    SteppedScene scene("Item { id: scene; width: 500; height: 600\n"
                       "Component { id: other; Item {} }\n"
                       "Component { id: page; Flickable { id: view; objectName: \"view\"\n"
                       "  property int told: 0\n"
                       "  function tell() { view.told += 1 }\n"
                       "  width: 300; height: 300; contentWidth: 1800; contentHeight: 300\n"
                       "  contentX: 600; flickableDirection: Flickable.HorizontalFlick\n"
                       "  onContentXChanged: view.tell(); onDraggingChanged: view.tell() } }\n"
                       "Loader { id: loader; sourceComponent: page }\n"
                       "function go(way, item) {\n"
                       "  if (way === \"loader inactive\") loader.active = false\n"
                       "  else if (way === \"loader\") loader.sourceComponent = other\n"
                       "  else item.destroy() }\n"
                       "function make() { loader.active = false\n"
                       "  return page.createObject(scene) } }");
    QVERIFY(scene.isValid());
    QPointer<QQuickItem> view = scene.find(QStringLiteral("view"));
    if (!way.startsWith("loader")) {
        QVariant made;
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "make", qReturnArg(made)));
        view = made.value<QQuickItem *>();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
    QVERIFY(view);
    auto *fingers = new ReleaseVelocity(view);
    fingers->setTracker(ReleaseVelocity::ScrollView);
    fingers->setItem(view);
    auto *helper = new DraggedPlace(view);
    helper->follow(view, Qt::Horizontal, fingers);
    int gone = 0;
    const auto go = [&] {
        if (gone++)
            return;
        if (way == "delete")
            delete view.get();
        else
            QMetaObject::invokeMethod(scene.root(), "go", QVariant(QString::fromLatin1(way)),
                                      QVariant::fromValue(view.get()));
    };
    if (in == "pressed")
        connect(fingers, &ReleaseVelocity::pressed, this, go);
    else if (in == "lifted")
        connect(fingers, &ReleaseVelocity::lifted, this, go);
    else
        connect(helper, &DraggedPlace::moved, this, go);
    SwipePlayer player(scene.root()->window());
    scene.frame();
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));

    QQuickWindow *window = scene.root()->window();
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, QPointF(250, 150));
    player.draw();
    // the content moves under the finger, and the drag has its first step to undo
    if (view && gone == 0)
        view->setProperty("contentX", 900.0);
    time += 500;
    for (int i = 1; i <= 14; ++i) {
        touchAt(window, time += 16, QEventPoint::Updated, QPointF(250 - 6 * i, 150));
        player.draw();
    }
    touchAt(window, time += 200, QEventPoint::Released, QPointF(166, 150));
    player.draw();
    for (const int step : { 8, 8, 16, 1000 })
        scene.step(step);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(200);
    QTRY_VERIFY(!view);
    QVERIFY(gone > 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DraggedPlace>(argc, argv);
}

#include "tst_draggedplace.moc"
