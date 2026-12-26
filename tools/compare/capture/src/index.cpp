// SPDX-License-Identifier: BSD-3-Clause

#include "index.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>

using namespace Qt::StringLiterals;

namespace {

// Ids and states become file names, so they stay within these characters.
bool isName(const QString &text)
{
    static const QRegularExpression name(u"^[A-Za-z0-9_-]+$"_s);
    return name.match(text).hasMatch();
}

bool isSceneId(const QString &text)
{
    const QStringList halves = text.split(u'/');
    return halves.size() == 2 && isName(halves.at(0)) && isName(halves.at(1));
}

bool readNames(const QJsonValue &value, QStringList *names)
{
    if (!value.isArray())
        return false;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &entry : array) {
        if (!entry.isString() || !isName(entry.toString()))
            return false;
        names->append(entry.toString());
    }
    return true;
}

// [width, height] in whole pixels above 0, or an empty size.
QSize readSize(const QJsonValue &value)
{
    const QJsonArray size = value.toArray();
    const QSize read(size.at(0).toInt(), size.at(1).toInt());
    return size.size() == 2 && read.width() > 0 && read.height() > 0 ? read : QSize();
}

bool readScene(const QJsonValue &value, SceneEntry *scene, QString *error)
{
    const QJsonObject object = value.toObject();
    scene->id = object.value("id"_L1).toString();
    if (!isSceneId(scene->id)) {
        *error = u"a scene has no id of the form <component>/<scene>: \"%1\""_s.arg(scene->id);
        return false;
    }
    scene->size = readSize(object.value("size"_L1));
    if (scene->size.isEmpty()) {
        *error = u"scene %1: \"size\" is not [width, height] in whole pixels"_s.arg(scene->id);
        return false;
    }
    if (!readNames(object.value("states"_L1), &scene->states)
        || !readNames(object.value("platforms"_L1), &scene->platforms)
        || !readNames(object.value("themes"_L1), &scene->themes)) {
        *error = u"scene %1: \"states\", \"platforms\" and \"themes\" must be lists of names"_s
                         .arg(scene->id);
        return false;
    }
    return true;
}

bool readDocument(const QString &path, QJsonObject *root, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = u"cannot read %1: %2"_s.arg(path, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (!document.isObject()) {
        *error = u"%1 is not a JSON object: %2"_s.arg(path, parseError.errorString());
        return false;
    }
    *root = document.object();
    return true;
}

// The pictures of a series are held in memory until its end, so that a series
// that fails writes nothing: at 240 x 400 and the ratio 3 a picture has 3.5
// megabytes, and 300 of them a gigabyte. That is 2.4 s of motion in steps of
// 8 ms, longer than a component of the style moves.
constexpr int maxFrames = 300;

// "gesture" of a track (TrackEntry::gesture); the size of the track is read
// before it.
bool readGesture(const QJsonValue &value, TrackEntry *track)
{
    const QJsonObject gesture = value.toObject();
    if (!gesture.value("points"_L1).isArray())
        return false;
    const QJsonArray points = gesture.value("points"_L1).toArray();
    for (const QJsonValue &entry : points) {
        const QJsonArray numbers = entry.toArray();
        if (numbers.size() != 3 || !numbers.at(0).isDouble() || !numbers.at(1).isDouble()
            || !numbers.at(2).isDouble()) {
            return false;
        }
        GesturePoint point;
        point.timeMs = numbers.at(0).toInt(-1);
        point.position = QPointF(numbers.at(1).toDouble(), numbers.at(2).toDouble());
        // toInt() gives the default for a number with a fraction
        const int after = track->gesture.isEmpty() ? -1 : track->gesture.constLast().timeMs;
        // Inside the scene: from 0 up to, and not with, its width and its height
        const QPointF at = point.position;
        if (point.timeMs <= after || (track->gesture.isEmpty() && point.timeMs != 0)
            || at.x() < 0 || at.y() < 0 || at.x() >= track->size.width()
            || at.y() >= track->size.height()) {
            return false;
        }
        track->gesture.append(point);
    }
    if (track->gesture.size() < 2)
        return false;
    track->gestureHeader = gesture;
    return true;
}

bool readTrack(const QJsonObject &root, TrackEntry *track, int *dpr, QString *error)
{
    track->id = root.value("scene"_L1).toString();
    if (!isSceneId(track->id)) {
        *error = u"\"scene\" is not of the form <component>/<scene>: \"%1\""_s.arg(track->id);
        return false;
    }
    track->motionScheme = root.value("motionScheme"_L1).toString();
    if (track->motionScheme != "expressive"_L1 && track->motionScheme != "standard"_L1) {
        *error = u"\"motionScheme\" must be expressive or standard"_s;
        return false;
    }
    track->size = readSize(root.value("size"_L1));
    if (track->size.isEmpty()) {
        *error = u"\"size\" is not [width, height] in whole pixels"_s;
        return false;
    }
    track->stepMs = root.value("stepMs"_L1).toInt();
    if (track->stepMs <= 0) {
        *error = u"\"stepMs\" must be a whole number above 0"_s;
        return false;
    }
    track->frames = root.value("frames"_L1).toInt();
    if (track->frames <= 0 || track->frames > maxFrames) {
        *error = u"\"frames\" must be a whole number from 1 to %1: the pictures of a series "
                  "are held in memory until its end"_s.arg(maxFrames);
        return false;
    }
    *dpr = root.value("dpr"_L1).toInt();
    if (*dpr <= 0) {
        *error = u"\"dpr\" must be a whole number above 0"_s;
        return false;
    }
    track->parts = root.value("parts"_L1).toObject();
    bool marked = !track->parts.isEmpty();
    for (auto part = track->parts.constBegin(); part != track->parts.constEnd(); ++part) {
        const QString color = part.value().toObject().value("color"_L1).toString();
        marked = marked && isName(part.key()) && !markerColor(color).isEmpty();
    }
    if (!marked) {
        *error = u"\"parts\" must give every part, by a name, its \"color\" as #RRGGBB"_s;
        return false;
    }
    if (root.contains("gesture"_L1) && !readGesture(root.value("gesture"_L1), track)) {
        *error = u"\"gesture\" must be { \"points\": [[ms, x, y], ...] }: at least two "
                  "points inside the scene, the first at 0 ms, each later than the one before "
                  "it by whole milliseconds"_s;
        return false;
    }
    if (root.contains("still"_L1) && !root.value("still"_L1).isBool()) {
        *error = u"\"still\" must be true or false"_s;
        return false;
    }
    track->still = root.value("still"_L1).toBool();
    return true;
}

} // namespace

bool readIndex(const QString &path, Index *index, QString *error)
{
    QJsonObject root;
    if (!readDocument(path, &root, error))
        return false;
    if (root.value("schema"_L1).toInt() != 1) {
        *error = u"%1: only schema 1 is understood"_s.arg(path);
        return false;
    }
    index->dpr = root.value("dpr"_L1).toInt();
    if (index->dpr <= 0) {
        *error = u"%1: \"dpr\" must be a whole number above 0"_s.arg(path);
        return false;
    }
    index->font = root.value("font"_L1).toString(u"roboto"_s);
    if (!root.value("scenes"_L1).isArray()) {
        *error = u"%1: \"scenes\" is missing"_s.arg(path);
        return false;
    }
    const QJsonArray scenes = root.value("scenes"_L1).toArray();
    for (const QJsonValue &value : scenes) {
        SceneEntry scene;
        QString sceneError;
        if (!readScene(value, &scene, &sceneError)) {
            *error = u"%1: %2"_s.arg(path, sceneError);
            return false;
        }
        index->scenes.append(scene);
    }
    return true;
}

QString markerColor(const QString &name)
{
    // Only the form with six digits: a name or a color with an alpha is none.
    static const QRegularExpression form(u"^#[0-9A-Fa-f]{6}$"_s);
    return form.match(name).hasMatch() ? name.toUpper() : QString();
}

bool readTracks(const QString &directory, const QRegularExpression *only, Tracks *tracks,
                QString *error)
{
    bool found = false;
    const QDir root(directory);
    const QStringList components = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &component : components) {
        const QDir componentDir(root.filePath(component));
        const QStringList names =
                componentDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QString &name : names) {
            const QString path = componentDir.filePath(name + "/track.json"_L1);
            if (!QFile::exists(path))
                continue;
            QJsonObject header;
            if (!readDocument(path, &header, error))
                return false;
            TrackEntry track;
            int dpr = 0;
            QString trackError;
            if (!readTrack(header, &track, &dpr, &trackError)) {
                *error = u"%1: %2"_s.arg(path, trackError);
                return false;
            }
            found = true;
            const QString place = track.id + u'.' + track.motionScheme;
            if (place != component + u'/' + name) {
                *error = u"%1 is the track of %2 and belongs in a directory of that name"_s
                                 .arg(path, place);
                return false;
            }
            if (only && !only->match(track.id).hasMatch())
                continue;
            if (tracks->dpr != 0 && tracks->dpr != dpr) {
                *error = u"%1: the device pixel ratio is %2, that of the tracks before it %3; "
                          "one run takes its pictures at one ratio"_s.arg(path)
                                 .arg(dpr)
                                 .arg(tracks->dpr);
                return false;
            }
            tracks->dpr = dpr;
            tracks->tracks.append(track);
        }
    }
    if (!found) {
        *error = u"there is no track.json in a directory <component>/<scene>.<scheme> below %1"_s
                         .arg(directory);
        return false;
    }
    return true;
}
