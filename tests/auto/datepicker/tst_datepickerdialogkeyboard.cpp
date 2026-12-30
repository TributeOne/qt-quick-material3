// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "textfield/composedtext.h"
#include "textfield/pressoutside.h"

#include <QtCore/QDateTime>
#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>
#include <QtGui/QInputMethodEvent>

#include <utility>

using namespace Qt::StringLiterals;

// The on-screen keyboard of iOS when a DatePickerDialog closes: Qt takes the focus from the field
// before it says that a popup closes, and the keyboard goes later then (Dialog.qml). So OK and
// Cancel hide it first. What asks the platform is another one here, as in tst_pressoutside.cpp; how
// it looks on a device is not tested. And a word that the platform is still composing when Return
// comes is in the text before the date is read.
class tst_DatePickerDialogKeyboard : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void hidesItFirst_data();
    void hidesItFirst();
    void openedAnewAsItGoes_data();
    void openedAnewAsItGoes();
    void openedAnewAtTheDate();
    void takesTheComposedText_data();
    void takesTheComposedText();
};

// What the last hiding found: whether the dialog was still open, and whether an input had the focus
static int hidden = 0;
static bool openThen = false;
static bool inputThen = false;
static const QObject *shownDialog = nullptr;
static QObject *app = nullptr;

// What goes on in contents that are gone says so
void tst_DatePickerDialogKeyboard::init()
{
    QTest::failOnWarning(
            QRegularExpression(u"TypeError|ReferenceError|Binding loop|invalid context"_s));
}

void tst_DatePickerDialogKeyboard::hidesItFirst_data()
{
    QTest::addColumn<QByteArray>("mode");
    QTest::addColumn<QByteArray>("call");
    QTest::addColumn<bool>("up"); // the keyboard
    QTest::addColumn<int>("times");
    QTest::addColumn<bool>("closes");

    QTest::newRow("OK") << QByteArray("Input") << QByteArray("confirm") << true << 1 << true;
    QTest::newRow("Cancel") << QByteArray("Input") << QByteArray("cancel") << true << 1 << true;
    QTest::newRow("a wrong date") << QByteArray("Input") << QByteArray("confirmWrong") << true << 0
                                  << false;
    QTest::newRow("no keyboard") << QByteArray("Input") << QByteArray("confirm") << false << 0
                                 << true;
    // nothing in it takes a text, and the keyboard is not its own
    QTest::newRow("the calendar") << QByteArray("Calendar") << QByteArray("confirm") << true << 0
                                  << true;
}

void tst_DatePickerDialogKeyboard::hidesItFirst()
{
    QFETCH(QByteArray, mode);
    QFETCH(QByteArray, call);
    QFETCH(bool, up);
    QFETCH(int, times);
    QFETCH(bool, closes);

    using Material3::PressOutside;
    const auto closesFirst = std::exchange(PressOutside::keyboardClosesFirst,
                                           up ? [] { return true; } : [] { return false; });
    const auto hide = std::exchange(PressOutside::hideKeyboard, [] {
        ++hidden;
        openThen = shownDialog->property("opened").toBool();
        const QQuickItem *focused = qobject_cast<QQuickWindow *>(QGuiApplication::focusWindow())
                                            ->activeFocusItem();
        inputThen = focused && focused->flags().testFlag(QQuickItem::ItemAcceptsInputMethod);
    });
    const auto restore = qScopeGuard([closesFirst, hide] {
        PressOutside::keyboardClosesFirst = closesFirst;
        PressOutside::hideKeyboard = hide;
        shownDialog = nullptr;
    });
    hidden = 0;
    openThen = false;
    inputThen = false;

    SteppedScene scene("Item { id: root; width: 400; height: 700\n"
                       "function openDialog() { dialog.open() }\n"
                       "function confirm() { dialog.confirm() }\n"
                       "function cancel() { dialog.cancel() }\n"
                       "function confirmWrong() { dialog.inputField.text = \"x\"\n"
                       "dialog.confirm() }\n"
                       "DatePickerDialog { id: dialog; objectName: \"dialog\"\n"
                       "Theme.platform: Theme.IOS; locale: Qt.locale(\"en_US\")\n"
                       "firstDate: new Date(2016, 0, 1); lastDate: new Date(2016, 11, 31)\n"
                       "initialDate: new Date(2016, 0, 15)\n"
                       "initialEntryMode: DatePickerDialog."
                       + mode + " } }");
    QVERIFY2(scene.isValid(), "the page does not load");
    shownDialog = scene.find<QObject>(QStringLiteral("dialog"));
    QVERIFY(shownDialog);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openDialog"));
    scene.step(0);
    scene.step(200);
    QVERIFY(shownDialog->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), call.constData()));
    QCOMPARE(hidden, times);
    QCOMPARE(openThen, times > 0);
    QCOMPARE(inputThen, times > 0);
    QCOMPARE(shownDialog->property("opened").toBool(), !closes);
}

static QByteArray dialogScene(const QByteArray &platform)
{
    return "Item { id: root; width: 400; height: 700\n"
           "property int accepted: 0; property int rejected: 0; property bool anew: false\n"
           "property bool anewAtDate: false; property bool focusThen: false\n"
           "function openDialog() { dialog.open() }\n"
           "function openAnew() { dialog.close(); dialog.open() }\n"
           "function confirm() { dialog.confirm() }\n"
           "function cancel() { dialog.cancel() }\n"
           "function write() { dialog.inputField.text = \"3/9/2016\" }\n"
           "Connections { target: dialog.inputField\n"
           "function onTextChanged() { if (root.anew) { root.anew = false; root.openAnew() } } }\n"
           "DatePickerDialog { id: dialog; objectName: \"dialog\"\n"
           "onAccepted: ++root.accepted; onRejected: ++root.rejected\n"
           "onSelectedDateChanged: { if (root.anewAtDate) { root.anewAtDate = false\n"
           "root.openAnew(); root.focusThen = dialog.inputField.activeFocus } }\n"
           "Theme.platform: Theme." + platform + "; locale: Qt.locale(\"en_US\")\n"
           "firstDate: new Date(2016, 0, 1); lastDate: new Date(2016, 11, 31)\n"
           "initialDate: new Date(2016, 0, 15)\n"
           "initialEntryMode: DatePickerDialog.Input } }";
}

void tst_DatePickerDialogKeyboard::openedAnewAsItGoes_data()
{
    QTest::addColumn<QByteArray>("call");
    QTest::newRow("OK") << QByteArray("confirm");
    QTest::newRow("Cancel") << QByteArray("cancel");
}

// An app that hears of the keyboard and opens the dialog anew then has a dialog that is open
void tst_DatePickerDialogKeyboard::openedAnewAsItGoes()
{
    QFETCH(QByteArray, call);

    using Material3::PressOutside;
    const auto closesFirst = std::exchange(PressOutside::keyboardClosesFirst,
                                           [] { return true; });
    const auto hide = std::exchange(PressOutside::hideKeyboard, [] {
        if (++hidden == 1)
            QMetaObject::invokeMethod(app, "openAnew");
    });
    const auto restore = qScopeGuard([closesFirst, hide] {
        PressOutside::keyboardClosesFirst = closesFirst;
        PressOutside::hideKeyboard = hide;
        app = nullptr;
    });
    hidden = 0;

    SteppedScene scene(dialogScene("IOS"));
    QVERIFY2(scene.isValid(), "the page does not load");
    app = scene.root();
    const QObject *dialog = scene.find<QObject>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openDialog"));
    scene.step(0);
    scene.step(200);
    QVERIFY(dialog->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), call.constData()));
    QCOMPARE(hidden, 1);
    scene.step(0);
    scene.step(400);
    QCOMPARE(scene.root()->property("accepted").toInt(), 0);
    QCOMPARE(scene.root()->property("rejected").toInt(), 0);
    QVERIFY(dialog->property("opened").toBool());
}

// An app that hears of the date and opens the dialog anew: the old OK leaves the new opening, whose
// field has the focus by then, its keyboard
void tst_DatePickerDialogKeyboard::openedAnewAtTheDate()
{
    using Material3::PressOutside;
    const auto closesFirst = std::exchange(PressOutside::keyboardClosesFirst,
                                           [] { return true; });
    const auto hide = std::exchange(PressOutside::hideKeyboard, [] { ++hidden; });
    const auto restore = qScopeGuard([closesFirst, hide] {
        PressOutside::keyboardClosesFirst = closesFirst;
        PressOutside::hideKeyboard = hide;
    });
    hidden = 0;

    SteppedScene scene(dialogScene("IOS"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const QObject *dialog = scene.find<QObject>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openDialog"));
    scene.step(0);
    scene.step(200);
    QVERIFY(dialog->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "write"));
    scene.root()->setProperty("anewAtDate", true);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "confirm"));
    // the app has heard of the date, and there was a keyboard to hide
    QCOMPARE(scene.root()->property("anewAtDate").toBool(), false);
    QCOMPARE(scene.root()->property("focusThen").toBool(), true);
    QCOMPARE(hidden, 0);
    scene.step(0);
    scene.step(400);
    QCOMPARE(scene.root()->property("accepted").toInt(), 0);
    QVERIFY(dialog->property("opened").toBool());
}

void tst_DatePickerDialogKeyboard::takesTheComposedText_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<int>("key");
    QTest::addColumn<bool>("anew");
    QTest::newRow("iOS") << QByteArray("IOS") << int(Qt::Key_Return) << false;
    QTest::newRow("Android") << QByteArray("Android") << int(Qt::Key_Return) << false;
    QTest::newRow("macOS, number pad") << QByteArray("MacOS") << int(Qt::Key_Enter) << false;
    // The text is told to the app before the date is taken
    QTest::newRow("opened anew") << QByteArray("IOS") << int(Qt::Key_Return) << true;
}

// Qt keeps a word that is being composed apart from the text (qquicktextinput.cpp:114-121). What
// asks the platform for it does nothing here, so another one sends it, as in tst_composedtext.cpp.
void tst_DatePickerDialogKeyboard::takesTheComposedText()
{
    QFETCH(QByteArray, platform);
    QFETCH(int, key);
    QFETCH(bool, anew);

    using Material3::ComposedText;
    const auto commit = std::exchange(ComposedText::commitOnPlatform, [] {
        QInputMethodEvent event;
        event.setCommitString(QStringLiteral("3/9/2016"));
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    });
    const auto restore = qScopeGuard([commit] { ComposedText::commitOnPlatform = commit; });

    SteppedScene scene(dialogScene(platform));
    QVERIFY2(scene.isValid(), "the page does not load");
    const QObject *dialog = scene.find<QObject>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openDialog"));
    scene.step(0);
    scene.step(400);
    auto *field = dialog->property("inputField").value<QQuickItem *>();
    QVERIFY(field);
    QCOMPARE(QGuiApplication::focusObject(), field);
    field->setProperty("text", QString());
    QInputMethodEvent composing(QStringLiteral("3/9/2016"), {});
    QCoreApplication::sendEvent(field, &composing);
    QCOMPARE(field->property("text").toString(), QString());
    QCOMPARE(field->property("preeditText").toString(), QStringLiteral("3/9/2016"));

    scene.root()->setProperty("anew", anew);
    QTest::keyClick(QGuiApplication::focusWindow(), Qt::Key(key));
    const QDate taken = dialog->property("selectedDate").toDateTime().toLocalTime().date();
    QCOMPARE(taken, anew ? QDate(2016, 1, 15) : QDate(2016, 3, 9));
    if (!anew) {
        QCOMPARE(field->property("text").toString(), QStringLiteral("03/09/2016"));
        QVERIFY(!field->hasActiveFocus());
    }
    scene.step(0);
    scene.step(400);
    QVERIFY(dialog->property("opened").toBool());
    QCOMPARE(scene.root()->property("accepted").toInt(), 0);
    QCOMPARE(scene.root()->property("rejected").toInt(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DatePickerDialogKeyboard>(argc, argv);
}

#include "tst_datepickerdialogkeyboard.moc"
