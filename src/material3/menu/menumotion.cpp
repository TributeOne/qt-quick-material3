// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0) and the Flutter
// framework, see menumotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "menumotion.h"

#include <QtGui/QTextLayout>
#include <QtGui/QTextOption>

#include <QtCore/QtGlobal>

#include <cmath>

namespace Material3 {

MenuMotion::MenuMotion(QObject *parent) : QObject(parent) { }

namespace {

// The framework's Interval with the curve Curves.linear: the share of the way from begin to
// end the time t has gone, 0 before and 1 after (flutter: animation/curves.dart:176-187)
qreal interval(qreal t, qreal begin, qreal end)
{
    if (end <= begin)
        return t < begin ? 0.0 : 1.0;
    return qBound(0.0, (t - begin) / (end - begin), 1.0);
}

// 1.0 for the width and 0.5 for the last entry's fade (popup_menu.dart:719-721)
qreal unitOf(int entries)
{
    return 1.0 / (qMax(entries, 0) + 1.5);
}

} // namespace

qreal MenuMotion::time(qreal progress, bool reverseCurve)
{
    // popup_menu.dart:996-1001
    return reverseCurve ? interval(progress, 0.0, closeIntervalEnd)
                        : interval(progress, 0.0, 1.0);
}

qreal MenuMotion::surfaceOpacity(qreal time)
{
    return interval(time, 0.0, 1.0 / 3.0); // popup_menu.dart:768
}

qreal MenuMotion::widthFactor(qreal time, int entries)
{
    return interval(time, 0.0, unitOf(entries)); // popup_menu.dart:769
}

qreal MenuMotion::heightFactor(qreal time, int entries)
{
    if (entries <= 0)
        return 1.0;
    return interval(time, 0.0, unitOf(entries) * entries); // popup_menu.dart:770
}

qreal MenuMotion::entryOpacity(qreal time, int index, int entries)
{
    if (index < 0 || index >= entries)
        return 1.0;
    // popup_menu.dart:722-725
    const qreal unit = unitOf(entries);
    const qreal start = (index + 1) * unit;
    const qreal end = qBound(0.0, start + 1.5 * unit, 1.0);
    return interval(time, start, end);
}

qreal MenuMotion::width(qreal entryWidth)
{
    // flutter: rendering/proxy_box.dart:664-670
    const qreal stepped = std::ceil(qMax(entryWidth, 0.0) / widthStep) * widthStep;
    return qBound(minWidth, stepped, maxWidth); // popup_menu.dart:772-775
}

// As Qt's Text does it (Qt 6.11.3: qquicktext.cpp, setupTextLayout()): the widest line, each
// laid out without a limit, by the font's own metrics
qreal MenuMotion::textWidth(const QString &text, const QFont &font)
{
    if (text.isEmpty())
        return 0.0;
    QString lines = text;
    lines.replace(QLatin1Char('\n'), QChar::LineSeparator);
    QTextLayout layout(lines, font);
    QTextOption option;
    option.setUseDesignMetrics(true);
    option.setWrapMode(QTextOption::ManualWrap);
    layout.setTextOption(option);
    qreal width = 0.0;
    layout.beginLayout();
    for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
        line.setLineWidth(1.0e6);
        width = qMax(width, line.naturalTextWidth());
    }
    layout.endLayout();
    return width;
}

} // namespace Material3
