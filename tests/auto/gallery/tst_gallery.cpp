// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"

#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlApplicationEngine>
#include <QtQml/qqml.h>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>
#include <QtCore/QSet>

using Material3::Theme;

// The gallery's control for the whole window that switches Material 3 Expressive on
// (examples/gallery/StartPage.qml, Main.qml): off at the start; on, a page's controls have
// the level, and so has what a page opens in a popup; off again, they are as before. The
// test loads the gallery's own window, so it is built only with the gallery
// (tests/auto/CMakeLists.txt) and skips without it.
class tst_Gallery : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void offAtTheStart();
    void switchesAPagesControls();
    void reachesWhatAPageOpens();
    void pagesHaveNoSwitchOfTheirOwn();

private:
    QObject *find(const QString &objectName) const;
    QObject *findWhere(const std::function<bool(QObject *)> &matches) const;
    void openPage(const QString &title);
    void choose(int index);
    static Theme::StyleVariant levelOf(QObject *object);

    QQmlApplicationEngine m_engine;
    QQuickWindow *m_window = nullptr;
};

void tst_Gallery::initTestCase()
{
#ifndef MATERIAL3_TEST_HAS_GALLERY
    QSKIP("the gallery is not built (MATERIAL3_BUILD_EXAMPLES)");
#else
    m_engine.loadFromModule("Material3Gallery", "Main");
    m_window = qobject_cast<QQuickWindow *>(m_engine.rootObjects().value(0));
    QVERIFY(m_window);
    QVERIFY(QTest::qWaitForWindowExposed(m_window));
#endif
}

// The first object below the window, among the children of objects and of items, for which
// a function holds
QObject *tst_Gallery::findWhere(const std::function<bool(QObject *)> &matches) const
{
    QSet<QObject *> seen;
    QList<QObject *> open { m_window, m_window->contentItem() };
    while (!open.isEmpty()) {
        QObject *object = open.takeFirst();
        if (!object || seen.contains(object))
            continue;
        seen.insert(object);
        if (matches(object))
            return object;
        open.append(object->children());
        if (const auto *item = qobject_cast<QQuickItem *>(object)) {
            const QList<QQuickItem *> children = item->childItems();
            for (QQuickItem *child : children)
                open.append(child);
        }
    }
    return nullptr;
}

QObject *tst_Gallery::find(const QString &objectName) const
{
    return findWhere([&](QObject *object) { return object->objectName() == objectName; });
}

void tst_Gallery::openPage(const QString &title)
{
    QObject *start = findWhere([](QObject *object) {
        return object->metaObject()->indexOfSignal("pageSelected(int)") >= 0;
    });
    QVERIFY(start);
    const int index = start->property("titles").toStringList().indexOf(title);
    QVERIFY(index >= 0);
    QVERIFY(QMetaObject::invokeMethod(start, "pageSelected", Q_ARG(int, index)));
}

// As a choice in the box of the start page
void tst_Gallery::choose(int index)
{
    QObject *box = find(QStringLiteral("expressiveBox"));
    QVERIFY(box);
    QVERIFY(box->setProperty("currentIndex", index));
    QVERIFY(QMetaObject::invokeMethod(box, "activated", Q_ARG(int, index)));
}

Theme::StyleVariant tst_Gallery::levelOf(QObject *object)
{
    const auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(object, true));
    return theme ? theme->styleVariant() : Theme::StyleVariant(-1);
}

void tst_Gallery::offAtTheStart()
{
    QObject *box = find(QStringLiteral("expressiveBox"));
    QVERIFY(box);
    QCOMPARE(box->property("currentIndex").toInt(), 0);
    QCOMPARE(box->property("count").toInt(), 2);
    QCOMPARE(levelOf(m_window), Theme::Material3);
    // beside the two other controls for the whole window
    QVERIFY(find(QStringLiteral("brightnessBox")));
    QVERIFY(find(QStringLiteral("platformBox")));
    // In a window as narrow as a small phone the box still has room beside its label, and
    // ends where the other two end
    const QSize size = m_window->size();
    m_window->resize(320, 600);
    auto *item = qobject_cast<QQuickItem *>(box);
    auto *platform = qobject_cast<QQuickItem *>(find(QStringLiteral("platformBox")));
    QVERIFY(item && platform);
    QTRY_COMPARE(item->mapToScene(QPointF(item->width(), 0)).x(), 320.0 - 16.0);
    QCOMPARE(item->x(), platform->x());
    QCOMPARE(item->width(), platform->width());
    // its label stands on two lines there, so the boxes are not narrower than they need
    QVERIFY2(item->width() >= 180.0, qPrintable(QString::number(item->width())));
    QVERIFY(platform->width() >= platform->implicitWidth());
    m_window->resize(size);
}

void tst_Gallery::switchesAPagesControls()
{
    openPage(QStringLiteral("Buttons"));
    QObject *button = nullptr;
    QTRY_VERIFY((button = find(QStringLiteral("filledButton"))));
    QCOMPARE(levelOf(button), Theme::Material3);
    const double padding = button->property("leftPadding").toDouble();
    const double height = button->property("implicitHeight").toDouble();
    // FilledButton: 24 at each side of the label (filled_button.dart), 16 with Material 3
    // Expressive in its small size
    QCOMPARE(padding, 24.0);

    choose(1);
    QCOMPARE(levelOf(m_window), Theme::Material3Expressive);
    QCOMPARE(levelOf(button), Theme::Material3Expressive);
    QTRY_COMPARE(button->property("leftPadding").toDouble(), 16.0);

    // and off again: as before
    choose(0);
    QCOMPARE(levelOf(button), Theme::Material3);
    QTRY_COMPARE(button->property("leftPadding").toDouble(), padding);
    QCOMPARE(button->property("implicitHeight").toDouble(), height);
}

// A dialog that a page opens, and a button in it
void tst_Gallery::reachesWhatAPageOpens()
{
    choose(1);
    openPage(QStringLiteral("Dialog"));
    QObject *opener = nullptr;
    QTRY_VERIFY((opener = find(QStringLiteral("actionsButton"))));
    QVERIFY(QMetaObject::invokeMethod(opener, "clicked"));
    QObject *popup = nullptr;
    QTRY_VERIFY((popup = findWhere([](QObject *object) {
        return object->inherits("QQuickPopup") && object->property("opened").toBool();
    })));
    QCOMPARE(levelOf(popup), Theme::Material3Expressive);
    auto *content = popup->property("contentItem").value<QQuickItem *>();
    QVERIFY(content && content->parentItem());
    QCOMPARE(levelOf(content), Theme::Material3Expressive);
    // a button of the dialog, in the window's overlay
    QQuickItem *button = nullptr;
    QList<QQuickItem *> open { content->parentItem() };
    while (!open.isEmpty() && !button) {
        QQuickItem *item = open.takeFirst();
        if (item->inherits("QQuickAbstractButton"))
            button = item;
        open.append(item->childItems());
    }
    QVERIFY(button);
    QCOMPARE(levelOf(button), Theme::Material3Expressive);
    // switched off while it is open, it follows
    choose(0);
    QCOMPARE(levelOf(button), Theme::Material3);
    QCOMPARE(levelOf(content), Theme::Material3);
    QVERIFY(QMetaObject::invokeMethod(popup, "close"));
}

// The two pages that had a switch for the level follow the window's
void tst_Gallery::pagesHaveNoSwitchOfTheirOwn()
{
    choose(0);
    QVERIFY(!find(QStringLiteral("expressiveSwitch")));
    openPage(QStringLiteral("Button Group"));
    QObject *motion = nullptr;
    QTRY_VERIFY((motion = find(QStringLiteral("standardMotion"))));
    QVERIFY(!find(QStringLiteral("expressive")));
    QCOMPARE(levelOf(motion), Theme::Material3);
    choose(1);
    QCOMPARE(levelOf(motion), Theme::Material3Expressive);
    // the page's own motion scheme stays the page's
    const auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(motion, true));
    QVERIFY(theme);
    QCOMPARE(theme->motionScheme(), Theme::ExpressiveMotion);
    choose(0);
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_Gallery test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_gallery.moc"
