// SPDX-License-Identifier: BSD-3-Clause
#include "datepicker/calendarformat.h"

#include <QtTest/QTest>
#include <QtCore/QRegularExpression>

#include <algorithm>

using namespace Qt::StringLiterals;

using Material3::CalendarFormat;

static int day(int year, int month, int number)
{
    return int(QDate(year, month, number).toJulianDay());
}

// The texts of a date in the date pickers (calendarformat.h): formatCompactDate(), dateHelpText,
// parseCompactDate() and formatMediumDate() (material_localizations.dart:863-882, 904-935, 947) in
// the order, the signs and the digits of a locale.
class tst_CalendarFormat : public QObject
{
    Q_OBJECT

private slots:
    // The short formats are those of Qt 6.11.3
    void compact_data()
    {
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("hint");
        // The original's own texts (:863-869, 947)
        QTest::newRow("en_US") << u"en_US"_s << u"01/05/2026"_s << u"mm/dd/yyyy"_s;
        QTest::newRow("en_GB") << u"en_GB"_s << u"05/01/2026"_s << u"dd/mm/yyyy"_s;
        QTest::newRow("de_DE") << u"de_DE"_s << u"05.01.2026"_s << u"dd.mm.yyyy"_s;
        QTest::newRow("fr_CA") << u"fr_CA"_s << u"2026-01-05"_s << u"yyyy-mm-dd"_s;
        QTest::newRow("ja_JP") << u"ja_JP"_s << u"2026/01/05"_s << u"yyyy/mm/dd"_s;
        QTest::newRow("ko_KR") << u"ko_KR"_s << u"2026. 01. 05."_s << u"yyyy. mm. dd."_s;
        QTest::newRow("hu_HU") << u"hu_HU"_s << u"2026. 01. 05."_s << u"yyyy. mm. dd."_s;
        QTest::newRow("bg_BG") << u"bg_BG"_s << u"05.01.2026\u202fг."_s << u"dd.mm.yyyy\u202fг."_s;
        QTest::newRow("nl_NL") << u"nl_NL"_s << u"05-01-2026"_s << u"dd-mm-yyyy"_s;
        QTest::newRow("th_TH") << u"th_TH"_s << u"05/01/2026"_s << u"dd/mm/yyyy"_s;
        QTest::newRow("ar_EG") << u"ar_EG"_s
                               << u"\u0660\u0665\u200f/\u0660\u0661\u200f/"
                                  "\u0662\u0660\u0662\u0666"_s
                               << u"dd\u200f/mm\u200f/yyyy"_s;
        QTest::newRow("fa_IR") << u"fa_IR"_s
                               << u"\u06f2\u06f0\u06f2\u06f6/\u06f0\u06f1/\u06f0\u06f5"_s
                               << u"yyyy/mm/dd"_s;
        QTest::newRow("mr_IN") << u"mr_IN"_s
                               << u"\u0966\u096b/\u0966\u0967/\u0968\u0966\u0968\u096c"_s
                               << u"dd/mm/yyyy"_s;
        QTest::newRow("C") << u"C"_s << u"05 01 2026"_s << u"dd mm yyyy"_s;
    }

    void compact()
    {
        QFETCH(const QString, locale);
        const QLocale of(locale);
        QTEST(CalendarFormat::compactText(day(2026, 1, 5), of), "text");
        QTEST(CalendarFormat::compactHint(of), "hint");
    }

    void compactOfOtherDays()
    {
        const QLocale us(u"en_US"_s);
        QCOMPARE(CalendarFormat::compactText(0, us), QString());
        QCOMPARE(CalendarFormat::compactText(day(1, 2, 3), us), u"02/03/0001"_s);
        QCOMPARE(CalendarFormat::compactText(day(9999, 12, 31), us), u"12/31/9999"_s);
    }

    // The three numbers are there once each in every locale of Qt, and what is written is read
    // back, on a day whose number is no month and in a year of one digit too
    void everyLocale()
    {
        const QList<QLocale> all = QLocale::matchingLocales(
                QLocale::AnyLanguage, QLocale::AnyScript, QLocale::AnyTerritory);
        QVERIFY(all.size() > 500);
        for (const QLocale &locale : all) {
            const QString hint = CalendarFormat::compactHint(locale);
            for (const QString &field : { u"dd"_s, u"mm"_s, u"yyyy"_s })
                QVERIFY2(hint.contains(field), qPrintable(locale.name() + u' ' + hint));
            const QString format = locale.dateFormat(QLocale::ShortFormat);
            QVERIFY2(!format.contains(u"MMM"_s), qPrintable(locale.name() + u' ' + format));
            for (const int value : { day(2026, 1, 5), day(1998, 11, 30), day(7, 2, 28) }) {
                const QString text = CalendarFormat::compactText(value, locale);
                QVERIFY2(CalendarFormat::readCompact(text, locale) == value,
                         qPrintable(locale.name() + u' ' + text));
            }
            const QString medium = CalendarFormat::mediumText(day(2026, 1, 5), locale);
            QVERIFY2(!medium.contains(locale.toString(QDate(2026, 1, 5), u"yyyy")),
                     qPrintable(locale.name() + u' ' + medium));
            QVERIFY2(medium.contains(locale.toString(QDate(2026, 1, 5), u"d")),
                     qPrintable(locale.name() + u' ' + medium));
            QVERIFY2(medium == medium.trimmed(),
                     qPrintable(locale.name() + u" '" + medium + u'\''));
        }
    }

    void read_data()
    {
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("expected");
        const auto row = [](const char *name, const QString &locale, const QString &text,
                            int expected) {
            QTest::newRow(name) << locale << text << expected;
        };
        const QString us = u"en_US"_s;
        const int fifth = day(2026, 1, 5);
        row("as written", us, u"01/05/2026"_s, fifth);
        row("fewer digits", us, u"1/5/2026"_s, fifth);
        // int.tryParse() of Dart leaves spaces around a number out
        row("spaces", us, u"  1 / 5 / 2026 "_s, fifth);
        row("more zeros", us, u"001/005/02026"_s, fifth);
        row("two digits of a year", us, u"1/5/26"_s, day(26, 1, 5));
        row("a leap day", us, u"2/29/2024"_s, day(2024, 2, 29));
        row("no leap day", us, u"2/29/2023"_s, 0);
        row("no day", us, u"1/32/2026"_s, 0);
        row("day 0", us, u"1/0/2026"_s, 0);
        row("month 0", us, u"0/5/2026"_s, 0);
        row("month 13", us, u"13/5/2026"_s, 0);
        row("year 0", us, u"1/5/0"_s, 0);
        row("empty", us, QString(), 0);
        row("a space", us, u" "_s, 0);
        row("two numbers", us, u"1/5"_s, 0);
        row("no year", us, u"1/5/"_s, 0);
        row("four numbers", us, u"1/5/2026/1"_s, 0);
        row("a word", us, u"today"_s, 0);
        row("a letter behind", us, u"1/5/2026x"_s, 0);
        row("a space in a number", us, u"1 2/5/2026"_s, 0);
        row("minus", us, u"-1/5/2026"_s, 0);
        row("another sign", us, u"1.5.2026"_s, 0);
        row("no sign", us, u"01052026"_s, 0);
        row("too long", us, u"1/5/99999999999999999999"_s, 0);
        row("Arabic digits elsewhere", us, u"\u0661/\u0665/\u0662\u0660\u0662\u0666"_s, 0);
        row("de", u"de_DE"_s, u"5.1.2026"_s, fifth);
        row("de, the order", u"de_DE"_s, u"13.1.2026"_s, day(2026, 1, 13));
        row("de, the other sign", u"de_DE"_s, u"5/1/2026"_s, 0);
        row("hu, plain", u"hu_HU"_s, u"2026.1.5"_s, fifth);
        row("hu, a point too many", u"hu_HU"_s, u"2026.1.5.."_s, 0);
        row("bg, without the word", u"bg_BG"_s, u"5.1.2026"_s, fifth);
        row("ar", u"ar_EG"_s, u"\u0665/\u0661/\u0662\u0660\u0662\u0666"_s, fifth);
        row("ar, 0 to 9", u"ar_EG"_s, u"5/1/2026"_s, fifth);
        row("ar, both", u"ar_EG"_s, u"5/\u0661/2026"_s, fifth);
        row("ar, with its marks", u"ar_EG"_s, u"5\u200f/1\u200f/2026"_s, fifth);
        row("fa", u"fa_IR"_s, u"\u06f2\u06f0\u06f2\u06f6/\u06f1/\u06f5"_s, fifth);
        // the digits of another Arabic writing are not those of the locale
        row("fa, others", u"fa_IR"_s, u"\u0662\u0660\u0662\u0666/\u0661/\u0665"_s, 0);
        row("C", u"C"_s, u"5 1 2026"_s, fifth);
        row("C, no space", u"C"_s, u"512026"_s, 0);
    }

    void read()
    {
        QFETCH(const QString, locale);
        QFETCH(const QString, text);
        QTEST(CalendarFormat::readCompact(text, QLocale(locale)), "expected");
    }

    // The order is that of the original's patterns MMMEd (flutter_localizations:
    // generated_date_localizations.dart), but for the brackets of ja and ko
    void medium_data()
    {
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QString>("format");
        // material_localizations.dart:878-882
        QTest::newRow("en_US") << u"en_US"_s << u"ddd, MMM d"_s;
        QTest::newRow("de_DE") << u"de_DE"_s << u"ddd, d. MMM"_s;
        QTest::newRow("ja_JP") << u"ja_JP"_s << u"M月d日ddd"_s;
        QTest::newRow("ko_KR") << u"ko_KR"_s << u"MMM d일 ddd"_s;
        QTest::newRow("hu_HU") << u"hu_HU"_s << u"MMM d., ddd"_s;
        QTest::newRow("bg_BG") << u"bg_BG"_s << u"ddd, d MMM"_s;
        QTest::newRow("ar_EG") << u"ar_EG"_s << u"ddd، d MMM"_s;
        QTest::newRow("es_ES") << u"es_ES"_s << u"ddd, d 'de' MMM"_s;
        // The year at the beginning, with a word of its own
        QTest::newRow("lt_LT") << u"lt_LT"_s << u"MMM d 'd'., ddd"_s;
        // in the middle: words behind it, two signs of which one stays, spaces alone, a word before
        QTest::newRow("lv_LV") << u"lv_LV"_s << u"ddd, d. MMM"_s;
        QTest::newRow("tt_RU") << u"tt_RU"_s << u"d MMM, ddd"_s;
        QTest::newRow("prg") << u"prg"_s << u"ddd, d. MMM"_s;
        QTest::newRow("az_AZ") << u"az_AZ"_s << u"d MMM, ddd"_s;
        QTest::newRow("tr_TR") << u"tr_TR"_s << u"d MMM ddd"_s;
        // at the end, behind it
        QTest::newRow("uk_UA") << u"uk_UA"_s << u"ddd, d MMM"_s;
    }

    void medium()
    {
        QFETCH(const QString, locale);
        QFETCH(const QString, format);
        const QLocale of(locale);
        QCOMPARE(CalendarFormat::mediumText(day(2026, 1, 5), of),
                 of.toString(QDate(2026, 1, 5), format));
        QCOMPARE(CalendarFormat::mediumText(0, of), QString());
    }

    // No word that stands beside the year in the format is left, in any locale of Qt, and every
    // other one is. The texts of the day and the month are taken out of the result first, since a
    // name may have such a word in it.
    void mediumOfEveryLocale()
    {
        static const QRegularExpression piece(u"'[^']*'|d+|M+|y+|[^dMy']+"_s);
        const auto wordsOf = [](const QString &text) {
            QString words;
            for (const char32_t sign : text.toUcs4()) {
                if (QChar::isLetterOrNumber(sign) || QChar::isMark(sign))
                    words += QString::fromUcs4(&sign, 1);
            }
            return words;
        };
        const QDate date(2026, 1, 5);
        QStringList wrong;
        int withWords = 0;
        const QList<QLocale> all = QLocale::matchingLocales(
                QLocale::AnyLanguage, QLocale::AnyScript, QLocale::AnyTerritory);
        for (const QLocale &locale : all) {
            const QString format = locale.dateFormat(QLocale::LongFormat);
            // the fields, and the text before each and behind the last one
            QStringList fields;
            QStringList texts { QString() };
            for (auto found = piece.globalMatch(format); found.hasNext();) {
                QString one = found.next().captured();
                if (one.startsWith(u'd') || one.startsWith(u'M') || one.startsWith(u'y')) {
                    fields += one;
                    texts += QString();
                } else {
                    texts.last() += one.remove(u'\'');
                }
            }
            const qsizetype year = std::find_if(fields.cbegin(), fields.cend(),
                                                [](const QString &field) {
                                                    return field.startsWith(u'y');
                                                }) - fields.cbegin();
            QVERIFY2(year < fields.size(), qPrintable(locale.name() + u' ' + format));
            withWords += !wordsOf(texts.at(year) + texts.at(year + 1)).isEmpty();
            QString expected;
            for (qsizetype i = 0; i < texts.size(); ++i) {
                if (i != year && i != year + 1)
                    expected += wordsOf(texts.at(i));
            }
            const QString medium = CalendarFormat::mediumText(int(date.toJulianDay()), locale);
            // the fields in their order: in Japanese the sign of Monday is that of a month too
            QString left;
            qsizetype behind = 0;
            bool named = true;
            for (const QString &field : std::as_const(fields)) {
                if (field.startsWith(u'y'))
                    continue;
                const QString value = locale.toString(date, field.left(3));
                const qsizetype at = medium.indexOf(value, behind);
                if (at < 0) {
                    named = false;
                    break;
                }
                left += medium.sliced(behind, at - behind);
                behind = at + value.size();
            }
            left += medium.sliced(behind);
            static const QRegularExpression twice(u"  |[,\u060c]\\s*[,\u060c]|^[\\s,]|[\\s,]$"_s);
            if (!named || wordsOf(left) != expected || medium.contains(twice))
                wrong += locale.name() + u" \""_s + format + u"\" \""_s + medium + u'"';
        }
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(u'\n')));
        // the test sees such words at all
        QVERIFY(withWords > 20);
    }

    void theOriginalsMedium()
    {
        QCOMPARE(CalendarFormat::mediumText(day(2026, 1, 5), QLocale(u"en_US"_s)), u"Mon, Jan 5"_s);
    }

    void dayOf()
    {
        QCOMPARE(CalendarFormat::dayOf({}), 0);
        QCOMPARE(CalendarFormat::dayOf(QDateTime(QDate(2026, 1, 5), QTime(23, 59))),
                 day(2026, 1, 5));
    }
};

QTEST_GUILESS_MAIN(tst_CalendarFormat)
#include "tst_calendarformat.moc"
