// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"
#include "typography/textstyle.h"

#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <memory>

using Material3::TextStyle;
using Material3::Theme;

// What a ListTile does with a Label at its start or end (leadingAndTrailingTextStyle), and what
// assistive technology is told of a tile that is dimmed while the button at its end works.
class tst_ListTileLabel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void styleOfTheTile();
    void lookOfTheApp();
    void dimmedTold_data();
    void dimmedTold();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &code);

    QQuickView m_view;
};

void tst_ListTileLabel::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ListTileLabel::create(const QByteArray &code)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n"
                      "ListTile { width: 400; title: \"Title\"; Theme.brightness: Theme.Light\n"
                              + code + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> tile(qobject_cast<QQuickItem *>(component.create()));
    if (tile)
        tile->setParentItem(m_view.contentItem());
    else
        qWarning() << component.errorString();
    return tile;
}

static Theme *themeOf(QQuickItem *item)
{
    return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(item));
}

static QColor colorOf(const QObject *label)
{
    return label->property("color").value<QColor>();
}

static QFont fontOf(const QObject *label)
{
    return label->property("font").value<QFont>();
}

void tst_ListTileLabel::styleOfTheTile()
{
    const auto tile = create("trailing: Label { text: \"3:20\" }");
    QVERIFY(tile);
    auto *label = tile->property("trailing").value<QQuickItem *>();
    Theme *theme = themeOf(tile.get());
    // labelSmall in onSurfaceVariant (generated/list_tile_defaults_m3.g.dart:35-36)
    QCOMPARE(fontOf(label), theme->textTheme().labelSmall().font());
    QCOMPARE(label->height(), 16.0);
    QCOMPARE(colorOf(label), theme->colorScheme().onSurfaceVariant());

    // it follows the theme, and the tile's style and states
    theme->setBrightness(Theme::Dark);
    QCOMPARE(colorOf(label), theme->colorScheme().onSurfaceVariant());
    const TextStyle large = theme->textTheme().bodyLarge();
    tile->setProperty("leadingAndTrailingTextStyle", QVariant::fromValue(large));
    QCOMPARE(fontOf(label), large.font());
    QCOMPARE(label->height(), large.pixelLineHeight());
    tile->setProperty("selected", true);
    QTRY_COMPARE(colorOf(label), theme->colorScheme().primary());
    tile->setProperty("dimmed", true);
    QTRY_COMPARE(colorOf(label), theme->disabledColor());
}

// The app's look wins, the font and the color each by itself, and a binding of the app's that
// has every Label's color at first has its turn later
void tst_ListTileLabel::lookOfTheApp()
{
    const auto tile = create("property bool warn: false\nid: tile\n"
                             "leading: Label { text: \"1\"; font: Theme.textTheme.titleLarge.font }\n"
                             "trailing: Label { text: \"2\"\n"
                             "color: tile.warn ? Theme.colorScheme.error : Theme.colorScheme.onSurface }");
    QVERIFY(tile);
    const Theme *theme = themeOf(tile.get());
    const auto *leading = tile->property("leading").value<QQuickItem *>();
    const auto *trailing = tile->property("trailing").value<QQuickItem *>();
    QCOMPARE(fontOf(leading), theme->textTheme().titleLarge().font());
    QCOMPARE(colorOf(leading), theme->colorScheme().onSurfaceVariant());
    QCOMPARE(fontOf(trailing), theme->textTheme().labelSmall().font());
    QCOMPARE(colorOf(trailing), theme->colorScheme().onSurfaceVariant());
    tile->setProperty("warn", true);
    QCOMPARE(colorOf(trailing), theme->colorScheme().error());
    tile->setProperty("selected", true);
    QTRY_COMPARE(colorOf(leading), theme->colorScheme().primary());
    QCOMPARE(colorOf(trailing), theme->colorScheme().error());
    tile->setProperty("warn", false);
    QCOMPARE(colorOf(trailing), theme->colorScheme().primary());
}

void tst_ListTileLabel::dimmedTold_data()
{
    QTest::addColumn<bool>("late");
    QTest::newRow("from the start") << false;
    QTest::newRow("later") << true;
}

void tst_ListTileLabel::dimmedTold()
{
    QFETCH(bool, late);
    const auto tile = create(QByteArray(late ? "" : "dimmed: true\n")
                             + "subtitle: \"Text\"; trailing: IconButton { text: \"More\" }");
    QVERIFY(tile);
    tile->setProperty("dimmed", true);

    // in the window: first the row, which cannot be used, then its button, which can
    QAccessibleInterface *content = QAccessible::queryAccessibleInterface(&m_view);
    QVERIFY(content);
    QCOMPARE(content->childCount(), 2);
    const QAccessibleInterface *row = content->child(0);
    QCOMPARE(row->text(QAccessible::Name), QStringLiteral("Title"));
    QCOMPARE(row->text(QAccessible::Description), QStringLiteral("Text"));
    QCOMPARE(row->role(), QAccessible::ListItem);
    QVERIFY(row->state().disabled);
    QVERIFY(!row->state().focusable);
    QCOMPARE(row->rect().size(), tile->size().toSize());
    QAccessibleInterface *button = content->child(1);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("More"));
    QVERIFY(!button->state().disabled);
    auto *more = tile->property("trailing").value<QQuickItem *>();
    QSignalSpy clicks(more, SIGNAL(clicked()));
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(clicks.size(), 1);

    tile->setProperty("dimmed", false);
    QCOMPARE(content->childCount(), 1);
    QCOMPARE(content->child(0)->object(), tile.get());
    QVERIFY(!content->child(0)->state().disabled);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ListTileLabel test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_listtilelabel.moc"
