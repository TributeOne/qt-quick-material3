// SPDX-License-Identifier: BSD-3-Clause
#include "icons/icondata.h"

#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QtQml/QQmlComponent>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQuickControls2/QQuickStyle>
#include <QtCore/QTimer>

#if defined(Q_OS_IOS)
#  include "ios/refreshrate.h"
#endif

int main(int argc, char *argv[])
{
#if defined(Q_OS_IOS)
    // Up to 120 Hz on an iPhone that has it, as the original's apps run there; before the
    // application object, which creates Qt's display link (ios/refreshrate.mm)
    Gallery::requestHighRefreshRate();
#endif
    QGuiApplication app(argc, argv);
    // This project's style, and no fallback style on purpose: a control that is not ported
    // yet shows up as Qt's Basic one, which keeps visible what is missing. An app sets
    // QQuickStyle::setFallbackStyle("Material") here instead (README.md).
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
    // linked module, were found and are drawn with: one of each is put into the window,
    // out of sight, and after a moment the state of its shader effect is logged.
    if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0))) {
        auto *component = new QQmlComponent(&engine, &app);
        component->setData("import QtQuick\nimport Material3\n"
                           "Item { x: -1000; width: 64; height: 64\n"
                           "StateLayer { objectName: \"StateLayer\"; anchors.fill: parent\n"
                           "color: \"black\"; hovered: true }\n"
                           "ElevationShadow { objectName: \"ElevationShadow\"\n"
                           "anchors.fill: parent; color: \"black\"; elevation: 3 } }",
                           QUrl());
        auto *probe = qobject_cast<QQuickItem *>(component->create());
        if (!probe) {
            qWarning().noquote() << "Material3Gallery: shader effects"
                                 << component->errorString();
        } else {
            probe->setParentItem(window->contentItem());
            QTimer::singleShot(1000, probe, [probe] {
                static const QStringList states { QStringLiteral("compiled"),
                                                  QStringLiteral("not compiled"),
                                                  QStringLiteral("error") };
                QStringList report;
                const QList<QQuickItem *> items = probe->childItems();
                for (const QQuickItem *item : items) {
                    const QQuickItem *effect = item->childItems().value(0);
                    report += item->objectName() + QLatin1Char(' ')
                            + (effect ? states.value(effect->property("status").toInt())
                                              + effect->property("log").toString()
                                      : QStringLiteral("without an effect"));
                }
                qInfo().noquote() << "Material3Gallery: shader effects"
                                  << report.join(QLatin1String(", "));
                probe->deleteLater();
            });
        }
    }
    return app.exec();
}
