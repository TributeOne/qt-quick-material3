// SPDX-License-Identifier: BSD-3-Clause
#include "galleryscrollers.h"
#include "icons/icondata.h"

#include <QtGui/QGuiApplication>
#if defined(Q_OS_IOS)
#  include <QtGui/QClipboard>
#endif
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtQuickControls2/QQuickStyle>
#include <QtCore/QFile>

#if defined(Q_OS_IOS)
#  include "ios/refreshrate.h"
#endif

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 12, 2)
    // Before the QML engine, which then collects its garbage in one go. In steps, as Qt does
    // since 6.8, it can take the functions of an object that is still in use (QTBUG-152364,
    // docs/using.md). A value set from outside stays.
    if (!qEnvironmentVariableIsSet("QV4_GC_TIMELIMIT"))
        qputenv("QV4_GC_TIMELIMIT", "0");
#endif
#if defined(Q_OS_IOS)
    // Up to 120 Hz on an iPhone that has it, as the original's apps run there; before the
    // application object, which creates Qt's display link (ios/refreshrate.mm)
    Gallery::requestHighRefreshRate();
    // Letters and icons with gray edges, as the original draws them. Qt Quick smooths text with
    // the colored stripes of a pixel and takes gray by itself only with OpenGL ES, not with
    // Metal (Qt 6.11.3: scenegraph/qsgdefaultcontext.cpp). It has no other switch for it than
    // this variable, which its documentation does not name; a Qt that no longer knows it draws
    // the colored edges again, and nothing else changes. A value set from outside stays.
    if (!qEnvironmentVariableIsSet("QSG_DISTANCEFIELD_ANTIALIASING"))
        qputenv("QSG_DISTANCEFIELD_ANTIALIASING", "gray");
#endif
    // Before the application object as well (galleryscrollers.h)
    Gallery::GalleryScrollers::prepareApplication();
    // A MenuBar is drawn by the style, in its page, and is not Qt's bar of the system on macOS
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    QGuiApplication app(argc, argv);
#if defined(Q_OS_IOS)
    // Up to Qt 6.11.3 every text field reads the pasteboard when its content has changed, so
    // also when the app comes back after another app has copied something. iOS then asks
    // whether the app may paste, and the app stands still until the answer. Without the
    // clipboard's signals no field reads unasked; copy, cut and paste do not need them. The
    // app gets no QClipboard::dataChanged() either, which the gallery does not use. To be
    // removed with the Qt version that has the fix (QTBUG-149610, qtdeclarative 7d0a433a9d).
    QGuiApplication::clipboard()->blockSignals(true);
#endif
    // This project's style, and no fallback style on purpose: a control that is not ported
    // yet shows up as Qt's Basic one, which keeps visible what is missing. An app sets
    // QQuickStyle::setFallbackStyle("Material") here instead (docs/components.md).
    QQuickStyle::setStyle(QStringLiteral("Material3"));

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Material3Gallery", "Main");

    // One line that says which style runs: the style's name, the types the window is made
    // of (Main, then the style's ApplicationWindow, then Qt's class) and the window's color,
    // which is the style's. The proof that a static Qt found the statically linked style.
    if (const QObject *root = engine.rootObjects().value(0)) {
        QStringList types;
        for (const QMetaObject *type = root->metaObject(); type; type = type->superClass()) {
            types += QString::fromLatin1(type->className());
            if (!types.last().contains(QLatin1String("_QMLTYPE_")))
                break;
        }
        const auto *window = qobject_cast<const QQuickWindow *>(root);
        qInfo().noquote() << "Material3Gallery: style" << QQuickStyle::name() << "root"
                          << types.join(QLatin1String(" < ")) << "color"
                          << (window ? window->color().name() : QStringLiteral("none"));
    }
    // The families of the icon fonts as the font database reports them; "not loaded" for
    // a font, a resource of the statically linked module, that was not found.
    QStringList iconFonts;
    for (const QString &family : Material3::IconData::fontFamilies())
        iconFonts += family.isEmpty() ? QStringLiteral("not loaded") : family;
    qInfo().noquote() << "Material3Gallery: icon fonts" << iconFonts.join(QLatin1String(", "));

    // Whether the shaders of StateLayer and ElevationShadow, resources of the statically
    // linked module, are in the app: their files in the resources. (A shader effect's own
    // status says nothing here: with prebuilt shaders it does not report a compilation.)
    for (const char *file : { "ink/statelayer.frag.qsb", "shadow/elevationshadow.frag.qsb" }) {
        const QString path = QStringLiteral(":/qt/qml/Material3/") + QLatin1String(file);
        qInfo().noquote() << "Material3Gallery: shader" << path
                          << (QFile::exists(path) ? "present" : "missing");
    }

    return app.exec();
}
