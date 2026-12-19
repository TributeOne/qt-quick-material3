// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "sidesheet/sidesheetmotion.h"

#include <QtGui/QStyleHints>
#include <QtCore/QScopeGuard>

using Material3::SideSheetMotion;

// The SideSheet and the keyboard (m3.material.io/components/side-sheets/accessibility, read
// 2026-12-19: Tab reaches the icon buttons, Space activates them): the standard sheet's
// buttons are in the page's Tab chain while it is shown and not while it is hidden; the modal
// sheet has the focus while it is open, Tab goes through its buttons and stays in it, and the
// focus goes back to where it was when it closes.
//
// The Tab key reaches every control only where the system says so; macOS keeps it to text
// fields and lists unless its full keyboard access is on. Each test sets that for itself, as
// tabs/tst_tabbar.cpp does, so that it tests the Tab chain on every machine.
class tst_SideSheetKeyboard : public QObject
{
    Q_OBJECT

private slots:
    void standardInTheTabChain();
    void hiddenNotInTheTabChain();
    void modalKeepsTab();
    void modalSpaceCloses();
    void focusGoesBack();
};

static auto fullKeyboardAccess()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);
    return qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
}

// A page with a button before and one after a standard sheet, and a modal sheet with a back
// button, a close button and one action
static QByteArray scene()
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openStandard() { standard.open() }\n"
           "function openModal() { modal.open() }\n"
           "function closeModal() { modal.close() }\n"
           "TextButton { objectName: \"before\"; text: \"Before\" }\n"
           "SideSheet { id: standard; objectName: \"standard\"; headline: \"Filters\"\n"
           "Theme.platform: Theme.MacOS }\n"
           "TextButton { objectName: \"after\"; y: 600; text: \"After\" }\n"
           "SideSheet { id: modal; objectName: \"modal\"; modal: true; headline: \"Details\"\n"
           "showBackButton: true; Theme.platform: Theme.MacOS\n"
           "actions: [ TextButton { objectName: \"apply\"; text: \"Apply\" } ] } }";
}

static QQuickItem *part(const SteppedScene &scene, const char *sheet, const char *name)
{
    return scene.find<QObject>(QString::fromLatin1(sheet))->property(name).value<QQuickItem *>();
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

static void activate(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
}

void tst_SideSheetKeyboard::standardInTheTabChain()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    activate(scene);
    call(scene, "openStandard");
    scene.step(0);
    scene.step(600);
    QQuickWindow *window = scene.root()->window();
    scene.find(QStringLiteral("before"))->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(part(scene, "standard", "closeButtonItem")->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(scene.find(QStringLiteral("after"))->hasActiveFocus());
}

void tst_SideSheetKeyboard::hiddenNotInTheTabChain()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    activate(scene);
    QQuickWindow *window = scene.root()->window();
    scene.find(QStringLiteral("before"))->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(scene.find(QStringLiteral("after"))->hasActiveFocus());
    QVERIFY(!part(scene, "standard", "closeButtonItem")->hasActiveFocus());
}

// Tab goes through the back button, the close button and the action, and from the last one
// back to the first: it stays in the sheet. Shift+Tab the other way.
void tst_SideSheetKeyboard::modalKeepsTab()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    activate(scene);
    call(scene, "openModal");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QQuickWindow *window = scene.root()->window();
    QQuickItem *back = part(scene, "modal", "backButtonItem");
    QQuickItem *close = part(scene, "modal", "closeButtonItem");
    QQuickItem *apply = scene.find(QStringLiteral("apply"));
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(back->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(close->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(apply->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(back->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(apply->hasActiveFocus());
}

void tst_SideSheetKeyboard::modalSpaceCloses()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    activate(scene);
    call(scene, "openModal");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QQuickWindow *window = scene.root()->window();
    QTest::keyClick(window, Qt::Key_Tab);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(part(scene, "modal", "closeButtonItem")->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Space);
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QObject *popup =
            scene.find<QObject>(QStringLiteral("modal"))->property("popup").value<QObject *>();
    QCOMPARE(popup->property("visible").toBool(), false);
}

// The button that had the focus before the modal sheet opened has it again after it closed
void tst_SideSheetKeyboard::focusGoesBack()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    activate(scene);
    QQuickItem *before = scene.find(QStringLiteral("before"));
    before->forceActiveFocus(Qt::TabFocusReason);
    call(scene, "openModal");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QVERIFY(!before->hasActiveFocus());
    QTest::keyClick(scene.root()->window(), Qt::Key_Tab);
    QVERIFY(part(scene, "modal", "backButtonItem")->hasActiveFocus());
    call(scene, "closeModal");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QVERIFY(before->hasActiveFocus());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SideSheetKeyboard>(argc, argv);
}

#include "tst_sidesheetkeyboard.moc"
