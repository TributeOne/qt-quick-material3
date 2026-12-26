// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its LoadingIndicator paints as functions of its
// value and of time, from its _LoadingIndicatorState and its _LoadingIndicatorPainter
// (loading_indicator.dart). That file is itself a port of the loading indicator of
// Material's library for Jetpack Compose (LoadingIndicator.kt, The Android Open Source
// Project, Apache License 2.0), as it says.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of loading_indicator.dart.

#pragma once

#include "polygon/morph.h"
#include "polygon/roundedpolygon.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QString>

namespace Material3 {

// The loading indicator as numbers: which shapes it morphs between, how far a morph is and
// how far the shape is turned, for a value or at a moment of the indeterminate animation,
// and the outline that makes. Functions of their arguments alone.
namespace LoadingMotion {

// How long a morph from one shape to the next takes, in milliseconds (_kMorphInterval, :33)
inline constexpr int morphInterval = 650;
// How long one turn of the steady rotation takes, which is there besides the quarter turn
// of each morph (_kGlobalRotationDuration, :37)
inline constexpr int globalRotationDuration = 4666;
// The spring of a morph (_kMorphSpring, :46-52): the mass 1, the stiffness 200 and the
// damping ratio 0.6, from 0 to 1 at rest, at its end once it is done. It goes beyond 1 and
// comes back, and it runs for the whole interval.
inline constexpr double morphSpringMass = 1.0;
inline constexpr double morphSpringStiffness = 200.0;
inline constexpr double morphSpringDampingRatio = 0.6;
// How far the spring is, time in seconds since a morph began
double morphSpring(double seconds);

// The size of the active indicator, the shape, by the shorter side of the indicator
// (activeIndicatorScale, generated/loading_indicator_defaults_m3e.g.dart:24)
inline constexpr double activeIndicatorScale = 38.0 / 48.0;

// The shapes an indeterminate indicator morphs between unless it is given others
// (:244-254): the soft burst, the cookie of nine sides, the pentagon, the pill, the sunny,
// the cookie of four sides and the oval
QList<RoundedPolygon> indeterminatePolygons();
// The same of a determinate one, from its value 0 to 1 (:262-270): the circle, turned by
// half the angle between two of its vertices, and the soft burst
QList<RoundedPolygon> determinatePolygons();
// A shape turned around the center of its bounds, the angle in radians (_rotate, :273-283)
RoundedPolygon rotated(const RoundedPolygon &polygon, double angle);

// The morphs between each of the shapes, normalized, and the next one; with loops also from
// the last back to the first, as an indeterminate indicator has it (_buildMorphs, :461-469)
QList<Morph> buildMorphs(const QList<RoundedPolygon> &polygons, bool loops);
// By how much the shapes are scaled so that each stays inside the indicator however it is
// turned (_calculateScaleFactor, :477-498)
double calculateScaleFactor(const QList<RoundedPolygon> &polygons);

// The morphs and the scale of the default shapes, made when they are first asked for and
// shared (:374-394). The scale is one for both rows of shapes, so that an indicator does
// not change its size where it becomes indeterminate.
QList<Morph> defaultIndeterminateMorphs();
QList<Morph> defaultDeterminateMorphs();
double defaultScaleFactor();

// The shape and the turn of an indicator at a moment (_LoadingIndicatorPose, :309): which
// morph, how far it is, and the rotation in radians, clockwise
struct Pose
{
    int morphIndex = 0;
    double morphProgress = 0.0;
    double rotation = 0.0;
};

// Half a turn against the clock over the whole range (_determinateRotation, :313)
double determinateRotation(double value);
// A determinate indicator of morphCount morphs at a value of 0..1, which gives each morph
// the same share of it (_determinatePose, :317-326)
Pose determinatePose(double value, int morphCount);
// An indeterminate one, the microseconds since its animation began at startRotation
// (_indeterminatePose, :330-347)
Pose indeterminatePose(qint64 elapsedMicroseconds, int morphCount, double startRotation);

// What the painter draws (:582-602): the outline of a morph at a progress, where the
// center of its bounds is, which goes to the middle of the indicator, and the bounds
// themselves. The bounds are those of the source's Path, which keeps its points in single
// precision and takes the control points in (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting/path.cc:315-323).
struct Outline
{
    QList<CubicBezier> cubics;
    ShapeBounds bounds;
    QPointF center;
};
Outline outline(const Morph &morph, double progress);

} // namespace LoadingMotion

// The inside of LoadingIndicator, and nothing an app uses: the indicator's QML file gives it
// the position, the shapes, its size and a clock, and draws the path, turned by the
// rotation. It may change with the indicator at any time.
//
// The path is one of SVG, in the box of the active indicator: a square of indicatorExtent,
// 38 of the indicator's 48, in whose middle the center of the outline's bounds lies
// (:587-600). The rotation, in degrees and clockwise, is around that middle.
//
// Time comes in through the property clock, in milliseconds, which an animation of the QML
// file writes while the indicator is indeterminate and visible. There is no other
// clock. The animation begins at 0 whenever it starts; the indicator's own time, elapsed(),
// goes on from where it was, so an indicator that was hidden does not jump. It begins again
// where the source's does: when the indicator becomes indeterminate and when its shapes
// change (:408-418).
class LoadingIndicatorMotion : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool indeterminate READ isIndeterminate WRITE setIndeterminate
               NOTIFY indeterminateChanged FINAL)
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(QList<int> polygons READ polygons WRITE setPolygons NOTIFY polygonsChanged FINAL)
    Q_PROPERTY(qreal extent READ extent WRITE setExtent NOTIFY extentChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(int cycle READ cycle CONSTANT FINAL)
    Q_PROPERTY(qreal indicatorExtent READ indicatorExtent NOTIFY extentChanged FINAL)
    Q_PROPERTY(qreal rotation READ rotation NOTIFY rotationChanged FINAL)
    Q_PROPERTY(QString path READ path NOTIFY pathChanged FINAL)
    QML_ELEMENT

public:
    explicit LoadingIndicatorMotion(QObject *parent = nullptr);

    bool isIndeterminate() const { return m_indeterminate; }
    void setIndeterminate(bool indeterminate);
    // The value of a determinate indicator, clamped to 0..1 (:285)
    qreal position() const { return m_position; }
    void setPosition(qreal position);
    // The shapes to morph between, as values of MaterialShapes.Shape; none are the source's
    // defaults (:431-434). Fewer than two, or a number that is no shape, are the defaults
    // too, with a warning.
    QList<int> polygons() const { return m_polygons; }
    void setPolygons(const QList<int> &polygons);
    // The shorter side of the indicator (:587)
    qreal extent() const { return m_extent; }
    void setExtent(qreal extent);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);
    // How long the animation of the clock is, in milliseconds. Not a period of the
    // indicator: the clock only has to go on, and may begin again at any time.
    int cycle() const { return clockCycle; }

    qreal indicatorExtent() const;
    qreal rotation() const;
    QString path() const { return m_path; }

    // The microseconds since the indeterminate animation began (:356)
    qint64 elapsed() const { return m_elapsedUs; }

    // Declared in QML, it draws nothing until all its properties are set: the path is
    // written once, not once for each of them
    void classBegin() override;
    void componentComplete() override;

    static constexpr int clockCycle = 1000000000;

signals:
    // Each input reports a change of its own value, also when what is drawn stays the same
    // (a position while indeterminate, or beyond 1). rotationChanged and pathChanged report
    // what is drawn.
    void indeterminateChanged();
    void positionChanged();
    void polygonsChanged();
    void extentChanged();
    void clockChanged();
    void rotationChanged();
    void pathChanged();

private:
    double value() const;
    int morphCount() const;
    LoadingMotion::Pose pose() const;
    // What didUpdateWidget does when the kind or the shapes change (:408-418)
    void beginAgain(bool wasIndeterminate, int oldMorphCount);
    void update();

    bool m_indeterminate = false;
    qreal m_position = 0.0;
    QList<int> m_polygons;
    // the shapes of m_polygons when they can be used, none for the defaults
    QList<RoundedPolygon> m_shapes;
    qreal m_extent = 0.0;
    qreal m_clock = 0.0;
    qint64 m_clockUs = 0;
    qint64 m_elapsedUs = 0;
    // the rotation the indeterminate animation begins at, in radians
    // (_indeterminateStartRotation, :360)
    double m_startRotation = 0.0;
    // of shapes of its own; the default ones are shared (:383-394)
    QList<Morph> m_morphs;
    bool m_morphsAreIndeterminate = false;
    double m_scaleFactor = 1.0;
    double m_rotation = 0.0;
    QString m_path;
    bool m_complete = true;
};

} // namespace Material3
