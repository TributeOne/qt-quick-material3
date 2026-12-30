// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its AnimatedIcon paints at a progress
// (animated_icons/animated_icons.dart, _AnimatedIconPainter, _PathFrames and _interpolate).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of animated_icons/animated_icons.dart.

#pragma once

#include "polygon/cubicbezier.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QStringList>

namespace Material3 {

struct AnimatedIconData;
struct AnimatedIconPath;

// An animated icon at a moment as numbers: functions of their arguments
namespace AnimatedIconMotion {

// The progress as it is drawn, kept within 0 and 1 (:168; clampDouble, flutter 3.47.9:
// engine/src/flutter/lib/ui/math.dart:13)
double clamped(double progress);

// The opacity of a path at a progress within 0 and 1 (:203)
double opacity(const AnimatedIconPath &path, double progress);

// The contours of a path at a progress within 0 and 1, in the units of the data
// (:207-210, 229-284): the curves of each, whose first begins where the contour does
QList<QList<CubicBezier>> contours(const AnimatedIconPath &path, double progress);

// The same as a path of SVG in a square of a side: scaled (:166), and turned by half a turn
// when it is mirrored (:162-165). Empty for a side that is not above 0. A curve whose control
// points are its ends is written as the line it is: Qt's renderer for curves
// (Shape.CurveRenderer) smooths the edge of a line, but leaves some of such curves cut hard
// along the pixels (Qt 6.11.3), and most of the data's curves are such.
QString svgPath(const AnimatedIconData &icon, const AnimatedIconPath &path, double progress,
                double side, bool mirrored);

} // namespace AnimatedIconMotion

// The inside of AnimatedIcon, and nothing an app uses: the item's QML file gives it the icon,
// the progress, the size and the direction, and draws the paths, one over the other. It may
// change with the item at any time.
class AnimatedIconFrame : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(int icon READ icon WRITE setIcon NOTIFY iconChanged FINAL)
    Q_PROPERTY(qreal progress READ progress WRITE setProgress NOTIFY progressChanged FINAL)
    Q_PROPERTY(qreal size READ size WRITE setSize NOTIFY sizeChanged FINAL)
    Q_PROPERTY(bool rightToLeft READ isRightToLeft WRITE setRightToLeft
               NOTIFY rightToLeftChanged FINAL)
    Q_PROPERTY(bool rounded READ isRounded WRITE setRounded NOTIFY roundedChanged FINAL)
    Q_PROPERTY(QStringList paths READ paths NOTIFY pathsChanged FINAL)
    Q_PROPERTY(QList<qreal> opacities READ opacities NOTIFY opacitiesChanged FINAL)
    QML_ELEMENT

public:
    explicit AnimatedIconFrame(QObject *parent = nullptr);

    // A value of AnimatedIcons.Icon. Another number is no icon, with a warning when it is
    // set.
    int icon() const { return m_icon; }
    void setIcon(int icon);
    // As it was set; clamped where it is drawn
    qreal progress() const { return m_progress; }
    void setProgress(qreal progress);
    qreal size() const { return m_size; }
    void setSize(qreal size);
    // The text direction, which mirrors an icon that has matchTextDirection (:127)
    bool isRightToLeft() const { return m_rightToLeft; }
    void setRightToLeft(bool rightToLeft);

    // Whether the corners are round, as those of Theme.MaterialSymbolsRounded: an icon of the
    // source has other paths then (playpause.h)
    bool isRounded() const { return m_rounded; }
    void setRounded(bool rounded);

    // The paths of the icon as paths of SVG, the first at the bottom, and the opacity of
    // each. One that has the opacity 0 is empty: it is not seen, and is not made. A list that
    // comes out as it was changes nothing and tells nobody.
    QStringList paths() const { return m_paths; }
    QList<qreal> opacities() const { return m_opacities; }

    // Declared in QML, it makes nothing until all its properties are set
    void classBegin() override;
    void componentComplete() override;

signals:
    void iconChanged();
    void progressChanged();
    void sizeChanged();
    void rightToLeftChanged();
    void roundedChanged();
    void pathsChanged();
    void opacitiesChanged();

protected:
    // The data of the icon, null for a number that is none; a test gives data of its own
    virtual const AnimatedIconData *data() const;

private:
    void update();

    int m_icon = 0;
    qreal m_progress = 0.0;
    qreal m_size = 0.0;
    bool m_rightToLeft = false;
    bool m_rounded = false;
    bool m_complete = true;
    QStringList m_paths;
    QList<qreal> m_opacities;
};

} // namespace Material3
