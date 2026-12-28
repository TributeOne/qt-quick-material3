// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QColor>

#include <cmath>

// A CircleAvatar on its way from one look to another, in stepped time (ink/steppedscene.h):
// 200 ms, linearly, all in one go that starts again with every change
// (circle_avatar.dart:232-239; flutter: widgets/implicit_animations.dart:387-441).
class tst_CircleAvatarMotion : public QObject
{
    Q_OBJECT

private slots:
    void radiusAndColor();
    void oneGoForAll();
    void minAndMaxRadius();
    void toAndFromNoEnd();
    void madeWithoutAWay();
    void inAPopup();
    void themeChange();
    void backgroundImage();
    void oneImageToAnother();
    void anotherOnTheWay();
    void foregroundImage();
    void foregroundOnTheWay();
    void changedWhileHidden();
};

static const char red[] =
        "data:image/png;base64,"
        "iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwkpAAAAEElEQVR42mP4z8AARwzEcQCukw/x"
        "OF6MEQAAAABJRU5ErkJggg==";
static const char blue[] =
        "data:image/png;base64,"
        "iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwkpAAAAEElEQVR42mNgYPiPhIjiAACOsw/x"
        "W6KAvAAAAABJRU5ErkJggg==";

static QByteArray avatar(const QByteArray &properties)
{
    return "Item { width: 200; height: 200\nCircleAvatar { objectName: \"avatar\"\n" + properties
            + " } }";
}

static QQuickItem *itemOf(const QObject *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

static QColor colorOf(const QQuickItem *avatar)
{
    return itemOf(avatar, "background")->property("color").value<QColor>();
}

// The opacities of the images that are drawn, from below
static QList<double> opacitiesOf(const QQuickItem *avatar, const char *name)
{
    QList<double> opacities;
    const QQuickItem *images = itemOf(avatar, name);
    if (!images)
        return opacities;
    const QList<QQuickItem *> children = images->childItems();
    for (const QQuickItem *child : children) {
        if (child->property("loaded").toBool())
            opacities << child->opacity();
    }
    return opacities;
}

static bool near(const QList<double> &found, const QList<double> &expected)
{
    if (found.size() != expected.size())
        return false;
    for (int i = 0; i < found.size(); ++i) {
        if (std::abs(found.at(i) - expected.at(i)) > 0.001)
            return false;
    }
    return true;
}

#define COMPARE_OPACITIES(found, ...)                                                         \
    do {                                                                                      \
        const QList<double> opacities = found;                                                \
        QVERIFY2(near(opacities, QList<double> __VA_ARGS__),                                  \
                 qPrintable(QDebug::toString(opacities)));                                    \
    } while (false)

void tst_CircleAvatarMotion::radiusAndColor()
{
    SteppedScene stage(avatar("backgroundColor: \"#000000\"; radius: 10"));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    QCOMPARE(item->width(), 20.0);
    item->setProperty("radius", 30);
    item->setProperty("backgroundColor", QColor(200, 100, 0));
    QCOMPARE(item->width(), 20.0);
    QCOMPARE(colorOf(item), QColor(0, 0, 0));
    stage.step(0);
    stage.step(50);
    QCOMPARE(item->width(), 30.0);
    QCOMPARE(item->height(), 30.0);
    QCOMPARE(colorOf(item), QColor(50, 25, 0));
    stage.step(100);
    QCOMPARE(item->width(), 50.0);
    stage.step(50);
    QCOMPARE(item->width(), 60.0);
    QCOMPARE(colorOf(item), QColor(200, 100, 0));
}

// A change of the color on the way of the size gives both the whole time again
void tst_CircleAvatarMotion::oneGoForAll()
{
    SteppedScene stage(avatar("backgroundColor: \"#000000\"; radius: 10"));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    item->setProperty("radius", 30);
    stage.step(0);
    stage.step(100);
    QCOMPARE(item->width(), 40.0);
    item->setProperty("backgroundColor", QColor(200, 100, 0));
    QCOMPARE(item->width(), 40.0);
    stage.step(0);
    stage.step(100);
    QCOMPARE(item->width(), 50.0);
    QCOMPARE(colorOf(item), QColor(100, 50, 0));
    stage.step(100);
    QCOMPARE(item->width(), 60.0);
}

void tst_CircleAvatarMotion::minAndMaxRadius()
{
    SteppedScene stage(avatar("minRadius: 10"));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    QCOMPARE(item->width(), 20.0);
    item->setProperty("minRadius", 20);
    stage.step(0);
    stage.step(100);
    QCOMPARE(item->width(), 30.0);
    stage.step(100);
    QCOMPARE(item->width(), 40.0);
    // a size that is set is there at once
    item->setWidth(80);
    item->setHeight(80);
    QCOMPARE(itemOf(item, "background")->width(), 80.0);
}

void tst_CircleAvatarMotion::toAndFromNoEnd()
{
    SteppedScene stage(avatar("radius: 20"));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    item->setProperty("radius", qQNaN());
    item->setProperty("minRadius", 10);
    stage.step(0);
    stage.step(200);
    QCOMPARE(item->width(), 20.0);
    item->setProperty("maxRadius", 30);
    stage.step(0);
    stage.step(200);
    QCOMPARE(item->width(), 60.0);
}

// Nothing moves to the first look, in a dark theme, a chip and a tile neither
void tst_CircleAvatarMotion::madeWithoutAWay()
{
    SteppedScene stage(
            "Item { width: 300; height: 200; Theme.brightness: Theme.Dark\n"
            "CircleAvatar { objectName: \"alone\" }\n"
            "FilterChip { y: 60; text: \"Ada\"\n"
            "avatar: CircleAvatar { objectName: \"chip\"; radius: 10 } }\n"
            "ListTile { y: 120; width: 300; title: \"Ada\"\n"
            "leading: CircleAvatar { objectName: \"tile\" } } }");
    QVERIFY(stage.isValid());
    for (const char *name : { "alone", "chip", "tile" }) {
        const QQuickItem *item = stage.find(QLatin1String(name));
        QVERIFY(item);
        QCOMPARE(colorOf(item), QColor(0x4f, 0x37, 0x8b));
        QCOMPARE(item->width(), name == QLatin1String("chip") ? 20.0 : 40.0);
    }
}

// Made before its popup opens in a dark theme it is dark from the first picture on
void tst_CircleAvatarMotion::inAPopup()
{
    SteppedScene stage("import QtQuick.Templates as T\n"
                       "Item { width: 300; height: 200; Theme.brightness: Theme.Dark\n"
                       "T.Popup { objectName: \"popup\"; width: 100; height: 100\n"
                       "popupType: T.Popup.Item\n"
                       "contentItem: Item { CircleAvatar { objectName: \"avatar\" } } } }");
    QVERIFY(stage.isValid());
    auto *popup = stage.find<QObject>(QStringLiteral("popup"));
    QVERIFY(popup);
    const QQuickItem *item = itemOf(popup, "contentItem")->findChild<QQuickItem *>("avatar");
    QVERIFY(item);
    QVERIFY(QMetaObject::invokeMethod(popup, "open"));
    QVERIFY(item->isVisible());
    QCOMPARE(colorOf(item), QColor(0x4f, 0x37, 0x8b));
    stage.step(0);
    stage.step(100);
    QCOMPARE(colorOf(item), QColor(0x4f, 0x37, 0x8b));
}

// Another theme: the circle goes to its color, the text has its at once
void tst_CircleAvatarMotion::themeChange()
{
    SteppedScene stage("Item { property bool dark: false; width: 200; height: 200\n"
                       "Theme.brightness: dark ? Theme.Dark : Theme.Light\n"
                       "CircleAvatar { objectName: \"avatar\"; text: \"AH\" } }");
    QVERIFY(stage.isValid());
    const QQuickItem *item = stage.find(QStringLiteral("avatar"));
    const QColor light(0xea, 0xdd, 0xff);
    const QColor dark(0x4f, 0x37, 0x8b);
    QCOMPARE(colorOf(item), light);
    stage.root()->setProperty("dark", true);
    QCOMPARE(itemOf(item, "labelItem")->property("color").value<QColor>(), light);
    QCOMPARE(colorOf(item), light);
    stage.step(0);
    stage.step(100);
    QVERIFY(std::abs(colorOf(item).red() - (light.red() + dark.red()) / 2) <= 1);
    stage.step(100);
    QCOMPARE(colorOf(item), dark);
}

// The first one fades in over the color, and out again (BoxDecoration.lerp, flutter:
// painting/box_decoration.dart)
void tst_CircleAvatarMotion::backgroundImage()
{
    SteppedScene stage(avatar(""));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    QVERIFY(!itemOf(item, "backgroundImageItem"));
    item->setProperty("backgroundImage", QUrl(QString::fromLatin1(red)));
    // it is loaded beside the program; the time of the scene stands still
    QTRY_COMPARE(opacitiesOf(item, "backgroundImageItem").size(), 1);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 0 });
    stage.step(0);
    stage.step(50);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 0.25 });
    stage.step(150);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1 });
    item->setProperty("backgroundImage", QUrl());
    stage.step(0);
    stage.step(50);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 0.75 });
    stage.step(150);
    QVERIFY(!itemOf(item, "backgroundImageItem"));
}

static bool bothLoaded(const QQuickItem *item)
{
    return opacitiesOf(item, "backgroundImageItem").size() == 2;
}

// A * (1 - t) + B * t: the lower one whole, the upper one over it
void tst_CircleAvatarMotion::oneImageToAnother()
{
    SteppedScene stage(avatar(QByteArray("backgroundImage: \"") + red + "\""));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    QTRY_COMPARE(opacitiesOf(item, "backgroundImageItem").size(), 1);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1 });
    item->setProperty("backgroundImage", QUrl(QString::fromLatin1(blue)));
    QTRY_VERIFY(bothLoaded(item));
    stage.step(0);
    stage.step(50);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1, 0.25 });
    stage.step(150);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1 });
}

// Back to the first one from halfway: what is shown stays, and goes on from there
void tst_CircleAvatarMotion::anotherOnTheWay()
{
    SteppedScene stage(avatar(QByteArray("backgroundImage: \"") + red + "\""));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    QTRY_COMPARE(opacitiesOf(item, "backgroundImageItem").size(), 1);
    item->setProperty("backgroundImage", QUrl(QString::fromLatin1(blue)));
    QTRY_VERIFY(bothLoaded(item));
    stage.step(0);
    stage.step(100);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1, 0.5 });
    item->setProperty("backgroundImage", QUrl(QString::fromLatin1(red)));
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1, 0.5 });
    stage.step(0);
    stage.step(100);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1, 0.25 });
    stage.step(100);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1 });
}

// It comes and goes at once, and fades only over another one
void tst_CircleAvatarMotion::foregroundImage()
{
    SteppedScene stage(avatar(""));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    item->setProperty("foregroundImage", QUrl(QString::fromLatin1(red)));
    QTRY_COMPARE(opacitiesOf(item, "foregroundImageItem").size(), 1);
    COMPARE_OPACITIES(opacitiesOf(item, "foregroundImageItem"), { 1 });
    stage.step(200);
    item->setProperty("foregroundImage", QUrl(QString::fromLatin1(blue)));
    QTRY_COMPARE(opacitiesOf(item, "foregroundImageItem").size(), 2);
    stage.step(0);
    stage.step(100);
    COMPARE_OPACITIES(opacitiesOf(item, "foregroundImageItem"), { 1, 0.5 });
    item->setProperty("foregroundImage", QUrl());
    QVERIFY(!itemOf(item, "foregroundImageItem"));
}

// One that appears or goes starts nothing: the change of the size goes on
// (flutter: widgets/implicit_animations.dart:428-437)
void tst_CircleAvatarMotion::foregroundOnTheWay()
{
    SteppedScene stage(avatar("radius: 10"));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    item->setProperty("radius", 30);
    stage.step(0);
    stage.step(100);
    QCOMPARE(item->width(), 40.0);
    item->setProperty("foregroundImage", QUrl(QString::fromLatin1(red)));
    QTRY_COMPARE(opacitiesOf(item, "foregroundImageItem").size(), 1);
    COMPARE_OPACITIES(opacitiesOf(item, "foregroundImageItem"), { 1 });
    stage.step(50);
    QCOMPARE(item->width(), 50.0);
    COMPARE_OPACITIES(opacitiesOf(item, "foregroundImageItem"), { 1 });
    item->setProperty("foregroundImage", QUrl());
    QVERIFY(!itemOf(item, "foregroundImageItem"));
    stage.step(50);
    QCOMPARE(item->width(), 60.0);
}

// The time passes also while it is hidden, as in the source for one that is offstage (flutter:
// scheduler/ticker.dart:62-64)
void tst_CircleAvatarMotion::changedWhileHidden()
{
    SteppedScene stage(avatar(QByteArray("radius: 10; backgroundImage: \"") + red + "\""));
    QVERIFY(stage.isValid());
    QQuickItem *item = stage.find(QStringLiteral("avatar"));
    item->setVisible(false);
    item->setProperty("radius", 30);
    item->setProperty("backgroundImage", QUrl(QString::fromLatin1(blue)));
    stage.step(0);
    stage.step(100);
    item->setVisible(true);
    QCOMPARE(item->width(), 40.0);
    stage.step(100);
    QCOMPARE(item->width(), 60.0);
    QTRY_COMPARE(opacitiesOf(item, "backgroundImageItem").size(), 1);
    COMPARE_OPACITIES(opacitiesOf(item, "backgroundImageItem"), { 1 });
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CircleAvatarMotion>(argc, argv);
}

#include "tst_circleavatarmotion.moc"
