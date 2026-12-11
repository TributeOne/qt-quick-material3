// SPDX-License-Identifier: BSD-3-Clause

#include "index.h"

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

bool readScene(const QJsonValue &value, SceneEntry *scene, QString *error)
{
    const QJsonObject object = value.toObject();
    scene->id = object.value("id"_L1).toString();
    if (!isSceneId(scene->id)) {
        *error = u"a scene has no id of the form <component>/<scene>: \"%1\""_s.arg(scene->id);
        return false;
    }
    const QJsonArray size = object.value("size"_L1).toArray();
    scene->size = QSize(size.at(0).toInt(), size.at(1).toInt());
    if (size.size() != 2 || scene->size.width() <= 0 || scene->size.height() <= 0) {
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

} // namespace

bool readIndex(const QString &path, Index *index, QString *error)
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
    const QJsonObject root = document.object();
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
