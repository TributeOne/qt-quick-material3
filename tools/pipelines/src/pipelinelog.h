// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_PIPELINES_PIPELINELOG_H
#define MATERIAL3_PIPELINES_PIPELINELOG_H

#include <QtCore/QByteArray>
#include <QtCore/QMap>
#include <QtCore/QString>

// One way of drawing, as Metal tells them apart: the first picture that needs a pipeline of a
// kind that the system has not built before waits until it is built.
struct PipelineKind
{
    QString vertex; // the shader's file in Qt's or the style's resources, without its ending
    QString fragment;
    QString blending; // "off", "over" (premultiplied), "nothing written" or the factors
    QString format; // color, depth and stencil
    QString vertexData; // the attributes of a vertex, and how far the next one is
    int samples = 1;
    bool ofTheStyle = false;
    // of the shaders' sources, for PipelineLog::shaderCosts()
    QByteArray vertexSource;
    QByteArray fragmentSource;
};

// What a request took, in this process: the system's compiler is another one
struct Cost
{
    double milliseconds = 0;
    quint64 instructions = 0;
};

// Of one shader or one kind: the first request, and the cheapest of all
struct Costs
{
    Cost first;
    Cost least;
    int requests = 0;
};

// Notes every render pipeline that Qt asks Metal for, by putting itself in front of three
// public methods: newLibraryWithSource:options:error: (and its sibling for compiled
// libraries), newFunctionWithName: and newRenderPipelineStateWithDescriptor:error:. Two
// requests are one kind when the sources of both shaders, the description of the vertices,
// the blending, the formats and the samples are the same. Other methods that make pipelines
// are not watched: Qt Quick uses none (Qt 6.11.3, qrhimetal.mm).
//
// Qt keeps the pipelines of a window for as long as the window's scene graph lives, so a new
// window is told everything it needs again.
namespace PipelineLog {

using Id = QByteArray;

// device is an id<MTLDevice>. Call it once, before anything is drawn.
bool install(void *device);

const QMap<Id, PipelineKind> &kinds();

// Of the libraries, by the hashes of their sources, and of the pipelines of each kind. A
// window makes a shader's library once, for all the kinds that use it.
const QMap<QByteArray, Costs> &shaderCosts();
const QMap<Id, Costs> &pipelineCosts();

// What was asked for since the last call, with the number of the requests
QMap<Id, int> take();

} // namespace PipelineLog

#endif
