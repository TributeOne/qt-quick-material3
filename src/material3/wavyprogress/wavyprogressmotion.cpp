// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, and from
// Compose Animation Core 1.12.0, see wavyprogressmotion.h.
// Copyright 2019, 2020, 2022, 2024, 2025 The Android Open Source Project. Used under the
// Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all
// changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in wavyprogressmotion.h.

#include "wavyprogressmotion.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

namespace WavyProgressMotion {

double ComposeEasing::transform(double fraction) const
{
    if (!(fraction > 0.0 && fraction < 1.0)) // EA:132, 148-149
        return fraction;
    // The curve's x rises with t where its two control points lie within 0..1, as those of
    // the tokens do: the one t with that x, by halving
    const auto along = [](double first, double second, double t) {
        const double u = 1 - t;
        return 3 * first * u * u * t + 3 * second * u * t * t + t * t * t;
    };
    double low = 0.0;
    double high = 1.0;
    for (int i = 0; i < 60; ++i) {
        const double middle = (low + high) / 2;
        if (along(a, c, middle) < fraction)
            low = middle;
        else
            high = middle;
    }
    return along(b, d, (low + high) / 2);
}

double amplitudeAt(double from, double to, double milliseconds)
{
    // FS:216-219
    const double fraction = std::clamp(milliseconds, 0.0, double(amplitudeDuration))
            / amplitudeDuration;
    const ComposeEasing &easing = from < to ? standard : emphasizedAccelerate;
    return from + (to - from) * easing.transform(fraction);
}

double defaultAmplitude(double progress)
{
    return progress <= 0.1 || progress >= 0.95 ? 0.0 : 1.0; // WP:492-496
}

int waveDuration(double wavelength, double waveSpeed, int vertexCount)
{
    if (!(waveSpeed > 0.0) || !(wavelength > 0.0) || vertexCount <= 0)
        return 0;
    const double milliseconds = std::floor(wavelength / waveSpeed * 1000 * vertexCount + 0.5);
    return int(std::clamp(milliseconds, double(minWaveDuration), 1e9));
}

namespace {

struct Keyframe
{
    int time;
    double value;
    // of the time after it; none is even (AS:690)
    const ComposeEasing *easing;
};

// The time within a cycle of an animation that repeats from its start (VS:614-626)
double repetition(double milliseconds, int cycle)
{
    if (!(milliseconds > 0.0))
        return 0.0;
    return milliseconds - std::floor(milliseconds / cycle) * cycle;
}

// VectorizedKeyframesSpec.getValueFromNanos (VS:358-420): the keyframes in the order of their
// times; a first one at 0 and a last one at the duration are the two values given
// (AS:677-682)
double keyframesAt(const Keyframe *frames, int count, int duration, double initialValue,
                   double targetValue, double milliseconds)
{
    const int time = std::clamp(int(std::floor(milliseconds)), 0, duration); // VS:364-365
    int before = -1;
    for (int i = 0; i < count; ++i) {
        if (frames[i].time == time)
            return frames[i].value;
        if (frames[i].time < time)
            before = i;
    }
    if (time >= duration)
        return targetValue;
    if (time <= 0)
        return initialValue;
    const int from = before >= 0 ? frames[before].time : 0;
    const double fromValue = before >= 0 ? frames[before].value : initialValue;
    const ComposeEasing *easing = before >= 0 ? frames[before].easing : nullptr;
    const bool hasNext = before + 1 < count;
    const int to = hasNext ? frames[before + 1].time : duration;
    const double toValue = hasNext ? frames[before + 1].value : targetValue;
    // VS:468-489
    const double raw = double(time - from) / (to - from);
    const double eased = easing ? easing->transform(raw) : raw;
    return fromValue + (toValue - fromValue) * eased;
}

} // namespace

LinearLines linearIndeterminate(double milliseconds)
{
    const double time = repetition(milliseconds, linearCycle);
    const ComposeEasing *curve = &emphasizedAccelerate; // PI:1063
    // PI:980-1025, 1052-1061
    static const Keyframe firstHead[] = { { 0, 0.0, curve }, { 1000, 1.0, nullptr } };
    static const Keyframe firstTail[] = { { 250, 0.0, curve }, { 1250, 1.0, nullptr } };
    static const Keyframe secondHead[] = { { 650, 0.0, curve }, { 1500, 1.0, nullptr } };
    static const Keyframe secondTail[] = { { 900, 0.0, curve }, { 1750, 1.0, nullptr } };
    LinearLines lines;
    // each from 0 to 1 (WP:182-209)
    lines.firstHead = keyframesAt(firstHead, 2, linearCycle, 0.0, 1.0, time);
    lines.firstTail = keyframesAt(firstTail, 2, linearCycle, 0.0, 1.0, time);
    lines.secondHead = keyframesAt(secondHead, 2, linearCycle, 0.0, 1.0, time);
    lines.secondTail = keyframesAt(secondTail, 2, linearCycle, 0.0, 1.0, time);
    return lines;
}

double circularGlobalRotation(double milliseconds)
{
    // a tween at an even speed, which counts every part of a millisecond (FS:216-219)
    return 1080.0 * repetition(milliseconds, circularCycle) / circularCycle;
}

double circularAdditionalRotation(double milliseconds)
{
    const ComposeEasing *curve = &emphasizedDecelerate;
    // PI:944-962: the curve is that of the keyframe at 300 ms, so of the time until 1500 ms
    static const Keyframe frames[] = {
        { 300, 90.0, curve },    { 1500, 90.0, nullptr },  { 1800, 180.0, nullptr },
        { 3000, 180.0, nullptr }, { 3300, 270.0, nullptr }, { 4500, 270.0, nullptr },
        { 4800, 360.0, nullptr }, { 6000, 360.0, nullptr },
    };
    return keyframesAt(frames, 8, circularCycle, 0.0, 360.0,
                       repetition(milliseconds, circularCycle));
}

double circularSweep(double milliseconds)
{
    const ComposeEasing *curve = &standard; // PI:1068
    // PI:970-976
    static const Keyframe frames[] = { { 3000, circularMaxProgress, curve },
                                       { 6000, circularMinProgress, nullptr } };
    return keyframesAt(frames, 2, circularCycle, circularMinProgress, circularMaxProgress,
                       repetition(milliseconds, circularCycle));
}

} // namespace WavyProgressMotion

namespace {

double within01(double value)
{
    return std::isnan(value) ? 0.0 : std::clamp(value, 0.0, 1.0);
}

} // namespace

WavyProgressMotionBase::WavyProgressMotionBase(QObject *parent)
    : QObject(parent)
{
}

qreal WavyProgressMotionBase::defaultAmplitude(qreal progress)
{
    return WavyProgressMotion::defaultAmplitude(progress);
}

void WavyProgressMotionBase::classBegin()
{
    m_complete = false;
}

void WavyProgressMotionBase::componentComplete()
{
    m_complete = true;
    // what it is made with is there at once (LW:333-335, CW:572-576)
    m_amplitudeRuns = false;
    setShownAmplitude(within01(m_amplitude));
    update();
}

void WavyProgressMotionBase::setIndeterminate(bool indeterminate)
{
    if (m_indeterminate == indeterminate)
        return;
    m_indeterminate = indeterminate;
    // the other kind is another node of the origin: it begins
    m_elapsedUs = 0;
    m_amplitudeRuns = false;
    m_amplitudeEverRan = false;
    beginAgain();
    // until the indicator goes on, the amplitude it is given is the one it is made with
    m_justBegun = true;
    QMetaObject::invokeMethod(this, [this]() { m_justBegun = false; }, Qt::QueuedConnection);
    if (m_waveOffset != 0.0) {
        m_waveOffset = 0.0;
        emit waveOffsetChanged();
    }
    if (m_complete)
        setShownAmplitude(within01(m_amplitude));
    emit indeterminateChanged();
    update();
}

void WavyProgressMotionBase::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    emit positionChanged();
    if (!m_indeterminate)
        update();
}

void WavyProgressMotionBase::setAmplitude(qreal amplitude)
{
    if (m_amplitude == amplitude)
        return;
    m_amplitude = amplitude;
    emit amplitudeChanged();
    if (!m_complete)
        return;
    if (!amplitudeIsAnimated() || !m_seen || m_justBegun) {
        m_amplitudeRuns = false;
        setShownAmplitude(within01(m_amplitude));
    } else if (!m_amplitudeRuns) {
        beginAmplitude();
    }
    // else it waits for the end of the way that is on
    update();
}

void WavyProgressMotionBase::setWavelength(qreal wavelength)
{
    if (m_wavelength == wavelength)
        return;
    m_wavelength = wavelength;
    emit wavelengthChanged();
    update();
}

void WavyProgressMotionBase::setWaveSpeed(qreal waveSpeed)
{
    if (m_waveSpeed == waveSpeed)
        return;
    m_waveSpeed = waveSpeed;
    emit waveSpeedChanged();
    update();
}

void WavyProgressMotionBase::setStrokeWidth(qreal width)
{
    if (m_strokeWidth == width)
        return;
    m_strokeWidth = width;
    emit strokeWidthChanged();
    update();
}

void WavyProgressMotionBase::setTrackStrokeWidth(qreal width)
{
    if (m_trackStrokeWidth == width)
        return;
    m_trackStrokeWidth = width;
    emit trackStrokeWidthChanged();
    update();
}

void WavyProgressMotionBase::setGapSize(qreal gapSize)
{
    if (m_gapSize == gapSize)
        return;
    m_gapSize = gapSize;
    emit gapSizeChanged();
    update();
}

void WavyProgressMotionBase::setWidth(qreal width)
{
    if (m_width == width)
        return;
    m_width = width;
    emit widthChanged();
    update();
}

void WavyProgressMotionBase::setHeight(qreal height)
{
    if (m_height == height)
        return;
    m_height = height;
    emit heightChanged();
    update();
}

void WavyProgressMotionBase::setSeen(bool seen)
{
    if (m_seen == seen)
        return;
    m_seen = seen;
    emit seenChanged();
    // a way that nobody sees any more is at its end
    if (!m_seen && m_amplitudeRuns) {
        m_amplitudeRuns = false;
        setShownAmplitude(within01(m_amplitude));
        update();
    }
}

void WavyProgressMotionBase::setClock(qreal milliseconds)
{
    if (std::isnan(milliseconds) || m_clock == milliseconds)
        return;
    m_clock = milliseconds;
    const qint64 clockUs = std::llround(milliseconds * 1000);
    // an animation that started again writes its start: its time counts from there
    const qint64 passed = clockUs >= m_clockUs ? clockUs - m_clockUs : clockUs;
    m_clockUs = clockUs;
    emit clockChanged();
    if (passed > 0 && m_complete)
        advance(passed);
}

void WavyProgressMotionBase::advance(qint64 microseconds)
{
    m_justBegun = false;
    // the wave moves while it is drawn (CW:626-631, 599-603)
    const bool waveMoves = m_shownAmplitude > 0.0 || m_amplitudeRuns;
    if (m_amplitudeRuns) {
        m_amplitudeUs += microseconds;
        if (m_amplitudeUs >= qint64(WavyProgressMotion::amplitudeDuration) * 1000) {
            m_amplitudeRuns = false;
            setShownAmplitude(m_amplitudeTo);
            // what changed on the way begins now, from what is shown
            beginAmplitude();
        } else {
            setShownAmplitude(WavyProgressMotion::amplitudeAt(m_amplitudeFrom, m_amplitudeTo,
                                                              m_amplitudeUs / 1000.0));
        }
    }
    const int period = wavePeriod();
    if (waveMoves && period > 0) {
        // value % 1 of a tween at an even speed that repeats (LW:310-321, CW:359-374)
        m_waveOffset = std::fmod(m_waveOffset + microseconds / (period * 1000.0), 1.0);
        emit waveOffsetChanged();
    }
    if (m_indeterminate)
        m_elapsedUs += microseconds;
    update();
}

void WavyProgressMotionBase::setShownAmplitude(double amplitude)
{
    if (m_shownAmplitude == amplitude)
        return;
    m_shownAmplitude = amplitude;
    emit shownAmplitudeChanged();
}

// A way to where the amplitude is to be, from where it is (LW:339-355, CW:579-597)
void WavyProgressMotionBase::beginAmplitude()
{
    const double target = within01(m_amplitude);
    if (m_shownAmplitude == target)
        return;
    m_amplitudeFrom = m_shownAmplitude;
    m_amplitudeTo = target;
    m_amplitudeUs = 0;
    m_amplitudeRuns = true;
    m_amplitudeEverRan = true;
}

double WavyProgressMotionBase::value() const
{
    return within01(m_position);
}

void WavyProgressMotionBase::update()
{
    if (!m_complete)
        return;
    // without a speed or a length the wave stands at 0 (LW:323-326, CW:376-379)
    if (m_waveOffset != 0.0 && wavePeriod() == 0) {
        m_waveOffset = 0.0;
        emit waveOffsetChanged();
    }
    draw();
    updateMoving();
}

void WavyProgressMotionBase::updateMoving()
{
    const bool moving =
            m_indeterminate || m_amplitudeRuns || (m_shownAmplitude > 0.0 && wavePeriod() > 0);
    if (m_moving == moving)
        return;
    m_moving = moving;
    emit movingChanged();
}

void WavyProgressMotionBase::setPaths(const QString &progress, const QString &track)
{
    if (m_progressPath != progress) {
        m_progressPath = progress;
        emit progressPathChanged();
    }
    if (m_trackPath != track) {
        m_trackPath = track;
        emit trackPathChanged();
    }
}

LinearWavyProgressMotion::LinearWavyProgressMotion(QObject *parent)
    : WavyProgressMotionBase(parent)
{
}

void LinearWavyProgressMotion::setStopSize(qreal stopSize)
{
    if (m_stopSize == stopSize)
        return;
    m_stopSize = stopSize;
    emit stopSizeChanged();
    update();
}

int LinearWavyProgressMotion::wavePeriod() const
{
    return WavyProgressMotion::waveDuration(wavelength(), waveSpeed()); // LW:301-305
}

void LinearWavyProgressMotion::draw()
{
    WavyProgress::StopIndicator stop;
    if (width() > 0.0 && height() > 0.0) {
        WavyProgress::LinearInput input;
        input.width = width();
        input.height = height();
        input.wavelength = wavelength();
        if (isIndeterminate()) {
            // LW:662-667
            const WavyProgressMotion::LinearLines lines =
                    WavyProgressMotion::linearIndeterminate(elapsed() / 1000.0);
            input.fractions = { lines.firstTail, lines.firstHead, lines.secondTail,
                                lines.secondHead };
        } else {
            input.fractions = { 0.0, value() }; // LW:481-482
        }
        input.amplitude = shownAmplitude();
        // LW:514, 695
        input.waveOffset = shownAmplitude() > 0.0 ? waveOffset() : 0.0;
        input.gapSize = gapSize();
        input.strokeWidth = strokeWidth();
        input.trackStrokeWidth = trackStrokeWidth();
        m_paths = WavyProgress::linearPaths(input);
        setPaths(WavyProgress::svgPath(m_paths.progress), WavyProgress::svgPath(m_paths.track));
        // only an indicator with a value has one (LW:538-546, 702-719)
        if (!isIndeterminate()) {
            stop = WavyProgress::stopIndicator(value(), width(), m_stopSize,
                                               m_paths.strokeCapWidth, trackStrokeWidth());
        }
    } else {
        m_paths = {};
        setPaths(QString(), QString());
    }
    if (stop.size <= 0.0)
        stop = {};
    if (m_stop.x != stop.x || m_stop.size != stop.size) {
        m_stop = stop;
        emit stopIndicatorChanged();
    }
}

CircularWavyProgressMotion::CircularWavyProgressMotion(QObject *parent)
    : WavyProgressMotionBase(parent)
{
}

int CircularWavyProgressMotion::wavePeriod() const
{
    // CW:350-355, with the number of waves that the size and the wavelength give
    // (CW:616-621). The origin takes that number when the wave begins to move; here it is
    // the one of the moment.
    return WavyProgressMotion::waveDuration(
            wavelength(), waveSpeed(),
            WavyProgress::circularVertexCount(width(), height(), strokeWidth(), wavelength()));
}

void CircularWavyProgressMotion::draw()
{
    const int oldCount = m_wave.vertexCount();
    WavyProgress::CircularInput input;
    input.width = width();
    input.height = height();
    input.wavelength = wavelength();
    input.strokeWidth = strokeWidth();
    input.trackStrokeWidth = trackStrokeWidth();
    input.gapSize = gapSize();
    input.amplitude = shownAmplitude();
    double rotation = 0.0;
    bool requiresMorph;
    if (isIndeterminate()) {
        const double milliseconds = elapsed() / 1000.0;
        input.endProgress = WavyProgressMotion::circularSweep(milliseconds); // CW:833-834, 843
        input.motion = waveSpeed() > 0.0 && shownAmplitude() > 0.0; // CW:794
        input.waveOffset = input.motion ? waveOffset() : 0.0; // CW:845
        // CW:856-858
        rotation = WavyProgressMotion::circularGlobalRotation(milliseconds)
                + WavyProgressMotion::circularAdditionalRotation(milliseconds) + 90.0;
        requiresMorph = shownAmplitude() > 0.0 && shownAmplitude() < 1.0; // CW:805
    } else {
        input.endProgress = value(); // CW:564, 645
        input.motion = waveSpeed() > 0.0; // CW:567
        // CW:647-652
        input.waveOffset = shownAmplitude() > 0.0 && input.motion ? waveOffset() : 0.0;
        requiresMorph = m_amplitudeEverRan; // CW:612
    }
    m_wave.update(input, requiresMorph);
    setPaths(WavyProgress::svgPath(m_wave.progress()), WavyProgress::svgPath(m_wave.track()));
    if (m_rotation != rotation) {
        m_rotation = rotation;
        emit rotationChanged();
    }
    if (m_wave.vertexCount() != oldCount)
        emit vertexCountChanged();
}

} // namespace Material3
