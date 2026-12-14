// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// ShaderWarmup makes its items with the first picture of its window, where nobody finds them,
// and lets go of them when that picture is done. What it draws is checked by tools/pipelines.
// The platform plugin offscreen would get the software renderer, for which nothing is made
// (tst_shaderwarmup.qml): here Qt draws with the graphics API that does nothing.
class tst_ShaderWarmup : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void onceWithTheFirstPicture();
    void nobodyFindsThem();
    void windowGoesBefore();

private:
    std::unique_ptr<QQuickWindow> create();

    QQmlEngine m_engine;
};

// The items in the window's root item that stand below everything, which are ShaderWarmup's
static QQuickItem *waysIn(const QQuickWindow *window)
{
    const QList<QQuickItem *> children = window->contentItem()->childItems();
    for (QQuickItem *child : children) {
        if (child->z() < -1)
            return child;
    }
    return nullptr;
}

static int accessibleObjectsIn(QAccessibleInterface *parent)
{
    int count = 0;
    for (int i = 0; parent && i < parent->childCount(); ++i)
        count += 1 + accessibleObjectsIn(parent->child(i));
    return count;
}

void tst_ShaderWarmup::initTestCase()
{
    // Qt Quick Controls gives a control its role only while accessibility is in use
    QAccessible::setActive(true);
}

std::unique_ptr<QQuickWindow> tst_ShaderWarmup::create()
{
    QQmlComponent component(&m_engine);
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n"
                      "ApplicationWindow {\n"
                      "    width: 200; height: 100\n"
                      "    ShaderWarmup { objectName: \"warmup\" }\n"
                      "    TextButton { objectName: \"button\"; x: 20; y: 20; text: \"Label\" }\n"
                      "}\n",
                      QUrl());
    std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(component.create()));
    if (!window)
        qWarning() << component.errorString();
    return window;
}

void tst_ShaderWarmup::onceWithTheFirstPicture()
{
    const std::unique_ptr<QQuickWindow> window = create();
    QVERIFY(window);
    // a window that is not shown has nothing but the place for them
    QVERIFY(waysIn(window.get()));
    QVERIFY(waysIn(window.get())->childItems().isEmpty());

    // afterAnimating comes with each picture, when its items are made and before it is drawn
    QList<bool> pictures;
    connect(window.get(), &QQuickWindow::afterAnimating, this, [&] {
        const QQuickItem *ways = waysIn(window.get());
        pictures.append(ways && !ways->childItems().isEmpty());
    });
    window->show();
    QTRY_VERIFY(!pictures.isEmpty());
    QVERIFY(pictures.first());
    QTRY_VERIFY(!waysIn(window.get()));

    // what is left is the object, and the next picture has nothing of them
    auto *warmup = window->findChild<QObject *>("warmup");
    QVERIFY(warmup);
    QVERIFY(warmup->children().isEmpty());
    const qsizetype before = pictures.size();
    window->update();
    QTRY_VERIFY(pictures.size() > before);
    QVERIFY(!pictures.last());
}

void tst_ShaderWarmup::nobodyFindsThem()
{
    const std::unique_ptr<QQuickWindow> window = create();
    QVERIFY(window);
    auto *button = window->findChild<QQuickItem *>("button");
    QVERIFY(button);
    const QRectF content = window->contentItem()->childrenRect();

    bool looked = false;
    int accessible = 0;
    connect(window.get(), &QQuickWindow::afterAnimating, this, [&] {
        const QQuickItem *ways = waysIn(window.get());
        if (looked || !ways || ways->childItems().isEmpty())
            return;
        looked = true;
        QCOMPARE(window->contentItem()->childrenRect(), content);
        QVERIFY(window->contentItem()->childAt(1, 1) != ways);
        // the Tab key goes from the button to the button, past everything else
        for (const bool forward : { true, false }) {
            const QQuickItem *next = button->nextItemInFocusChain(forward);
            QVERIFY(!ways->isAncestorOf(next));
        }
        QVERIFY(!window->activeFocusItem() || !ways->isAncestorOf(window->activeFocusItem()));
        accessible = accessibleObjectsIn(QAccessible::queryAccessibleInterface(window.get()));
    });
    window->show();
    QTRY_VERIFY(looked && !waysIn(window.get()));
    // no more than without them
    QVERIFY(accessible > 0);
    QCOMPARE(accessible,
             accessibleObjectsIn(QAccessible::queryAccessibleInterface(window.get())));
}

// A window may go while its first picture is still to come
void tst_ShaderWarmup::windowGoesBefore()
{
    std::unique_ptr<QQuickWindow> window = create();
    QVERIFY(window);
    window->show();
    window.reset();
    QCoreApplication::processEvents();
}

int main(int argc, char *argv[])
{
    QQuickWindow::setSceneGraphBackend(QStringLiteral("rhi"));
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Null);
    QGuiApplication app(argc, argv);
    tst_ShaderWarmup test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_shaderwarmup.moc"
