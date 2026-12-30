// SPDX-License-Identifier: BSD-3-Clause
#include "imageseed.h"

#include "imageseedcolor.h"

#include <QtQml/QQmlContext>
#include <QtQml/QQmlFile>
#include <QtQml/qqml.h>
#include <QtQml/qqmlinfo.h>
#include <QtGui/QImage>
#include <QtGui/QImageReader>
#include <QtCore/QPromise>
#include <QtCore/QThreadPool>

#include <utility>

namespace Material3 {

// material_color_utilities 0.13.0: lib/score/score.dart:70
static constexpr QColor defaultFallbackColor(0x42, 0x85, 0xF4);

ImageSeed::ImageSeed(QObject *parent)
    : QObject(parent)
    , m_fallbackColor(defaultFallbackColor)
{
    connect(&m_watcher, &QFutureWatcher<Result>::finished, this, &ImageSeed::take);
}

// Work that still waits for a thread is not begun
ImageSeed::~ImageSeed()
{
    m_watcher.cancel();
}

void ImageSeed::setSource(const QUrl &source)
{
    if (source == m_source)
        return;
    m_source = source;
    load();
    emit sourceChanged();
}

void ImageSeed::setFallbackColor(const QColor &fallbackColor)
{
    if (fallbackColor == m_fallbackColor)
        return;
    const QColor oldSeedColor = seedColor();
    m_fallbackColor = fallbackColor;
    emit fallbackColorChanged();
    if (seedColor() != oldSeedColor)
        emit seedColorChanged();
}

void ImageSeed::resetFallbackColor()
{
    setFallbackColor(defaultFallbackColor);
}

QColor ImageSeed::seedColor() const
{
    switch (m_outcome) {
    case NoColor:
        break;
    case OwnColor:
        return m_color;
    case Fallback:
        return m_fallbackColor;
    }
    return QColor();
}

ImageSeed::Result ImageSeed::compute(const QString &fileName, const QPromise<Result> &promise)
{
    QImageReader reader(fileName);
    // the source's decoder turns a photograph as its file says
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull())
        return { QColor(), reader.errorString() };
    if (promise.isCanceled())
        return {};
    return { imageSeedColor(image, QColor()), QString() };
}

void ImageSeed::load()
{
    // From here on the watcher tells nothing of the work before, not even what it had already
    // been told: setFuture() takes back its events.
    m_watcher.cancel();
    m_watcher.setFuture(QFuture<Result>());

    if (m_source.isEmpty()) {
        setState(Null, NoColor);
        return;
    }
    const QQmlContext *context = qmlContext(this);
    const QUrl url = context ? context->resolvedUrl(m_source) : m_source;
    if (!QQmlFile::isLocalFile(url)) {
        fail(QStringLiteral("Not a local file or a resource: %1").arg(url.toString()));
        return;
    }

    QPromise<Result> promise;
    m_watcher.setFuture(promise.future());
    QThreadPool::globalInstance()->start(
            [promise = std::move(promise),
             fileName = QQmlFile::urlToLocalFileOrQrc(url)]() mutable {
                promise.start();
                if (!promise.isCanceled())
                    promise.addResult(compute(fileName, promise));
                promise.finish();
            });
    // last: whoever hears it may set another source
    setState(Loading, m_outcome, m_color);
}

void ImageSeed::take()
{
    const QFuture<Result> future = m_watcher.future();
    // the empty future of an object without a source finishes too
    if (future.isCanceled() || future.resultCount() == 0)
        return;
    const Result result = future.result();
    if (!result.error.isEmpty())
        fail(QStringLiteral("Cannot read %1: %2").arg(m_source.toString(), result.error));
    else
        setState(Ready, result.color.isValid() ? OwnColor : Fallback, result.color);
}

void ImageSeed::fail(const QString &message)
{
    qmlWarning(this) << message;
    setState(Error, NoColor);
}

// Both values first, so that a binding on one signal reads values that fit together
void ImageSeed::setState(Status status, Outcome outcome, const QColor &color)
{
    const QColor oldSeedColor = seedColor();
    const Status oldStatus = std::exchange(m_status, status);
    m_outcome = outcome;
    m_color = color;
    const bool seedColorChanges = seedColor() != oldSeedColor;
    if (oldStatus != status)
        emit statusChanged();
    if (seedColorChanges)
        emit seedColorChanged();
}

} // namespace Material3
