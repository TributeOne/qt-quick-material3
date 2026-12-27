// SPDX-License-Identifier: BSD-3-Clause
#include "spring/springs.h"
#include "theme/theme.h"

#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/qqml.h>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

using Material3::Springs;
using Material3::Theme;

// Springs::motionScheme(), the scheme of a component that is the same in both levels of the
// style (a MaterialButtonGroup, a SplitButton): Theme.motionScheme where an app has set it, in
// either level; where nobody has, the expressive scheme with Theme.Material3Expressive and the
// standard one with Theme.Material3, as the plain theme of Compose Material 3 has the standard
// scheme and its expressive theme the expressive one (compose material3: MaterialTheme.kt:178,
// 257). Springs::expressiveScheme(), which every other component asks, is as it was.
class tst_MotionScheme : public QObject
{
    Q_OBJECT

private slots:
    void schemeAround_data();
    void schemeAround();
    void setAndReset();
    void noThemeAtAll();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQmlEngine m_engine;
};

std::unique_ptr<QQuickItem> tst_MotionScheme::create(const QByteArray &qml)
{
    QQmlComponent component(&m_engine);
    component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item)
        qWarning() << component.errorString();
    return item;
}

void tst_MotionScheme::schemeAround_data()
{
    QTest::addColumn<QByteArray>("outer");
    QTest::addColumn<QByteArray>("inner");
    QTest::addColumn<int>("scheme");
    QTest::addColumn<int>("expressiveScheme"); // -1: none

    const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
    const QByteArray standard = "Theme.motionScheme: Theme.StandardMotion; ";
    const QByteArray bouncy = "Theme.motionScheme: Theme.ExpressiveMotion; ";
    QTest::newRow("material 3, nothing set")
            << QByteArray() << QByteArray() << int(Theme::StandardMotion) << -1;
    QTest::newRow("material 3, expressive scheme set")
            << bouncy << QByteArray() << int(Theme::ExpressiveMotion) << -1;
    QTest::newRow("material 3, expressive scheme set inside")
            << QByteArray() << bouncy << int(Theme::ExpressiveMotion) << -1;
    QTest::newRow("material 3, standard scheme set")
            << standard << QByteArray() << int(Theme::StandardMotion) << -1;
    QTest::newRow("expressive, nothing set") << expressive << QByteArray()
                                             << int(Theme::ExpressiveMotion)
                                             << int(Theme::ExpressiveMotion);
    QTest::newRow("expressive inside, nothing set") << QByteArray() << expressive
                                                    << int(Theme::ExpressiveMotion)
                                                    << int(Theme::ExpressiveMotion);
    QTest::newRow("expressive, standard scheme set")
            << expressive + standard << QByteArray() << int(Theme::StandardMotion)
            << int(Theme::StandardMotion);
    QTest::newRow("expressive inside, standard scheme set outside")
            << standard << expressive << int(Theme::StandardMotion) << int(Theme::StandardMotion);
    QTest::newRow("back to material 3 inside an expressive theme")
            << expressive << QByteArray("Theme.styleVariant: Theme.Material3; ")
            << int(Theme::StandardMotion) << -1;
    QTest::newRow("back to material 3 inside, expressive scheme set outside")
            << expressive + bouncy << QByteArray("Theme.styleVariant: Theme.Material3; ")
            << int(Theme::ExpressiveMotion) << -1;
}

void tst_MotionScheme::schemeAround()
{
    QFETCH(QByteArray, outer);
    QFETCH(QByteArray, inner);
    QFETCH(int, scheme);
    QFETCH(int, expressiveScheme);

    const std::unique_ptr<QQuickItem> item =
            create("Item { " + outer + "\nItem { " + inner
                   + "\nItem { objectName: \"leaf\"; Item { objectName: \"inside\" } } } }");
    QVERIFY(item);
    // an item without a Theme of its own, and an object in it
    const auto *leaf = item->findChild<QQuickItem *>(QStringLiteral("leaf"));
    const auto *inside = item->findChild<QQuickItem *>(QStringLiteral("inside"));
    QVERIFY(leaf && inside);
    for (const QObject *object : { static_cast<const QObject *>(leaf),
                                   static_cast<const QObject *>(inside) }) {
        QCOMPARE(int(Springs::motionScheme(object)), scheme);
        const std::optional<Theme::MotionScheme> other = Springs::expressiveScheme(object);
        QCOMPARE(other ? int(*other) : -1, expressiveScheme);
    }
    // nothing was made for the answer
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(leaf, false));
}

// The property itself is what it was: ExpressiveMotion until it is set, in both levels
void tst_MotionScheme::setAndReset()
{
    const std::unique_ptr<QQuickItem> item = create("Item { Theme.brightness: Theme.Light }");
    QVERIFY(item);
    auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(item.get(), false));
    QVERIFY(theme);
    QCOMPARE(theme->motionScheme(), Theme::ExpressiveMotion);
    QCOMPARE(Springs::motionScheme(item.get()), Theme::StandardMotion);
    theme->setMotionScheme(Theme::ExpressiveMotion);
    QCOMPARE(theme->motionScheme(), Theme::ExpressiveMotion);
    QCOMPARE(Springs::motionScheme(item.get()), Theme::ExpressiveMotion);
    theme->resetMotionScheme();
    QCOMPARE(Springs::motionScheme(item.get()), Theme::StandardMotion);
    theme->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(Springs::motionScheme(item.get()), Theme::ExpressiveMotion);
    theme->setMotionScheme(Theme::StandardMotion);
    QCOMPARE(Springs::motionScheme(item.get()), Theme::StandardMotion);
}

// An object that no theme is around is in the default theme, Material 3 with nothing set
void tst_MotionScheme::noThemeAtAll()
{
    const std::unique_ptr<QQuickItem> item = create("Item { }");
    QVERIFY(item);
    QCOMPARE(Springs::motionScheme(item.get()), Theme::StandardMotion);
    QObject plain;
    QCOMPARE(Springs::motionScheme(&plain), Theme::StandardMotion);
    QCOMPARE(Springs::motionScheme(nullptr), Theme::StandardMotion);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_MotionScheme test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_motionscheme.moc"
