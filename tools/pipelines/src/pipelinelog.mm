// SPDX-License-Identifier: BSD-3-Clause

#include "pipelinelog.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QDirIterator>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QHash>
#include <QtCore/QStringList>

#import <Metal/Metal.h>
#import <objc/runtime.h>

#include <libproc.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace {

// Methods whose names begin with "new" hand their result over with one reference
typedef id (*LibraryFromSource)(id, SEL, NSString *, MTLCompileOptions *,
                                NSError *__autoreleasing *) NS_RETURNS_RETAINED;
typedef id (*LibraryFromData)(id, SEL, dispatch_data_t,
                              NSError *__autoreleasing *) NS_RETURNS_RETAINED;
typedef id (*FunctionByName)(id, SEL, NSString *) NS_RETURNS_RETAINED;
typedef id (*PipelineFromDescriptor)(id, SEL, MTLRenderPipelineDescriptor *,
                                     NSError *__autoreleasing *) NS_RETURNS_RETAINED;

LibraryFromSource libraryFromSource = nullptr;
LibraryFromData libraryFromData = nullptr;
PipelineFromDescriptor pipelineFromDescriptor = nullptr;
QHash<Class, FunctionByName> functionByName;

QMap<PipelineLog::Id, PipelineKind> knownKinds;
QMap<PipelineLog::Id, int> requests;
QMap<QByteArray, Costs> costsOfShaders;
QMap<PipelineLog::Id, Costs> costsOfPipelines;

quint64 instructionsSoFar()
{
    rusage_info_v4 usage = {};
    if (proc_pid_rusage(getpid(), RUSAGE_INFO_V4, reinterpret_cast<rusage_info_t *>(&usage)) != 0)
        return 0;
    return usage.ri_instructions;
}

class Meter
{
public:
    Meter() : m_instructions(instructionsSoFar()) { m_time.start(); }

    void addTo(Costs *costs) const
    {
        const Cost cost { double(m_time.nsecsElapsed()) / 1e6,
                          instructionsSoFar() - m_instructions };
        if (costs->requests++ == 0)
            costs->first = costs->least = cost;
        costs->least.milliseconds = qMin(costs->least.milliseconds, cost.milliseconds);
        costs->least.instructions = qMin(costs->least.instructions, cost.instructions);
    }

private:
    quint64 m_instructions;
    QElapsedTimer m_time;
};

QByteArray hashOf(const QByteArray &source)
{
    return QCryptographicHash::hash(source, QCryptographicHash::Sha256);
}

// The source of a library is remembered on the library, and on the functions made from it
const char sourceKey = 0;

// The baked shaders of Qt and of the style, unpacked: each file holds the sources of its
// shader for every target. A .qsb file is a stream packed with qCompress(); all that is asked
// of it here is whether it contains a source.
const QMap<QString, QByteArray> &bakedShaders()
{
    static const QMap<QString, QByteArray> shaders = [] {
        QMap<QString, QByteArray> all;
        QDirIterator files(u":/"_s, { u"*.qsb"_s }, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            QFile file(files.next());
            if (file.open(QIODevice::ReadOnly))
                all.insert(file.fileName(), qUncompress(file.readAll()));
        }
        return all;
    }();
    return shaders;
}

struct Shader
{
    QString name;
    QByteArray hash;
    bool ofTheStyle = false;
};

Shader shaderOf(id<MTLFunction> function)
{
    NSString *text = objc_getAssociatedObject(function, &sourceKey);
    const QByteArray source = QString::fromNSString(text ?: @"").toUtf8();
    static QHash<QByteArray, Shader> named;
    auto it = named.constFind(source);
    if (it != named.constEnd())
        return *it;

    Shader shader;
    shader.hash = hashOf(source);
    shader.name = u"unknown %1"_s.arg(QLatin1StringView(shader.hash.toHex().left(8)));
    const QMap<QString, QByteArray> &baked = bakedShaders();
    for (auto file = baked.cbegin(); !source.isEmpty() && file != baked.cend(); ++file) {
        if (!file->contains(source))
            continue;
        shader.name = file.key().section(u'/', -1).chopped(4);
        shader.ofTheStyle = file.key().contains("/Material3/"_L1);
        // Qt's second version of a vertex shader, for several items in one go
        if (source.contains("qt_order"))
            shader.name += " (batched)"_L1;
        break;
    }
    named.insert(source, shader);
    return shader;
}

QString formatName(MTLPixelFormat format)
{
    switch (format) {
    case MTLPixelFormatInvalid:
        return u"none"_s;
    case MTLPixelFormatBGRA8Unorm:
        return u"BGRA8"_s;
    case MTLPixelFormatRGBA8Unorm:
        return u"RGBA8"_s;
    case MTLPixelFormatRGBA16Float:
        return u"RGBA16F"_s;
    case MTLPixelFormatR8Unorm:
        return u"R8"_s;
    case MTLPixelFormatDepth32Float:
        return u"D32"_s;
    case MTLPixelFormatDepth32Float_Stencil8:
        return u"D32S8"_s;
    case MTLPixelFormatStencil8:
        return u"S8"_s;
    default:
        return u"format %1"_s.arg(format);
    }
}

QString blendingName(MTLRenderPipelineColorAttachmentDescriptor *color)
{
    if (color.writeMask == MTLColorWriteMaskNone)
        return u"nothing written"_s;
    QString name;
    if (!color.blendingEnabled) {
        name = u"off"_s;
    } else if (color.rgbBlendOperation == MTLBlendOperationAdd
               && color.alphaBlendOperation == MTLBlendOperationAdd
               && color.sourceRGBBlendFactor == MTLBlendFactorOne
               && color.sourceAlphaBlendFactor == MTLBlendFactorOne
               && color.destinationRGBBlendFactor == MTLBlendFactorOneMinusSourceAlpha
               && color.destinationAlphaBlendFactor == MTLBlendFactorOneMinusSourceAlpha) {
        name = u"over"_s;
    } else if (color.sourceRGBBlendFactor == MTLBlendFactorBlendColor
               && color.destinationRGBBlendFactor == MTLBlendFactorOneMinusSourceColor) {
        name = u"over, each color by itself"_s; // text whose edges use the stripes of a pixel
    } else {
        name = u"%1 %2 %3 / %4 %5 %6"_s.arg(color.sourceRGBBlendFactor)
                       .arg(color.rgbBlendOperation)
                       .arg(color.destinationRGBBlendFactor)
                       .arg(color.sourceAlphaBlendFactor)
                       .arg(color.alphaBlendOperation)
                       .arg(color.destinationAlphaBlendFactor);
    }
    if (color.writeMask != MTLColorWriteMaskAll)
        name += u", written %1"_s.arg(color.writeMask);
    return name;
}

// Every attribute as format@offset (the numbers of MTLVertexFormat), then the strides
QString vertexDataName(MTLVertexDescriptor *vertices)
{
    QStringList parts;
    // A device has 31 of each (Metal feature set tables)
    for (NSUInteger i = 0; i < 31; ++i) {
        MTLVertexAttributeDescriptor *attribute = vertices.attributes[i];
        if (attribute.format != MTLVertexFormatInvalid)
            parts.append(u"%1@%2"_s.arg(attribute.format).arg(attribute.offset));
    }
    for (NSUInteger i = 0; i < 31; ++i) {
        if (vertices.layouts[i].stride != 0)
            parts.append(u"/%1"_s.arg(vertices.layouts[i].stride));
    }
    return parts.join(u' ');
}

PipelineLog::Id note(MTLRenderPipelineDescriptor *descriptor)
{
    const Shader vertex = shaderOf(descriptor.vertexFunction);
    const Shader fragment = shaderOf(descriptor.fragmentFunction);
    PipelineKind kind;
    kind.vertex = vertex.name;
    kind.fragment = fragment.name;
    kind.vertexSource = vertex.hash;
    kind.fragmentSource = fragment.hash;
    kind.ofTheStyle = vertex.ofTheStyle || fragment.ofTheStyle;
    kind.blending = blendingName(descriptor.colorAttachments[0]);
    kind.format = formatName(descriptor.colorAttachments[0].pixelFormat) + u' '
            + formatName(descriptor.depthAttachmentPixelFormat);
    if (descriptor.stencilAttachmentPixelFormat != descriptor.depthAttachmentPixelFormat)
        kind.format += u' ' + formatName(descriptor.stencilAttachmentPixelFormat);
    kind.vertexData = vertexDataName(descriptor.vertexDescriptor);
    kind.samples = int(descriptor.rasterSampleCount);

    QCryptographicHash id(QCryptographicHash::Sha256);
    id.addData(vertex.hash);
    id.addData(fragment.hash);
    id.addData(QStringList { kind.blending, kind.format, kind.vertexData,
                             QString::number(kind.samples) }
                       .join(u'|')
                       .toUtf8());
    const PipelineLog::Id key = id.result().toHex().left(8);
    knownKinds.insert(key, kind);
    ++requests[key];
    return key;
}

NS_RETURNS_RETAINED id newFunctionWithName(id library, SEL selector, NSString *name)
{
    id function = functionByName.value(object_getClass(library))(library, selector, name);
    if (function) {
        objc_setAssociatedObject(function, &sourceKey,
                                 objc_getAssociatedObject(library, &sourceKey),
                                 OBJC_ASSOCIATION_RETAIN);
    }
    return function;
}

// Puts replacement in front of the method of exactly this class; returns what it had
IMP putInFront(Class type, SEL selector, IMP replacement)
{
    Method method = class_getInstanceMethod(type, selector);
    if (!method)
        return nullptr;
    const IMP before = method_getImplementation(method);
    class_replaceMethod(type, selector, replacement, method_getTypeEncoding(method));
    return before;
}

void watchLibrary(id library, NSString *source)
{
    if (!library)
        return;
    objc_setAssociatedObject(library, &sourceKey, source, OBJC_ASSOCIATION_COPY);
    Class type = object_getClass(library);
    if (functionByName.contains(type))
        return;
    functionByName.insert(type,
                          FunctionByName(putInFront(type, @selector(newFunctionWithName:),
                                                    IMP(newFunctionWithName))));
}

NS_RETURNS_RETAINED id newLibraryWithSource(id device, SEL selector, NSString *source,
                                            MTLCompileOptions *options,
                                            NSError *__autoreleasing *error)
{
    const Meter meter;
    id library = libraryFromSource(device, selector, source, options, error);
    meter.addTo(&costsOfShaders[hashOf(QString::fromNSString(source).toUtf8())]);
    watchLibrary(library, source);
    return library;
}

NS_RETURNS_RETAINED id newLibraryWithData(id device, SEL selector, dispatch_data_t data,
                                          NSError *__autoreleasing *error)
{
    id library = libraryFromData(device, selector, data, error);
    // no source to tell it by; its content is as good
    const QByteArray hash = QCryptographicHash::hash(
            QByteArray::fromNSData(static_cast<NSData *>(data)), QCryptographicHash::Sha256);
    watchLibrary(library, QString::fromLatin1("compiled " + hash.toHex()).toNSString());
    return library;
}

NS_RETURNS_RETAINED id newRenderPipelineState(id device, SEL selector,
                                              MTLRenderPipelineDescriptor *descriptor,
                                              NSError *__autoreleasing *error)
{
    const PipelineLog::Id kind = note(descriptor);
    const Meter meter;
    id pipeline = pipelineFromDescriptor(device, selector, descriptor, error);
    meter.addTo(&costsOfPipelines[kind]);
    return pipeline;
}

} // namespace

bool PipelineLog::install(void *device)
{
    Class type = object_getClass((__bridge id)device);
    libraryFromSource = LibraryFromSource(putInFront(
            type, @selector(newLibraryWithSource:options:error:), IMP(newLibraryWithSource)));
    libraryFromData = LibraryFromData(
            putInFront(type, @selector(newLibraryWithData:error:), IMP(newLibraryWithData)));
    pipelineFromDescriptor = PipelineFromDescriptor(
            putInFront(type, @selector(newRenderPipelineStateWithDescriptor:error:),
                       IMP(newRenderPipelineState)));
    return libraryFromSource && libraryFromData && pipelineFromDescriptor;
}

const QMap<PipelineLog::Id, PipelineKind> &PipelineLog::kinds()
{
    return knownKinds;
}

const QMap<QByteArray, Costs> &PipelineLog::shaderCosts()
{
    return costsOfShaders;
}

const QMap<PipelineLog::Id, Costs> &PipelineLog::pipelineCosts()
{
    return costsOfPipelines;
}

QMap<PipelineLog::Id, int> PipelineLog::take()
{
    return std::exchange(requests, {});
}
