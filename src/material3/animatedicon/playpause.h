// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtGui/QPainterPath>
#include <QtCore/QList>
#include <QtCore/QString>

namespace Material3 {

// The forms of the play and pause sign that the source does not have (decision 0038): with
// round corners, for Theme.MaterialSymbolsRounded, whose glyphs play_arrow and pause, filled,
// are its two ends; and as a morph, in which the halves of the triangle left and right of a
// line become the two bars without turning. Functions of the progress, kept within 0 and 1 by
// the caller: 0 is play, 1 is pause.
namespace PlayPause {

// The side of the square that the forms are given in, the source's
constexpr double side = 48.0;

// The source's motion, its corners round
QList<QPainterPath> roundedTurn(double progress);
QList<QPainterPath> morph(double progress);
QList<QPainterPath> roundedMorph(double progress);

// A form as a path of SVG in a square of another side; empty for one that is not above 0
QString svgPath(const QPainterPath &form, double inSide);

} // namespace PlayPause

} // namespace Material3
