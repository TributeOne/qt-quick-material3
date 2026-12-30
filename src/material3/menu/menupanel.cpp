// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0), see menupanel.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "menupanel.h"

#include "theme/theme.h"

#include <QtQml/qjsvalue.h>
#include <QtQml/qqml.h>
#include <QtQml/qqmlcontext.h>
#include <QtQml/qqmlengine.h>
#include <QtGui/QKeySequence>
#include <QtCore/QStringList>

namespace Material3 {

using namespace Qt::StringLiterals;

MenuPanel::MenuPanel(QObject *parent) : QObject(parent) { }

QPointF MenuPanel::place(const QRectF &anchor, const QSizeF &menu, const QRectF &allowed,
                         const QPointF &offset, bool beside, bool mirrored)
{
    // the alignments topEnd and bottomStart (menu_defaults_m3.g.dart:15, 218)
    const bool right = beside != mirrored;
    QPointF place(right ? anchor.right() : anchor.left(), beside ? anchor.top() : anchor.bottom());
    place += QPointF(mirrored ? -offset.x() : offset.x(), offset.y());
    if (mirrored)
        place.rx() -= menu.width();
    return fit(place, anchor, menu, allowed, offset, beside);
}

QPointF MenuPanel::placeAt(const QPointF &point, const QRectF &anchor, const QSizeF &menu,
                           const QRectF &allowed, const QPointF &offset)
{
    return fit(point, anchor, menu, allowed, offset, false);
}

QPointF MenuPanel::fit(QPointF place, const QRectF &anchor, const QSizeF &menu,
                       const QRectF &allowed, const QPointF &offset, bool beside)
{
    const auto offLeft = [&](qreal x) { return x < allowed.left(); };
    const auto offRight = [&](qreal x) { return x + menu.width() > allowed.right(); };
    const auto offTop = [&](qreal y) { return y < allowed.top(); };
    const auto offBottom = [&](qreal y) { return y + menu.height() > allowed.bottom(); };

    if (menu.width() >= allowed.width()) {
        place.setX(allowed.left());
    } else if (offLeft(place.x())) {
        const qreal other = anchor.right() + offset.x();
        place.setX(beside && !offRight(other) ? other : allowed.left());
    } else if (offRight(place.x())) {
        const qreal other = anchor.left() - menu.width() - offset.x();
        place.setX(beside && !offLeft(other) ? other : allowed.right() - menu.width());
    }

    if (menu.height() >= allowed.height()) {
        place.setY(allowed.top());
    } else if (offTop(place.y())) {
        place.setY(offBottom(anchor.bottom()) ? allowed.top() : anchor.bottom());
    } else if (offBottom(place.y())) {
        const qreal above = anchor.top() - menu.height();
        if (offTop(above))
            place.setY(allowed.bottom() - menu.height());
        else
            place.setY(beside ? above : above - offset.y());
    }
    return place;
}

QString MenuPanel::shortcut(const QVariant &shortcut, int platform)
{
    if (!shortcut.isValid())
        return {};
    // as an Action reads it: the number of a standard key, a sequence, or its text
    QKeySequence keys;
    if (shortcut.metaType() == QMetaType::fromType<QKeySequence>())
        keys = shortcut.value<QKeySequence>();
    else if (shortcut.typeId() == QMetaType::Int)
        keys = QKeySequence(QKeySequence::StandardKey(shortcut.toInt()));
    else
        keys = QKeySequence::fromString(shortcut.toString());

    const bool symbols = platform == Theme::IOS || platform == Theme::MacOS;
    QStringList chords;
    for (int i = 0; i < keys.count(); ++i) {
        const QKeyCombination chord = keys[i];
        const Qt::KeyboardModifiers modifiers = chord.keyboardModifiers();
        QStringList parts;
        const auto add = [&](Qt::KeyboardModifier modifier, const QString &name) {
            if (modifiers & modifier)
                parts << name;
        };
        if (symbols) {
            // Qt calls the command key Control and the control key Meta there
            add(Qt::MetaModifier, u"\u2303"_s);
            add(Qt::AltModifier, u"\u2325"_s);
            add(Qt::ShiftModifier, u"\u21e7"_s);
            add(Qt::ControlModifier, u"\u2318"_s);
        } else {
            add(Qt::AltModifier, u"Alt"_s);
            add(Qt::ControlModifier, u"Ctrl"_s);
            add(Qt::MetaModifier, platform == Theme::Windows ? u"Win"_s : u"Meta"_s);
            add(Qt::ShiftModifier, u"Shift"_s);
        }
        switch (chord.key()) {
        case Qt::Key_Left:
            parts << u"\u2190"_s;
            break;
        case Qt::Key_Right:
            parts << u"\u2192"_s;
            break;
        case Qt::Key_Up:
            parts << u"\u2191"_s;
            break;
        case Qt::Key_Down:
            parts << u"\u2193"_s;
            break;
        case Qt::Key_Return:
            parts << u"\u21b5"_s;
            break;
        default:
            parts << QKeySequence(chord.key()).toString(QKeySequence::PortableText);
        }
        chords << parts.join(symbols ? u" "_s : u"+"_s);
    }
    return chords.join(u", "_s);
}

QString MenuPanel::plain(const QString &text)
{
    if (!text.contains(u'&'))
        return text;
    QString plain;
    plain.reserve(text.size());
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i) == u'&' && ++i == text.size())
            break;
        plain += text.at(i);
    }
    return plain;
}

int MenuPanel::letterOf(const QString &text)
{
    const QKeySequence keys = QKeySequence::mnemonic(text);
    return keys.isEmpty() ? 0 : keys[0].key();
}

void MenuPanel::letGo(QQuickItem *item)
{
    if (item)
        item->ungrabTouchPoints();
}

bool MenuPanel::isAlive(const QObject *object)
{
    const QQmlContext *context = object ? qmlContext(object) : nullptr;
    if (!context || !context->isValid())
        return false;
    // null for an object marked as deleted (Qt 6.11.3: qv4qobjectwrapper_p.h, wrap())
    return !context->engine()->toScriptValue(const_cast<QObject *>(object)).isNull();
}

void MenuPanel::keepOpen(QObject *entry, QObject *menu)
{
    if (entry && menu)
        QObject::disconnect(entry, SIGNAL(triggered()), menu, nullptr);
}

qreal MenuPanel::padding(qreal densityWidth, qreal fontSizeMultiplier)
{
    // ButtonStyleButton.scaledPadding() with a second and a third value of 8
    const qreal narrower = qMin(0.0, densityWidth);
    const qreal once = qMax(8.0, 12.0 + narrower);
    const qreal share = qBound(0.0, fontSizeMultiplier - 1.0, 1.0);
    return once + (8.0 - once) * share + qMax(0.0, densityWidth);
}

qreal MenuPanel::spacing(qreal densityWidth)
{
    // density.horizontal * 2, and a step of the density is 4 of its width
    return qMax(4.0, 12.0 + densityWidth / 2.0);
}

} // namespace Material3
