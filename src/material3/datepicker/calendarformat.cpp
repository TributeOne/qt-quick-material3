// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see calendarformat.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "calendarformat.h"
#include "calendardays.h"

#include <QtCore/QStringList>

#include <algorithm>
#include <array>
#include <optional>

namespace Material3 {

namespace {

// A format of Qt (doc.qt.io/qt-6/qdate.html#toString-2) in its pieces
struct Piece
{
    // d, M or y, or 0 for a text that stands as it is
    char16_t field = 0;
    int length = 0;
    QString text;
};

QList<Piece> piecesOf(const QString &format)
{
    QList<Piece> pieces;
    const auto literal = [&](QChar sign) {
        if (pieces.isEmpty() || pieces.last().field)
            pieces.append(Piece());
        pieces.last().text += sign;
    };
    bool quoted = false;
    for (qsizetype i = 0; i < format.size(); ++i) {
        const QChar sign = format.at(i);
        if (sign == u'\'') {
            // two of them are the sign itself
            if (i + 1 < format.size() && format.at(i + 1) == u'\'') {
                literal(sign);
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (!quoted && (sign == u'd' || sign == u'M' || sign == u'y')) {
            const qsizetype start = i;
            while (i + 1 < format.size() && format.at(i + 1) == sign)
                ++i;
            pieces.append(Piece { sign.unicode(), int(i - start + 1), {} });
        } else {
            literal(sign);
        }
    }
    return pieces;
}

// The pieces of the compact form. The short format of every locale of Qt 6.11.3 names the three
// numbers once each (tst_calendarformat.cpp asks all of them); one that did not would be written
// as ISO 8601 has it.
QList<Piece> compactPieces(const QLocale &locale)
{
    const QList<Piece> pieces = piecesOf(locale.dateFormat(QLocale::ShortFormat));
    const auto once = [&](char16_t field) {
        return std::count_if(pieces.begin(), pieces.end(), [field](const Piece &piece) {
                   return piece.field == field;
               }) == 1;
    };
    return once(u'd') && once(u'M') && once(u'y') ? pieces
                                                 : piecesOf(QStringLiteral("yyyy-MM-dd"));
}

int widthOf(char16_t field)
{
    return field == u'y' ? 4 : 2;
}

// As the locale writes its digits, filled up with its zero
QString numberText(int number, int width, const QLocale &locale)
{
    QLocale plain = locale;
    plain.setNumberOptions(QLocale::OmitGroupSeparator);
    const QString text = plain.toString(number);
    const int digits = int(QString::number(number).size());
    return plain.toString(0).repeated(std::max(0, width - digits)) + text;
}

// Of the writing direction
bool isMark(char32_t sign)
{
    return sign == 0x061C || sign == 0x200E || sign == 0x200F
            || (sign >= 0x202A && sign <= 0x202E) || (sign >= 0x2066 && sign <= 0x2069);
}

// What is written, sign by sign, without the marks
class Reader
{
public:
    Reader(const QString &text, const QLocale &locale)
    {
        for (const char32_t sign : text.toUcs4()) {
            if (!isMark(sign))
                m_signs.append(sign);
        }
        for (int digit = 0; digit < 10; ++digit)
            m_digits[size_t(digit)] = locale.toString(digit).toUcs4().value(0);
    }

    bool atEnd() const { return m_at == m_signs.size(); }

    bool skipSpaces()
    {
        const qsizetype start = m_at;
        while (!atEnd() && QChar::isSpace(m_signs.at(m_at)))
            ++m_at;
        return m_at > start;
    }

    std::optional<int> number()
    {
        int value = 0;
        int count = 0;
        for (; !atEnd(); ++m_at, ++count) {
            const int digit = digitOf(m_signs.at(m_at));
            if (digit < 0)
                break;
            // more than any year has
            if (count == 6)
                return {};
            value = value * 10 + digit;
        }
        return count ? std::optional(value) : std::nullopt;
    }

    // The signs of a text between the numbers, whose spaces and marks do not count
    bool take(const QString &text)
    {
        const qsizetype start = m_at;
        for (const char32_t sign : text.toUcs4()) {
            if (isMark(sign) || QChar::isSpace(sign))
                continue;
            skipSpaces();
            if (atEnd() || m_signs.at(m_at) != sign) {
                m_at = start;
                return false;
            }
            ++m_at;
        }
        return true;
    }

private:
    int digitOf(char32_t sign) const
    {
        if (sign >= U'0' && sign <= U'9')
            return int(sign - U'0');
        const auto found = std::find(m_digits.begin(), m_digits.end(), sign);
        return found == m_digits.end() ? -1 : int(found - m_digits.begin());
    }

    QList<char32_t> m_signs;
    std::array<char32_t, 10> m_digits = {};
    qsizetype m_at = 0;
};

bool hasSigns(const QString &text)
{
    return std::any_of(text.begin(), text.end(), [](QChar sign) {
        return !sign.isSpace() && !isMark(sign.unicode());
    });
}

// Of a word, with the signs over and under its letters
bool isOfAWord(char32_t sign)
{
    return QChar::isLetterOrNumber(sign) || QChar::isMark(sign);
}

// What stands between the two sides of a year that goes, given what is before and after it. The
// words beside it are its own, "gada" in Latvian and "ел" in Tatar, with a point behind the year or
// behind them. Of the signs that are left one side is enough: the one that has more than a space.
QString withoutTheYear(const QString &before, const QString &after)
{
    const QList<uint> first = before.toUcs4();
    const auto word = std::find_if(first.begin(), first.end(), isOfAWord);
    const QString left = QString::fromUcs4(
            reinterpret_cast<const char32_t *>(first.data()), word - first.begin());
    const QList<uint> last = after.toUcs4();
    auto end = std::find_if(last.rbegin(), last.rend(), isOfAWord).base();
    if (end != last.end() && *end == U'.')
        ++end;
    const QString right = QString::fromUcs4(
            reinterpret_cast<const char32_t *>(last.data()) + (end - last.begin()),
            last.end() - end);
    return hasSigns(left) || !hasSigns(right) ? left : right;
}

} // namespace

QString CalendarFormat::compactText(int day, const QLocale &locale)
{
    if (!day)
        return {};
    const QDate date = QDate::fromJulianDay(day);
    QString text;
    for (const Piece &piece : compactPieces(locale)) {
        const int number = piece.field == u'd' ? date.day()
                : piece.field == u'M'          ? date.month()
                                               : date.year();
        text += piece.field ? numberText(number, widthOf(piece.field), locale) : piece.text;
    }
    return text;
}

QString CalendarFormat::compactHint(const QLocale &locale)
{
    QString text;
    for (const Piece &piece : compactPieces(locale)) {
        text += piece.field ? QString(widthOf(piece.field), QChar(piece.field).toLower())
                            : piece.text;
    }
    return text;
}

int CalendarFormat::readCompact(const QString &text, const QLocale &locale)
{
    Reader reader(text, locale);
    const QList<Piece> pieces = compactPieces(locale);
    int day = 0;
    int month = 0;
    int year = 0;
    int numbers = 0;
    for (const Piece &piece : pieces) {
        if (piece.field) {
            reader.skipSpaces();
            const std::optional<int> number = reader.number();
            if (!number)
                return 0;
            (piece.field == u'd' ? day : piece.field == u'M' ? month : year) = *number;
            ++numbers;
        } else if (numbers == 0 || numbers == 3) {
            // The point at the end of a date, or the word for the year: nobody has to write it
            reader.take(piece.text);
        } else if (!reader.take(piece.text)) {
            // where it is a space only, the next number says whether there was one
            return 0;
        }
    }
    reader.skipSpaces();
    // QDate knows a year 0 no more than parseCompactDate() does (:917)
    if (!reader.atEnd() || !QDate::isValid(year, month, day))
        return 0;
    return int(QDate(year, month, day).toJulianDay());
}

QString CalendarFormat::mediumText(int day, const QLocale &locale)
{
    if (!day)
        return {};
    QList<Piece> pieces = piecesOf(locale.dateFormat(QLocale::LongFormat));
    const auto year = std::find_if(pieces.begin(), pieces.end(), [](const Piece &piece) {
        return piece.field == u'y';
    });
    if (year != pieces.end()) {
        // At an end the year goes with all of the text beside it, and else with its words
        const qsizetype at = year - pieces.begin();
        const auto isText = [&](qsizetype i) {
            return i >= 0 && i < pieces.size() && !pieces.at(i).field;
        };
        const qsizetype from = isText(at - 1) ? at - 1 : at;
        const qsizetype to = isText(at + 1) ? at + 1 : at;
        const bool between = from > 0 && to < pieces.size() - 1;
        const QString rest = between ? withoutTheYear(from < at ? pieces.at(from).text : QString(),
                                                      to > at ? pieces.at(to).text : QString())
                                     : QString();
        pieces.remove(from, to - from + 1);
        if (!rest.isEmpty())
            pieces.insert(from, Piece { 0, 0, rest });
    }
    const QDate date = QDate::fromJulianDay(day);
    QString text;
    for (const Piece &piece : std::as_const(pieces)) {
        // Of a name the short one: ddd and MMM
        text += piece.field
                ? locale.toString(date, QString(std::min(piece.length, 3), QChar(piece.field)))
                : piece.text;
    }
    return text;
}

int CalendarFormat::dayOf(const QDateTime &date)
{
    const QDate day = CalendarDays::read(date);
    return day.isValid() ? int(day.toJulianDay()) : 0;
}

} // namespace Material3
