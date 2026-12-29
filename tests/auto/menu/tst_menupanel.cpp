// SPDX-License-Identifier: BSD-3-Clause
#include "menu/menupanel.h"
#include "theme/theme.h"

#include <QtGui/QKeySequence>
#include <QtTest/QTest>

// Qt's own switch for the letters after a "&", which macOS has off (qkeysequence.cpp)
QT_BEGIN_NAMESPACE
void Q_GUI_EXPORT qt_set_sequence_auto_mnemonic(bool b);
QT_END_NAMESPACE

using Material3::MenuPanel;
using Material3::Theme;
using namespace Qt::StringLiterals;

// The place of a submenu and of the menu of an anchor, the texts of shortcuts and accelerators and
// the paddings of an entry, against the source's rules (menu_anchor.dart: _MenuLayout,
// _LocalizedShortcutLabeler, MenuAcceleratorLabel, _MenuItemLabel;
// generated/menu_defaults_m3.g.dart: _scaledPadding).
class tst_MenuPanel : public QObject
{
    Q_OBJECT

private slots:
    void place_data();
    void place();
    void placeAt();
    void shortcut_data();
    void shortcut();
    void shortcutOfAStandardKey();
    void plain_data();
    void plain();
    void letterOf();
    void paddings();
};

void tst_MenuPanel::place_data()
{
    QTest::addColumn<QRectF>("anchor");
    QTest::addColumn<QSizeF>("menu");
    QTest::addColumn<QPointF>("offset");
    QTest::addColumn<bool>("beside");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<QPointF>("place");

    // in a window of 400 by 300, 10 of it above taken by an inset
    const QRectF middle(150, 100, 100, 48);
    const QSizeF menu(120, 112);
    const QPointF none;
    QTest::newRow("below") << middle << menu << none << false << false << QPointF(150, 148);
    QTest::newRow("below, mirrored") << middle << menu << none << false << true << QPointF(130, 148);
    QTest::newRow("beside") << middle << menu << QPointF(0, -8) << true << false << QPointF(250, 92);
    QTest::newRow("beside, mirrored")
        << middle << menu << QPointF(0, -8) << true << true << QPointF(30, 92);
    QTest::newRow("an offset") << middle << menu << QPointF(5, 7) << false << false
                               << QPointF(155, 155);
    QTest::newRow("an offset, mirrored")
        << middle << menu << QPointF(5, 7) << false << true << QPointF(125, 155);

    const QRectF right(290, 100, 100, 48);
    QTest::newRow("below at the right edge")
        << right << menu << none << false << false << QPointF(280, 148);
    QTest::newRow("beside at the right edge: the other side")
        << right << menu << none << true << false << QPointF(170, 100);
    const QRectF left(10, 100, 100, 48);
    QTest::newRow("beside at the left edge, mirrored: the other side")
        << left << menu << none << true << true << QPointF(110, 100);
    QTest::newRow("beside with room at no side: pushed in")
        << QRectF(110, 100, 200, 48) << menu << none << true << false << QPointF(280, 100);
    QTest::newRow("beside with room at no side, mirrored: pushed in")
        << QRectF(110, 100, 200, 48) << menu << none << true << true << QPointF(0, 100);

    const QRectF low(150, 240, 100, 48);
    QTest::newRow("no room below: above") << low << menu << none << false << false
                                          << QPointF(150, 128);
    QTest::newRow("no room below, an offset: above and away from the anchor")
        << low << menu << QPointF(0, 6) << false << false << QPointF(150, 122);
    QTest::newRow("beside, no room below: above the entry")
        << low << menu << QPointF(0, -8) << true << false << QPointF(250, 128);
    QTest::newRow("room neither below nor above: pushed up")
        << QRectF(150, 100, 100, 48) << QSizeF(120, 180) << none << false << false
        << QPointF(150, 120);
    QTest::newRow("too high above: below the anchor")
        << QRectF(150, 12, 100, 48) << menu << QPointF(0, -8) << true << false << QPointF(250, 60);
    QTest::newRow("larger than the window")
        << middle << QSizeF(500, 400) << none << true << false << QPointF(0, 10);
}

void tst_MenuPanel::place()
{
    QFETCH(QRectF, anchor);
    QFETCH(QSizeF, menu);
    QFETCH(QPointF, offset);
    QFETCH(bool, beside);
    QFETCH(bool, mirrored);
    QFETCH(QPointF, place);
    QCOMPARE(MenuPanel::place(anchor, menu, QRectF(0, 10, 400, 290), offset, beside, mirrored),
             place);
}

void tst_MenuPanel::placeAt()
{
    const QRectF window(0, 0, 400, 300);
    const QRectF anchor(100, 50, 200, 200);
    const QSizeF menu(120, 112);
    QCOMPARE(MenuPanel::placeAt({ 150, 80 }, anchor, menu, window, { 7, 9 }), QPointF(150, 80));
    // pushed in from the right; above the anchor has no room, so pushed up
    QCOMPARE(MenuPanel::placeAt({ 295, 240 }, anchor, menu, window, { 7, 9 }), QPointF(280, 188));
    // above the anchor, by the offset too (menu_anchor.dart:3606-3607)
    QCOMPARE(MenuPanel::placeAt({ 150, 230 }, { 100, 200, 200, 40 }, menu, window, { 7, 9 }),
             QPointF(150, 200 - 112 - 9));
}

void tst_MenuPanel::shortcut_data()
{
    QTest::addColumn<QVariant>("shortcut");
    QTest::addColumn<int>("platform");
    QTest::addColumn<QString>("text");

    const auto text = [](const char *keys) { return QVariant(QString::fromLatin1(keys)); };
    QTest::newRow("none") << QVariant() << int(Theme::MacOS) << QString();
    QTest::newRow("empty") << text("") << int(Theme::Linux) << QString();
    QTest::newRow("macOS") << text("Ctrl+S") << int(Theme::MacOS) << u"\u2318 S"_s;
    QTest::newRow("iOS, all modifiers") << text("Ctrl+Alt+Shift+Meta+K") << int(Theme::IOS)
                                        << u"\u2303 \u2325 \u21e7 \u2318 K"_s;
    QTest::newRow("Linux") << text("Ctrl+S") << int(Theme::Linux) << u"Ctrl+S"_s;
    QTest::newRow("Linux, all modifiers") << text("Ctrl+Alt+Shift+Meta+K") << int(Theme::Linux)
                                          << u"Alt+Ctrl+Meta+Shift+K"_s;
    QTest::newRow("Windows") << text("Meta+K") << int(Theme::Windows) << u"Win+K"_s;
    QTest::newRow("an arrow") << text("Alt+Left") << int(Theme::Android) << u"Alt+\u2190"_s;
    QTest::newRow("return") << text("Ctrl+Return") << int(Theme::MacOS) << u"\u2318 \u21b5"_s;
    QTest::newRow("a function key") << text("F5") << int(Theme::Windows) << u"F5"_s;
    QTest::newRow("a sequence") << QVariant::fromValue(QKeySequence(u"Ctrl+K, Ctrl+C"_s))
                                << int(Theme::Linux) << u"Ctrl+K, Ctrl+C"_s;
}

void tst_MenuPanel::shortcut()
{
    QFETCH(QVariant, shortcut);
    QFETCH(int, platform);
    QFETCH(QString, text);
    QCOMPARE(MenuPanel::shortcut(shortcut, platform), text);
}

// An action with shortcut: StandardKey.Copy has the number of the key
void tst_MenuPanel::shortcutOfAStandardKey()
{
    const QVariant number{int(QKeySequence::Copy)};
    const QVariant sequence = QVariant::fromValue(QKeySequence(QKeySequence::Copy));
    QVERIFY(!MenuPanel::shortcut(number, Theme::Linux).isEmpty());
    QCOMPARE(MenuPanel::shortcut(number, Theme::Linux), MenuPanel::shortcut(sequence, Theme::Linux));
}

void tst_MenuPanel::plain_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("plain");
    QTest::newRow("none") << u"File"_s << u"File"_s;
    QTest::newRow("the first letter") << u"&File"_s << u"File"_s;
    QTest::newRow("within") << u"Save &As"_s << u"Save As"_s;
    QTest::newRow("two are one") << u"R&&D"_s << u"R&D"_s;
    QTest::newRow("at the end") << u"File&"_s << u"File"_s;
}

void tst_MenuPanel::plain()
{
    QFETCH(QString, text);
    QFETCH(QString, plain);
    QCOMPARE(MenuPanel::plain(text), plain);
}

void tst_MenuPanel::letterOf()
{
    qt_set_sequence_auto_mnemonic(true);
    QCOMPARE(MenuPanel::letterOf(u"&File"_s), int(Qt::Key_F));
    QCOMPARE(MenuPanel::letterOf(u"R&&D &x"_s), int(Qt::Key_X));
    QCOMPARE(MenuPanel::letterOf(u"File"_s), 0);
    qt_set_sequence_auto_mnemonic(false);
    QCOMPARE(MenuPanel::letterOf(u"&File"_s), 0);
}

void tst_MenuPanel::paddings()
{
    // the width of a density: 4 for each of its steps
    QCOMPARE(MenuPanel::padding(0, 1), 12.0);
    QCOMPARE(MenuPanel::padding(-8, 1), 8.0);
    QCOMPARE(MenuPanel::padding(-2, 1), 10.0);
    QCOMPARE(MenuPanel::padding(8, 1), 20.0); // ButtonStyleButton adds it
    QCOMPARE(MenuPanel::padding(0, 1.5), 10.0);
    QCOMPARE(MenuPanel::padding(0, 2), 8.0);
    QCOMPARE(MenuPanel::padding(0, 3), 8.0);
    QCOMPARE(MenuPanel::spacing(0), 12.0);
    QCOMPARE(MenuPanel::spacing(-8), 8.0);
    QCOMPARE(MenuPanel::spacing(-16), 4.0);
    QCOMPARE(MenuPanel::spacing(8), 16.0);
}

// a standard key's sequence is the platform's
QTEST_MAIN(tst_MenuPanel)
#include "tst_menupanel.moc"
