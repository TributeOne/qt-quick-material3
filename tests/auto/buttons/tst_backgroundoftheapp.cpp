// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// A button whose app gives it a background of its own has that one alone: Qt Quick
// Controls makes a style's delegate only when it is needed, unless something names it by an
// id, and then it is made beside the app's and stays, hidden. So the style's container has no
// id, and nothing of the button reaches for it.
class tst_BackgroundOfTheApp : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void onlyTheAppsBackground_data();
    void onlyTheAppsBackground();
    void iconAndFloatingActionButton_data();
    void iconAndFloatingActionButton();

private:
    QQuickView m_view;
};

// The style's containers that belong to a button, as its background or beside it
static int containersOf(const QObject *button)
{
    int count = 0;
    const auto objects = button->findChildren<QObject *>();
    for (const QObject *object : objects) {
        if (QByteArray(object->metaObject()->className()).startsWith("ButtonContainer"))
            ++count;
    }
    return count;
}

void tst_BackgroundOfTheApp::initTestCase()
{
    m_view.resize(300, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_BackgroundOfTheApp::onlyTheAppsBackground_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<bool>("expressive");
    for (const bool expressive : { false, true }) {
        const char *level = expressive ? "Expressive" : "Material 3";
        QTest::addRow("TextButton, %s", level) << QByteArray("TextButton") << expressive;
        QTest::addRow("FilledButton, %s", level) << QByteArray("FilledButton") << expressive;
        QTest::addRow("OutlinedButton, %s", level) << QByteArray("OutlinedButton") << expressive;
        QTest::addRow("ElevatedButton, %s", level) << QByteArray("ElevatedButton") << expressive;
    }
}

void tst_BackgroundOfTheApp::onlyTheAppsBackground()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, expressive);
    const QByteArray level = expressive ? "Theme.styleVariant: Theme.Material3Expressive; " : "";
    for (const bool own : { false, true }) {
        QQmlComponent component(m_view.engine());
        component.setData("import QtQuick\nimport Material3\n" + type + " { " + level
                                  + "text: \"Label\"; checkable: true"
                                  + (own ? "; background: Rectangle { objectName: \"own\" }" : "")
                                  + " }",
                          QUrl());
        const std::unique_ptr<QQuickItem> button(qobject_cast<QQuickItem *>(component.create()));
        QVERIFY2(button, qPrintable(component.errorString()));
        button->setParentItem(m_view.contentItem());
        const auto *background = button->property("background").value<QQuickItem *>();
        QVERIFY(background);
        QCOMPARE(background->objectName(), own ? QStringLiteral("own") : QString());
        QCOMPARE(containersOf(button.get()), own ? 0 : 1);

        // pressed, released and so selected: still none, and no error of a container that
        // is not there
        const QPoint at = button->mapToScene({ button->width() / 2, button->height() / 2 })
                                  .toPoint();
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, at);
        QVERIFY(button->property("checked").toBool());
        button->setProperty("checkable", false);
        button->setProperty("checkable", true);
        QCOMPARE(containersOf(button.get()), own ? 0 : 1);
        QCOMPARE(button->property("background").value<QQuickItem *>(), background);
    }
}

// The same of an IconButton of each kind and of a FloatingActionButton, in both levels: the
// Expressive form reaches for nothing of the style's container either, pressed, selected
// and through a change of the level
void tst_BackgroundOfTheApp::iconAndFloatingActionButton_data()
{
    QTest::addColumn<QByteArray>("button");
    QTest::addColumn<bool>("expressive");
    QTest::addColumn<bool>("toggles");
    for (const bool expressive : { false, true }) {
        const char *level = expressive ? "Expressive" : "Material 3";
        for (const char *variant : { "Standard", "Filled", "FilledTonal", "Outlined" }) {
            QTest::addRow("IconButton %s, %s", variant, level)
                    << QByteArray("IconButton { variant: IconButton.") + variant
                               + "; icon.name: \"add\"; checkable: true"
                                 "; sizeVariant: ButtonSizeVariant.Medium"
                                 "; shapeVariant: ButtonShapeVariant.Square"
                    << expressive << true;
        }
        QTest::addRow("FloatingActionButton, %s", level)
                << QByteArray("FloatingActionButton { text: \"Label\"; icon.name: \"add\"")
                << expressive << false;
    }
}

void tst_BackgroundOfTheApp::iconAndFloatingActionButton()
{
    QFETCH(QByteArray, button);
    QFETCH(bool, expressive);
    QFETCH(bool, toggles);
    for (const bool own : { false, true }) {
        QQmlComponent component(m_view.engine());
        component.setData(QByteArray("import QtQuick\nimport Material3\nItem { property bool"
                                     " expressive: ")
                                  + (expressive ? "true" : "false")
                                  + "\nTheme.styleVariant: expressive ?"
                                    " Theme.Material3Expressive : Theme.Material3\n"
                                  + button + "; objectName: \"button\""
                                  + (own ? "; background: Rectangle { objectName: \"own\" }" : "")
                                  + " } }",
                          QUrl());
        const std::unique_ptr<QQuickItem> stage(qobject_cast<QQuickItem *>(component.create()));
        QVERIFY2(stage, qPrintable(component.errorString()));
        stage->setParentItem(m_view.contentItem());
        auto *item = stage->findChild<QQuickItem *>(QStringLiteral("button"));
        QVERIFY(item);
        const auto *background = item->property("background").value<QQuickItem *>();
        QVERIFY(background);
        QCOMPARE(background->objectName(), own ? QStringLiteral("own") : QString());
        QCOMPARE(containersOf(item), own ? 0 : 1);

        const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, at);
        if (toggles)
            QVERIFY(item->property("checked").toBool());
        stage->setProperty("expressive", !expressive);
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, at);
        stage->setProperty("expressive", expressive);
        QCOMPARE(containersOf(item), own ? 0 : 1);
        QCOMPARE(item->property("background").value<QQuickItem *>(), background);
    }
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_BackgroundOfTheApp test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_backgroundoftheapp.moc"
