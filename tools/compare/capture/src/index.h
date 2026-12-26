// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_CAPTURE_INDEX_H
#define MATERIAL3_CAPTURE_INDEX_H

#include <QtCore/QJsonObject>
#include <QtCore/QList>
#include <QtCore/QPointF>
#include <QtCore/QRegularExpression>
#include <QtCore/QSize>
#include <QtCore/QString>
#include <QtCore/QStringList>

// One entry of "scenes" in index.json.
struct SceneEntry
{
    QString id; // <component>/<scene>
    QSize size; // logical pixels
    QStringList states;
    QStringList platforms;
    QStringList themes;
};

// index.json (schema 1), as far as the capture program needs it.
struct Index
{
    int dpr = 0;
    QString font;
    QList<SceneEntry> scenes;
};

// Reads index.json. Returns false and sets error when the file cannot be
// read or is not a schema 1 index.
bool readIndex(const QString &path, Index *index, QString *error);

// One point of a track's gesture: where the finger is at a time of the
// gesture's own, in milliseconds from the touch-down on.
struct GesturePoint
{
    int timeMs = 0;
    QPointF position; // logical pixels of the scene
};

// The header of one track.json: a scene's motion under a motion scheme as the
// original plays it, in pictures a fixed step of its clock apart.
struct TrackEntry
{
    QString id; // <component>/<scene>
    QString motionScheme; // "expressive" or "standard"
    QSize size; // logical pixels
    int stepMs = 0;
    int frames = 0; // with the one before the trigger
    QJsonObject parts; // name -> { "color": "#RRGGBB" }, the color a part is drawn in
    // "gesture": the way of one finger that the original played before its first
    // picture, the touch-down first. Lifting it at the last point is the
    // trigger. Empty for a track whose trigger is a change of state.
    QList<GesturePoint> gesture;
    QJsonObject gestureHeader; // "gesture" as the track has it, for series.json
    // "still": the scene is expected to stand still after its trigger
    bool still = false;
};

// The tracks below a directory, <component>/<scene>.<scheme>/track.json, in
// the order of their paths.
struct Tracks
{
    int dpr = 0; // of every track
    QList<TrackEntry> tracks;
};

// Reads every track below the directory and keeps those whose scene id matches
// only (all of them when only is null). Returns false and sets error when
// there is no track at all, when one cannot be read or is not such a header,
// or when the ones kept name different device pixel ratios.
bool readTracks(const QString &directory, const QRegularExpression *only, Tracks *tracks,
                QString *error);

// A marker color as the files of a series write it, "#RRGGBB" in capitals;
// empty for what is no opaque color.
QString markerColor(const QString &name);

#endif
