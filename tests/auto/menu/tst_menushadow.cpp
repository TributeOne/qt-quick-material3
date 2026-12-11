// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "menu/menumotion.h"

using Material3::MenuMotion;

// The shadow of the style's Menu while it opens, on the test's own clock
// (ink/steppedscene.h). A shader draws the shadow: in a real window only; the offscreen
// platform draws no shaders, so this test skips there. The surface's own pixels and sizes
// at the same moments are in tst_menuanimation.cpp.
class tst_MenuShadow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void shadowFadesWithTheSurface();
};

// The scene of the reference: 240 x 240, an anchor in the place of the button at (16, 16),
// a menu of three entries opened over it
static const QByteArray menuScene =
        "import QtQuick.Controls\n"
        "Item { id: root; width: 240; height: 240\n"
        "function openMenu() { menu.popup(anchor, 0, 0) }\n"
        "Item { id: anchor; x: 16; y: 16; width: 40; height: 40 }\n"
        "Menu { id: menu\n"
        // the window of a QQuickView has no theme of its own to follow
        "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
        "MenuItem { text: \"Item 1\" }\n"
        "MenuItem { text: \"Item 2\" }\n"
        "MenuItem { text: \"Item 3\"; enabled: false }\n"
        "} }";

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

void tst_MenuShadow::initTestCase()
{
    if (QGuiApplication::platformName() == QLatin1String("offscreen"))
        QSKIP("needs a window that draws with the graphics card");
}

// The shadow fades with the surface: at 50 ms it is there at half of its strength, below
// the surface's lower edge at 40. A shader draws it, so in a real window only.
void tst_MenuShadow::shadowFadesWithTheSurface()
{
    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    const QImage open = scene.grab();
    const int full = 255 - SteppedScene::colorAt(open, 16 + 42, 16 + 161.5).red();
    QVERIFY2(full > 4, qPrintable(QString::number(full)));

    SteppedScene opening(menuScene);
    QVERIFY(opening.isValid());
    call(opening, "openMenu");
    opening.step(0);
    opening.step(50);
    const QImage image = opening.grab();
    const int half = 255 - SteppedScene::colorAt(image, 16 + 42, 16 + 41.5).red();
    QVERIFY2(qAbs(half - full / 2.0) <= 1.5,
             qPrintable(QStringLiteral("%1 of %2").arg(half).arg(full)));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuShadow>(argc, argv);
}

#include "tst_menushadow.moc"
