// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_CAPTURE_INDEX_H
#define MATERIAL3_CAPTURE_INDEX_H

#include <QtCore/QList>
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

#endif
