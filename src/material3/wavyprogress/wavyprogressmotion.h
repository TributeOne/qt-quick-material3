// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): what moves in
// its wavy progress indicators, from
// commonMain/androidx/compose/material3/WavyProgressIndicator.kt (Copyright 2024 The Android
// Open Source Project), commonMain/androidx/compose/material3/ProgressIndicator.kt and
// commonMain/androidx/compose/material3/tokens/MotionTokens.kt (Copyright 2022 The Android
// Open Source Project), and the nodes of
// commonMain/androidx/compose/material3/internal/LinearWavyProgressModifiers.kt and
// commonMain/androidx/compose/material3/internal/CircularWavyProgressModifiers.kt (Copyright
// 2025 The Android Open Source Project); with what a tween, keyframes, a repetition and a
// cubic easing are at a time in Compose Animation Core 1.12.0
// (commonMain/androidx/compose/animation/core/FloatAnimationSpec.kt,
// VectorizedAnimationSpec.kt and Easing.kt, Copyright 2019 The Android Open Source Project,
// and AnimationSpec.kt, Copyright 2020 The Android Open Source Project). Used under the
// Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all
// changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: WP is compose material3: WavyProgressIndicator.kt, PI compose material3:
// ProgressIndicator.kt, LW compose material3: internal/LinearWavyProgressModifiers.kt, CW
// compose material3: internal/CircularWavyProgressModifiers.kt, MT compose material3:
// tokens/MotionTokens.kt; AS is compose animation core 1.12.0: AnimationSpec.kt, VS compose
// animation core 1.12.0: VectorizedAnimationSpec.kt, FS compose animation core 1.12.0:
// FloatAnimationSpec.kt, EA compose animation core 1.12.0: Easing.kt.

#pragma once

#include "wavyprogressgeometry.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QString>

namespace Material3 {

// The wavy progress indicators as numbers of time: the amplitude on its way, how fast the
// wave moves, and where the lines of the indeterminate linear indicator and the arc of the
// indeterminate circular one are at a moment. Functions of their arguments alone; time is
// given in milliseconds since the animation began.
//
// None of it is a spring: the origin moves these indicators by durations and curves, in
// both levels and under both motion schemes.
namespace WavyProgressMotion {

// The origin's CubicBezierEasing (EA:104-150): the curve through (0, 0), (a, b), (c, d) and
// (1, 1), solved for its fraction as exactly as a double allows, where the origin solves
// the cubic in floats. A fraction outside 0..1 is given back as it is (EA:132, 148-149).
struct ComposeEasing
{
    double a;
    double b;
    double c;
    double d;

    double transform(double fraction) const;
};

inline constexpr ComposeEasing emphasizedAccelerate { 0.3, 0.0, 0.8, 0.15 }; // MT:43-44
inline constexpr ComposeEasing emphasizedDecelerate { 0.05, 0.7, 0.1, 1.0 }; // MT:46-47
inline constexpr ComposeEasing standard { 0.2, 0.0, 0.0, 1.0 }; // MT:61-62

// The time the amplitude takes from one value to the next (WP:501-512, MT:29)
inline constexpr int amplitudeDuration = 500;

// The amplitude on its way, a tween (FS:210-220): by the standard curve when it grows and by
// the emphasized accelerate curve when it shrinks (WP:501-512; LW:347-352, CW:589-594)
double amplitudeAt(double from, double to, double milliseconds);

// WavyProgressIndicatorDefaults.indicatorAmplitude: the whole wave between a tenth and
// 95 percent of the way, a flat line at and outside them (WP:490-497)
double defaultAmplitude(double progress);

// How long the wave takes for one of its lengths, in whole milliseconds and at least 50
// (LW:301-305, 1143); round a circular indicator it is as many times that as the circle has
// waves (CW:350-355, 1411). 0 when the wave does not move, without a speed or a length.
inline constexpr int minWaveDuration = 50;
int waveDuration(double wavelength, double waveSpeed, int vertexCount = 1);

// The cycle of the indeterminate linear indicator (PI:1049)
inline constexpr int linearCycle = 1750;

// The two ends of its two lines, each from 0 to 1 by the emphasized accelerate curve, the
// first line in 1000 ms and the second in 850 ms, begun after 0, 250, 650 and 900 ms
// (PI:980-1025, 1049-1063). Keyframes count whole milliseconds (VS:364-365). The time
// repeats every linearCycle (VS:614-626).
struct LinearLines
{
    double firstTail = 0.0;
    double firstHead = 0.0;
    double secondTail = 0.0;
    double secondHead = 0.0;
};

LinearLines linearIndeterminate(double milliseconds);

// The cycle of the indeterminate circular indicator (PI:1072)
inline constexpr int circularCycle = 6000;

// What turns it, in degrees: three turns in a cycle at an even speed (PI:930-934, 1076;
// CW:752-754), and a quarter turn more every 1500 ms, each in 300 ms (PI:940-963,
// 1073-1075; CW:762-765). The origin names the emphasized decelerate curve for the quarter
// turns but gives it to the keyframe each of them ends at, and a keyframe's curve is that of
// the time after it (AS:536, VS:481): the curve lies on the times the indicator rests, and
// a quarter turn is even.
double circularGlobalRotation(double milliseconds);
double circularAdditionalRotation(double milliseconds);

// The share of the circle its arc covers: from a tenth to 87 percent in the first half of
// the cycle, evenly, and back in the second half by the standard curve, which again is the
// curve of the keyframe before (PI:966-977, 1068-1070; CW:771-781)
inline constexpr double circularMinProgress = 0.1;
inline constexpr double circularMaxProgress = 0.87;
double circularSweep(double milliseconds);

} // namespace WavyProgressMotion

// What the two indicators share, and nothing an app uses: the inputs of a wave, the
// amplitude on its way, the wave's offset and the clock. The QML file of an indicator gives
// one of the two types below its properties and a clock, and draws the paths.
//
// - Time comes in through the property clock, in milliseconds, which an animation of the QML
//   file writes while moving is true and the indicator is visible. The clock only has to go
//   on: the time is counted from what it adds, and an animation that begins again counts
//   from there. There is no other clock.
// - amplitude is where the amplitude is to be, 0..1; shownAmplitude is where it is. What the
//   object is made with is there at once. A change afterwards takes amplitudeDuration
//   (LW:332-356, CW:572-605). A change while the amplitude is on its way waits until that
//   way has ended and begins then, from what is shown. (The origin looks at the amplitude it
//   is given only when its draw cache is next made anew: with a change of the value, with
//   another function for the progress or the amplitude (LW:413-417, CW:426-430), with
//   another size, and once after an amplitude animation has begun, whose target it reads
//   there. So a change that came on the way is taken up then, or never; see
//   docs/known-differences.md.)
// - seen: whether somebody sees the indicator. A change that nobody sees is there at once.
// - The wave moves while it is drawn: while the amplitude is above 0 or on its way. The
//   origin's circular indicator does so (CW:626-631, 599-603); its linear one moves the wave
//   also while the line is flat, which nobody sees (LW:295-327, 514).
// - A change of indeterminate begins again, as the origin's two kinds are two nodes: the
//   cycle begins at 0, the amplitude has never been on its way, and the amplitude that holds
//   then is there at once. The QML file gives the kind and the amplitude that follows from
//   it one after the other, in an order it does not choose, so an amplitude that is given
//   before the indicator has gone on, in the same turn of the event loop or before the first
//   step of the clock, is there at once too.
class WavyProgressMotionBase : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool indeterminate READ isIndeterminate WRITE setIndeterminate
               NOTIFY indeterminateChanged FINAL)
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(qreal amplitude READ amplitude WRITE setAmplitude NOTIFY amplitudeChanged FINAL)
    Q_PROPERTY(qreal wavelength READ wavelength WRITE setWavelength NOTIFY wavelengthChanged
               FINAL)
    Q_PROPERTY(qreal waveSpeed READ waveSpeed WRITE setWaveSpeed NOTIFY waveSpeedChanged FINAL)
    Q_PROPERTY(qreal strokeWidth READ strokeWidth WRITE setStrokeWidth NOTIFY strokeWidthChanged
               FINAL)
    Q_PROPERTY(qreal trackStrokeWidth READ trackStrokeWidth WRITE setTrackStrokeWidth
               NOTIFY trackStrokeWidthChanged FINAL)
    Q_PROPERTY(qreal gapSize READ gapSize WRITE setGapSize NOTIFY gapSizeChanged FINAL)
    Q_PROPERTY(qreal width READ width WRITE setWidth NOTIFY widthChanged FINAL)
    Q_PROPERTY(qreal height READ height WRITE setHeight NOTIFY heightChanged FINAL)
    Q_PROPERTY(bool seen READ isSeen WRITE setSeen NOTIFY seenChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(int cycle READ cycle CONSTANT FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    Q_PROPERTY(qreal shownAmplitude READ shownAmplitude NOTIFY shownAmplitudeChanged FINAL)
    Q_PROPERTY(qreal waveOffset READ waveOffset NOTIFY waveOffsetChanged FINAL)
    Q_PROPERTY(QString progressPath READ progressPath NOTIFY progressPathChanged FINAL)
    Q_PROPERTY(QString trackPath READ trackPath NOTIFY trackPathChanged FINAL)
    QML_ANONYMOUS

public:
    explicit WavyProgressMotionBase(QObject *parent = nullptr);

    bool isIndeterminate() const { return m_indeterminate; }
    void setIndeterminate(bool indeterminate);
    // The value of an indicator that has one, clamped to 0..1 (LW:482, CW:564)
    qreal position() const { return m_position; }
    void setPosition(qreal position);
    qreal amplitude() const { return m_amplitude; }
    void setAmplitude(qreal amplitude);
    qreal wavelength() const { return m_wavelength; }
    void setWavelength(qreal wavelength);
    // how far the wave moves in a second
    qreal waveSpeed() const { return m_waveSpeed; }
    void setWaveSpeed(qreal waveSpeed);
    qreal strokeWidth() const { return m_strokeWidth; }
    void setStrokeWidth(qreal width);
    qreal trackStrokeWidth() const { return m_trackStrokeWidth; }
    void setTrackStrokeWidth(qreal width);
    qreal gapSize() const { return m_gapSize; }
    void setGapSize(qreal gapSize);
    qreal width() const { return m_width; }
    void setWidth(qreal width);
    qreal height() const { return m_height; }
    void setHeight(qreal height);
    bool isSeen() const { return m_seen; }
    void setSeen(bool seen);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);
    // How long the animation of the clock is, in milliseconds. Not a period of the
    // indicator: the clock only has to go on, and may begin again at any time.
    int cycle() const { return clockCycle; }

    // whether anything changes with time, so that the clock is needed
    bool isMoving() const { return m_moving; }
    qreal shownAmplitude() const { return m_shownAmplitude; }
    // by how much of its period the wave has moved, 0..1
    qreal waveOffset() const { return m_waveOffset; }
    // The wave and the track as the property path of a PathSvg takes them, in the
    // coordinates of the indicator; both are stroked with round caps
    QString progressPath() const { return m_progressPath; }
    QString trackPath() const { return m_trackPath; }

    // The microseconds since the indeterminate animation began
    qint64 elapsed() const { return m_elapsedUs; }

    // The amplitude of an indicator with a value unless an app gives another one
    // (WavyProgressMotion::defaultAmplitude)
    Q_INVOKABLE static qreal defaultAmplitude(qreal progress);

    void classBegin() override;
    void componentComplete() override;

    static constexpr int clockCycle = 1000000000;

signals:
    // Each input reports a change of its own value. The others report what is drawn.
    void indeterminateChanged();
    void positionChanged();
    void amplitudeChanged();
    void wavelengthChanged();
    void waveSpeedChanged();
    void strokeWidthChanged();
    void trackStrokeWidthChanged();
    void gapSizeChanged();
    void widthChanged();
    void heightChanged();
    void seenChanged();
    void clockChanged();
    void movingChanged();
    void shownAmplitudeChanged();
    void waveOffsetChanged();
    void progressPathChanged();
    void trackPathChanged();

protected:
    // whether a change of the amplitude takes its time; not in the indeterminate circular
    // indicator, which draws the amplitude it is given (CW:844)
    virtual bool amplitudeIsAnimated() const { return true; }
    // how long the wave takes for its period, 0 when it does not move
    virtual int wavePeriod() const = 0;
    // makes the paths from what is there now
    virtual void draw() = 0;
    // forgets what a new node of the origin does not have
    virtual void beginAgain() { }

    double value() const;
    bool isComplete() const { return m_complete; }
    void update();
    void setPaths(const QString &progress, const QString &track);

private:
    void advance(qint64 microseconds);
    void setShownAmplitude(double amplitude);
    void beginAmplitude();
    void updateMoving();

    bool m_indeterminate = false;
    qreal m_position = 0.0;
    qreal m_amplitude = 0.0;
    qreal m_wavelength = 0.0;
    qreal m_waveSpeed = 0.0;
    qreal m_strokeWidth = 0.0;
    qreal m_trackStrokeWidth = 0.0;
    qreal m_gapSize = 0.0;
    qreal m_width = 0.0;
    qreal m_height = 0.0;
    bool m_seen = true;
    qreal m_clock = 0.0;
    qint64 m_clockUs = 0;
    qint64 m_elapsedUs = 0;
    bool m_moving = false;
    double m_shownAmplitude = 0.0;
    // the way of the amplitude: from where, to where, and for how long already
    bool m_amplitudeRuns = false;
    double m_amplitudeFrom = 0.0;
    double m_amplitudeTo = 0.0;
    qint64 m_amplitudeUs = 0;
    double m_waveOffset = 0.0;
    // the kind has changed and the indicator has not gone on since
    bool m_justBegun = false;
    QString m_progressPath;
    QString m_trackPath;
    bool m_complete = true;

protected:
    // whether the amplitude was ever on its way (CW:612)
    bool m_amplitudeEverRan = false;
};

// The inside of LinearWavyProgressIndicator, and nothing an app uses. It may change with the
// indicator at any time.
class LinearWavyProgressMotion : public WavyProgressMotionBase
{
    Q_OBJECT
    Q_PROPERTY(qreal stopSize READ stopSize WRITE setStopSize NOTIFY stopSizeChanged FINAL)
    Q_PROPERTY(qreal stopIndicatorX READ stopIndicatorX NOTIFY stopIndicatorChanged FINAL)
    Q_PROPERTY(qreal stopIndicatorSize READ stopIndicatorSize NOTIFY stopIndicatorChanged FINAL)
    QML_ELEMENT

public:
    explicit LinearWavyProgressMotion(QObject *parent = nullptr);

    // the greatest size of the stop indicator (LW:737)
    qreal stopSize() const { return m_stopSize; }
    void setStopSize(qreal stopSize);

    // The box of the stop indicator: where it begins, and its width and height; 0 when
    // there is none, as always without a value
    qreal stopIndicatorX() const { return m_stop.x; }
    qreal stopIndicatorSize() const { return m_stop.size; }

    // what is drawn, as geometry
    const WavyProgress::LinearPaths &paths() const { return m_paths; }

signals:
    void stopSizeChanged();
    void stopIndicatorChanged();

protected:
    int wavePeriod() const override;
    void draw() override;

private:
    qreal m_stopSize = 0.0;
    WavyProgress::LinearPaths m_paths;
    WavyProgress::StopIndicator m_stop;
};

// The inside of CircularWavyProgressIndicator, and nothing an app uses. It may change with
// the indicator at any time.
class CircularWavyProgressMotion : public WavyProgressMotionBase
{
    Q_OBJECT
    Q_PROPERTY(qreal rotation READ rotation NOTIFY rotationChanged FINAL)
    Q_PROPERTY(int vertexCount READ vertexCount NOTIFY vertexCountChanged FINAL)
    QML_ELEMENT

public:
    explicit CircularWavyProgressMotion(QObject *parent = nullptr);

    // By how many degrees the picture is turned clockwise around its middle: 0 with a
    // value, and indeterminate the two turns and a quarter (CW:856-858)
    qreal rotation() const { return m_rotation; }
    // the number of waves round the circle
    int vertexCount() const { return m_wave.vertexCount(); }

    // what is drawn, as geometry
    const WavyProgress::CircularWave &wave() const { return m_wave; }

signals:
    void rotationChanged();
    void vertexCountChanged();

protected:
    bool amplitudeIsAnimated() const override { return !isIndeterminate(); }
    int wavePeriod() const override;
    void draw() override;
    void beginAgain() override { m_wave.forgetMorph(); }

private:
    WavyProgress::CircularWave m_wave;
    qreal m_rotation = 0.0;
};

} // namespace Material3
