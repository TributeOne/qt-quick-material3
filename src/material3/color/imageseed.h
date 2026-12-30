// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QFutureWatcher>
#include <QtCore/QObject>
#include <QtCore/QPromise>
#include <QtCore/QString>
#include <QtCore/QUrl>

namespace Material3 {

// The seed color of an image as a QML type: what the source's ColorScheme.fromImageProvider
// computes a color scheme from (imageseedcolor.h). The source has one function from the image to
// the scheme; here Theme computes the scheme, so the type ends at the seed:
//
//     ImageSeed {
//         id: cover
//         source: "file:///music/cover.jpg"
//     }
//     Item {
//         Theme.colorSchemeSeed: cover.seedColor
//     }
//
// Local files and resources only (file: and qrc:, on Android assets: and content: too); any
// other URL is an error, and nothing is ever fetched from a network. An app with covers on a
// server gives it the file it has kept. A relative URL is resolved as Image.source is.
//
// The image is read and computed with on a thread of QThreadPool::globalInstance(). The colors
// are the source's for the same pixels; where Qt's decoder gives other pixels for a file than
// the source's, which a JPEG file leaves room for, the seed may differ a little.
class ImageSeed : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QColor fallbackColor READ fallbackColor WRITE setFallbackColor
               RESET resetFallbackColor NOTIFY fallbackColorChanged FINAL)
    Q_PROPERTY(QColor seedColor READ seedColor NOTIFY seedColorChanged FINAL)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged FINAL)
    QML_ELEMENT

public:
    // As Image.status
    enum Status {
        Null, // no source
        Ready, // seedColor is the one of source
        Loading, // the image is being read or computed with
        Error, // the image cannot be read; a warning says why
    };
    Q_ENUM(Status)

    explicit ImageSeed(QObject *parent = nullptr);
    ~ImageSeed() override;

    // Setting another one drops what is under way: its result never arrives. The same URL again
    // does nothing, also when the file has changed.
    QUrl source() const { return m_source; }
    void setSource(const QUrl &source);

    // What seedColor is for an image none of whose colors suits a color scheme, as a grey one.
    // Default: the source's, Google's blue #4285f4 (fallbackColorARGB, material_color_utilities
    // 0.13.0: lib/score/score.dart:70). "transparent" tells such an image from one that is
    // blue; as a seed it is black, since Theme.colorSchemeSeed does not look at the alpha.
    QColor fallbackColor() const { return m_fallbackColor; }
    void setFallbackColor(const QColor &fallbackColor);
    void resetFallbackColor();

    // The color for Theme.colorSchemeSeed. Not a valid color without a source and after an error,
    // which as a seed is none: the baseline scheme. While another source is Loading it is still
    // the one of the last, so that a theme goes from one image to the next without the baseline
    // scheme in between.
    QColor seedColor() const;
    Status status() const { return m_status; }

signals:
    void sourceChanged();
    void fallbackColorChanged();
    void seedColorChanged();
    void statusChanged();

private:
    // What the thread hands back
    struct Result
    {
        QColor color; // not valid: none suits
        QString error; // empty: the image was read
    };
    // What seedColor is
    enum Outcome {
        NoColor,
        OwnColor, // m_color
        Fallback,
    };

    static Result compute(const QString &fileName, const QPromise<Result> &promise);
    void load();
    void take();
    void fail(const QString &message);
    void setState(Status status, Outcome outcome, const QColor &color = QColor());

    QUrl m_source;
    QColor m_fallbackColor;
    QColor m_color;
    Outcome m_outcome = NoColor;
    Status m_status = Null;
    // Speaks of the work of the current source only, on this object's thread, and may go before
    // the work is done: the two share the state of the future and nothing of this object.
    QFutureWatcher<Result> m_watcher;
};

} // namespace Material3
