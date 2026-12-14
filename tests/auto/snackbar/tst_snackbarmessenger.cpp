// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "snackbar/snackbarmotion.h"

#include <QtQml/QQmlExpression>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>

using Material3::SnackBarMotion;

// SnackBarMessenger: the order of the messages, why each one left and what the next one finds, on
// the test's own clock (ink/steppedscene.h), against the source's rules (scaffold.dart:357-515,
// 675-690).
class tst_SnackBarMessenger : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void oneAfterTheOther();
    void hideAndShow();
    void firstReasonWins();
    void reasons();
    void removeAtOnce();
    void removeInTheActionsHandler();
    void closesOnlyTheHandle();
    void clear();
    void pausedTime();
    void nothingStays();
    void unknownName();
    void announcesEachMessage();
    void destroyedWhileShown_data();
    void destroyedWhileShown();
    void parentByDefault();
};

static constexpr int motion = SnackBarMotion::transitionDuration;

static const QByteArray page =
        "Item { id: root; width: 360; height: 160\n"
        "property string log\n"
        "property SnackBarMessenger messenger: holder.item ? holder.item.messenger : null\n"
        "property SnackBar bar: messenger ? messenger.snackBar : null\n"
        "Loader { id: holder; objectName: \"holder\"; anchors.fill: parent; sourceComponent: Item {\n"
        "property alias messenger: messenger\n"
        "SnackBarMessenger { id: messenger\n"
        "onClosed: (handle, reason) => root.log += handle + [\"action\", \"close\", \"hide\", "
        "\"remove\", \"timeout\"][reason] + \" \"\n"
        "onActionPressed: handle => root.log += handle + \"pressed \"\n"
        "} } } }";

static QVariant evaluate(const SteppedScene &scene, const QString &code)
{
    QQmlExpression expression(qmlContext(scene.root()), scene.root(), code);
    const QVariant result = expression.evaluate();
    if (expression.hasError())
        QTest::qFail(qPrintable(expression.error().toString()), __FILE__, __LINE__);
    return result;
}

static int show(const SteppedScene &scene, const QString &properties)
{
    return evaluate(scene, QStringLiteral("messenger.showSnackBar({ %1 })").arg(properties))
            .toInt();
}

static QString log(const SteppedScene &scene)
{
    return scene.root()->property("log").toString().trimmed();
}

static QString content(const SteppedScene &scene)
{
    return evaluate(scene, QStringLiteral("bar.content")).toString();
}

// How much of the bar is in the scene
static qreal shown(const SteppedScene &scene)
{
    return evaluate(scene, QStringLiteral("bar.visible ? bar.height : 0")).toReal();
}

static QStringList announcements;
static QStringList messages;
static QtMessageHandler earlierHandler = nullptr;

static void recordMessage(QtMsgType type, const QMessageLogContext &context, const QString &text)
{
    // not what the platform says of its fonts
    if (type != QtDebugMsg && type != QtInfoMsg && qstrcmp(context.category, "qt.qpa.fonts") != 0)
        messages.append(text);
    earlierHandler(type, context, text);
}

void tst_SnackBarMessenger::init()
{
    messages.clear();
    earlierHandler = qInstallMessageHandler(recordMessage);
}

void tst_SnackBarMessenger::cleanup()
{
    qInstallMessageHandler(earlierHandler);
}

// Queued messages come when the one before has left by itself
void tst_SnackBarMessenger::oneAfterTheOther()
{
    SteppedScene scene(page);
    QVERIFY(scene.isValid());
    QCOMPARE(evaluate(scene, QStringLiteral("bar === null")), true);
    QCOMPARE(show(scene, QStringLiteral("content: 'One', duration: 1000")), 1);
    QCOMPARE(show(scene, QStringLiteral("content: 'Two'")), 2);
    scene.step(0);
    scene.step(motion);
    QCOMPARE(shown(scene), 48);
    QCOMPARE(content(scene), QStringLiteral("One"));
    scene.step(1000);
    scene.step(0);
    QCOMPARE(log(scene), QString());
    scene.step(motion);
    QCOMPARE(log(scene), QStringLiteral("1timeout"));
    QCOMPARE(content(scene), QStringLiteral("Two"));
    QCOMPARE(shown(scene), 0);
    scene.step(0);
    scene.step(motion);
    QCOMPARE(shown(scene), 48);
    QVERIFY2(messages.isEmpty(), qPrintable(messages.join(u'\n')));
}

// hide and show at once: the old one leaves with its motion first, and a second call of hide does
// not shorten the next (scaffold.dart:453-461, 493-515)
void tst_SnackBarMessenger::hideAndShow()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One'"));
    scene.step(0);
    scene.step(motion);
    evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
    show(scene, QStringLiteral("content: 'Two'"));
    evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
    scene.step(0);
    scene.step(motion / 2);
    QCOMPARE(content(scene), QStringLiteral("One"));
    QVERIFY(shown(scene) > 0 && shown(scene) < 48);
    scene.step(motion / 2);
    scene.step(0);
    QCOMPARE(content(scene), QStringLiteral("Two"));
    QCOMPARE(log(scene), QStringLiteral("1hide"));
    scene.step(motion);
    QCOMPARE(shown(scene), 48);
    scene.step(3000);
    QCOMPARE(shown(scene), 48);
    QCOMPARE(log(scene), QStringLiteral("1hide"));
}

// The time is up, and the app hides and removes the bar while it leaves
void tst_SnackBarMessenger::firstReasonWins()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One', duration: 100"));
    scene.step(0);
    scene.step(motion);
    scene.step(100);
    scene.step(0);
    scene.step(motion / 2);
    evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
    QCOMPARE(log(scene), QString());
    evaluate(scene, QStringLiteral("messenger.removeCurrentSnackBar()"));
    QCOMPARE(log(scene), QStringLiteral("1timeout"));
    QCOMPARE(shown(scene), 0);
}

// The action and the close icon, and a function of the message itself
void tst_SnackBarMessenger::reasons()
{
    SteppedScene scene(page);
    show(scene,
         QStringLiteral("content: 'One', actionLabel: 'Undo',"
                        "onActionPressed: handle => root.log += handle + 'own '"));
    show(scene, QStringLiteral("content: 'Two', showCloseIcon: true"));
    scene.step(0);
    scene.step(motion);
    evaluate(scene, QStringLiteral("bar.actionButton.clicked()"));
    scene.step(0);
    scene.step(motion);
    scene.step(0);
    QCOMPARE(log(scene), QStringLiteral("1pressed 1own 1action"));
    scene.step(motion);
    QCOMPARE(content(scene), QStringLiteral("Two"));
    QObject *button = evaluate(scene, QStringLiteral("bar.closeIconItem")).value<QQuickItem *>();
    while (button && button->metaObject()->indexOfSignal("clicked()") < 0)
        button = qobject_cast<QQuickItem *>(button)->parentItem();
    QVERIFY(button);
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    scene.step(0);
    scene.step(motion);
    QCOMPARE(log(scene), QStringLiteral("1pressed 1own 1action 2close"));
}

// Gone at once, and the next one begins from below (scaffold.dart:474-488)
void tst_SnackBarMessenger::removeAtOnce()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One'"));
    show(scene, QStringLiteral("content: 'Two'"));
    scene.step(0);
    scene.step(motion);
    evaluate(scene, QStringLiteral("messenger.removeCurrentSnackBar()"));
    QCOMPARE(log(scene), QStringLiteral("1remove"));
    QCOMPARE(content(scene), QStringLiteral("Two"));
    QCOMPARE(shown(scene), 0);
    scene.step(0);
    scene.step(motion);
    QCOMPARE(shown(scene), 48);
    // the last one, and nothing after it
    evaluate(scene, QStringLiteral("messenger.removeCurrentSnackBar()"));
    QCOMPARE(log(scene), QStringLiteral("1remove 2remove"));
    QCOMPARE(evaluate(scene, QStringLiteral("bar.visible")), false);
    // a bar hidden by its motion afterwards still has one
    show(scene, QStringLiteral("content: 'Three'"));
    scene.step(0);
    scene.step(motion);
    evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
    scene.step(0);
    scene.step(motion / 2);
    QVERIFY(shown(scene) > 0);
}

// An app that removes the bar when its action is pressed: the next one stays
void tst_SnackBarMessenger::removeInTheActionsHandler()
{
    SteppedScene scene(page);
    show(scene,
         QStringLiteral("content: 'One', actionLabel: 'Undo',"
                        "onActionPressed: () => messenger.removeCurrentSnackBar()"));
    show(scene, QStringLiteral("content: 'Two'"));
    scene.step(0);
    scene.step(motion);
    evaluate(scene, QStringLiteral("bar.actionButton.clicked()"));
    QCOMPARE(log(scene), QStringLiteral("1pressed 1action"));
    scene.step(0);
    scene.step(motion);
    scene.step(1000);
    QCOMPARE(shown(scene), 48);
    QCOMPARE(content(scene), QStringLiteral("Two"));
}

void tst_SnackBarMessenger::closesOnlyTheHandle()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One'"));
    show(scene, QStringLiteral("content: 'Two'"));
    show(scene, QStringLiteral("content: 'Three'"));
    scene.step(0);
    scene.step(motion);
    // one that waits: it never comes, and the one that is shown stays
    evaluate(scene, QStringLiteral("messenger.closeSnackBar(2)"));
    QCOMPARE(log(scene), QStringLiteral("2remove"));
    evaluate(scene, QStringLiteral("messenger.closeSnackBar(2)"));
    scene.step(0);
    scene.step(motion);
    QCOMPARE(shown(scene), 48);
    QCOMPARE(content(scene), QStringLiteral("One"));
    // the one that is shown
    evaluate(scene, QStringLiteral("messenger.closeSnackBar(1)"));
    scene.step(0);
    scene.step(motion);
    scene.step(0);
    QCOMPARE(log(scene), QStringLiteral("2remove 1hide"));
    QCOMPARE(content(scene), QStringLiteral("Three"));
    // one that is gone
    evaluate(scene, QStringLiteral("messenger.closeSnackBar(1)"));
    scene.step(motion);
    QCOMPARE(shown(scene), 48);
}

void tst_SnackBarMessenger::clear()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One'"));
    show(scene, QStringLiteral("content: 'Two'"));
    scene.step(0);
    scene.step(motion);
    evaluate(scene, QStringLiteral("messenger.clearSnackBars()"));
    QCOMPARE(log(scene), QStringLiteral("2remove"));
    scene.step(0);
    scene.step(motion);
    QCOMPARE(log(scene), QStringLiteral("2remove 1hide"));
    QCOMPARE(evaluate(scene, QStringLiteral("bar.visible")), false);
}

// An app's own paused on the bar holds the time of a message, and the rest runs on
void tst_SnackBarMessenger::pausedTime()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One', duration: 1000"));
    scene.step(0);
    scene.step(motion);
    scene.step(600);
    evaluate(scene, QStringLiteral("bar.paused = true"));
    scene.step(5000);
    evaluate(scene, QStringLiteral("bar.paused = false"));
    scene.step(0);
    scene.step(399);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.opened")), true);
    scene.step(1);
    scene.step(0);
    scene.step(motion);
    QCOMPARE(log(scene), QStringLiteral("1timeout"));
}

// What a message sets is gone with it, bindings of the bar's own are back, and what the app bound
// on the bar stays
void tst_SnackBarMessenger::nothingStays()
{
    SteppedScene scene(page);
    show(scene,
         QStringLiteral("content: 'One', behavior: SnackBar.Floating, showCloseIcon: true,"
                        "persist: true, backgroundColor: '#ff0000', 'margin.bottom': 40,"
                        "elevation: 3, duration: 100"));
    QCOMPARE(evaluate(scene, QStringLiteral("bar.backgroundColor.g")).toReal(), 0.0);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.margin.bottom")), 40);
    evaluate(scene, QStringLiteral("bar.closeIconColor = '#00ff00'"));
    show(scene, QStringLiteral("content: 'Two'"));
    evaluate(scene, QStringLiteral("messenger.removeCurrentSnackBar()"));
    QCOMPARE(content(scene), QStringLiteral("Two"));
    QCOMPARE(evaluate(scene, QStringLiteral("bar.behavior === SnackBar.Fixed")), true);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.showCloseIcon")), false);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.persist")), false);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.margin.bottom")), 10);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.elevation")), 6);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.duration")), 4000);
    QCOMPARE(evaluate(scene, QStringLiteral("bar.closeIconColor.g")).toReal(), 1.0);
    // a binding again and not its value
    QCOMPARE(evaluate(scene,
                      QStringLiteral("Qt.colorEqual(bar.backgroundColor,"
                                     "bar.Theme.colorScheme.inverseSurface)")),
             true);
    evaluate(scene, QStringLiteral("bar.actionLabel = 'Undo'"));
    QCOMPARE(evaluate(scene, QStringLiteral("bar.persist")), true);
    QVERIFY2(messages.isEmpty(), qPrintable(messages.join(u'\n')));
}

void tst_SnackBarMessenger::unknownName()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One', contents: 'Two'"));
    QCOMPARE(messages.size(), 1);
    QVERIFY(messages.constFirst().contains(QLatin1String("\"contents\"")));
    QCOMPARE(content(scene), QStringLiteral("One"));
}

// The same sentence twice is two messages, and a bar that is removed while it leaves says nothing
void tst_SnackBarMessenger::announcesEachMessage()
{
    QAccessible::setActive(true);
    announcements.clear();
    QAccessible::installUpdateHandler([](QAccessibleEvent *event) {
        if (event->type() == QAccessible::Announcement)
            announcements.append(static_cast<QAccessibleAnnouncementEvent *>(event)->message());
    });
    {
        SteppedScene scene(page);
        show(scene, QStringLiteral("content: 'Same'"));
        show(scene, QStringLiteral("content: 'Same'"));
        scene.step(0);
        scene.step(motion);
        QCOMPARE(announcements, QStringList { QStringLiteral("Same") });
        evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
        scene.step(0);
        scene.step(motion);
        scene.step(motion);
        QCOMPARE(announcements, QStringList(2, QStringLiteral("Same")));
        evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
        scene.step(0);
        evaluate(scene, QStringLiteral("messenger.removeCurrentSnackBar()"));
        QCOMPARE(announcements.size(), 2);
    }
    QAccessible::installUpdateHandler(nullptr);
}

void tst_SnackBarMessenger::destroyedWhileShown_data()
{
    QTest::addColumn<bool>("leaving");

    QTest::newRow("shown") << false;
    QTest::newRow("leaving") << true;
}

// A page that goes with its bar tells nothing more, and nothing is logged
void tst_SnackBarMessenger::destroyedWhileShown()
{
    QFETCH(bool, leaving);

    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One', behavior: SnackBar.Floating, actionLabel: 'Undo'"));
    show(scene, QStringLiteral("content: 'Two'"));
    scene.step(0);
    scene.step(motion);
    if (leaving) {
        evaluate(scene, QStringLiteral("messenger.hideCurrentSnackBar()"));
        scene.step(0);
        scene.step(motion / 2);
    }
    QVERIFY(scene.find(QStringLiteral("holder"))->setProperty("active", false));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(0);
    scene.step(5000);
    QCOMPARE(evaluate(scene, QStringLiteral("messenger === null")), true);
    QCOMPARE(log(scene), QString());
    QVERIFY2(messages.isEmpty(), qPrintable(messages.join(u'\n')));
}

void tst_SnackBarMessenger::parentByDefault()
{
    SteppedScene scene(page);
    show(scene, QStringLiteral("content: 'One'"));
    QCOMPARE(evaluate(scene, QStringLiteral("bar.parent === holder.item")), true);
    QVERIFY(evaluate(scene, QStringLiteral("(messenger.parent = root) === bar.parent")).toBool());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SnackBarMessenger>(argc, argv);
}

#include "tst_snackbarmessenger.moc"
