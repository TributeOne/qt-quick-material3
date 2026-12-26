// SPDX-License-Identifier: BSD-3-Clause
// Prints the token singletons of the module as JSON, one object per singleton with its
// properties, and the geometry of the styles of the text theme: what the library exposes,
// for check_tokens.py to compare with the source. Built with the tests only.
#include "elevation/elevations.h"
#include "motion/durations.h"
#include "motion/easings.h"
#include "shape/shapes.h"
#include "spring/springs.h"
#include "state/statelayers.h"
#include "theme/theme.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QGuiApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QMetaProperty>

#include <cstdio>

// The properties are read through the meta-object, as QML reads them, so that a property
// that is added is printed without a change here.
static QJsonObject properties(const QObject &object)
{
    QJsonObject result;
    const QMetaObject *type = object.metaObject();
    for (int i = type->propertyOffset(); i < type->propertyCount(); ++i) {
        const QMetaProperty property = type->property(i);
        const QVariant value = property.read(&object);
        if (value.metaType() == QMetaType::fromType<QList<qreal>>()) {
            QJsonArray numbers;
            for (qreal number : value.value<QList<qreal>>())
                numbers.append(number);
            result.insert(QLatin1StringView(property.name()), numbers);
        } else if (value.metaType() == QMetaType::fromType<Material3::SpringDescription>()) {
            const auto spring = value.value<Material3::SpringDescription>();
            result.insert(QLatin1StringView(property.name()),
                          QJsonObject { { QStringLiteral("mass"), spring.mass() },
                                        { QStringLiteral("stiffness"), spring.stiffness() },
                                        { QStringLiteral("damping"), spring.damping() } });
        } else {
            result.insert(QLatin1StringView(property.name()), QJsonValue::fromVariant(value));
        }
    }
    return result;
}

// The styles of the text theme, read through the meta-object as well: the numbers of the
// source that a style keeps. They are the same on every platform and in every color.
static QJsonObject textTheme()
{
    const Material3::TextTheme theme = Material3::Typography::textTheme(
            Material3::Theme::Android, Material3::ColorScheme::light());
    QJsonObject result;
    const QMetaObject &type = Material3::TextTheme::staticMetaObject;
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i) {
        const auto style = type.property(i).readOnGadget(&theme).value<Material3::TextStyle>();
        result.insert(QLatin1StringView(type.property(i).name()),
                      QJsonObject { { QStringLiteral("fontSize"), style.fontSize() },
                                    { QStringLiteral("fontWeight"), style.fontWeight() },
                                    { QStringLiteral("letterSpacing"), style.letterSpacing() },
                                    { QStringLiteral("lineHeight"), style.lineHeight() } });
    }
    return result;
}

int main(int argc, char **argv)
{
    // A text style holds a font, which needs the application; it never shows a window
    qputenv("QT_QPA_PLATFORM", "offscreen");
    const QGuiApplication app(argc, argv);
    const QJsonObject all {
        { QStringLiteral("Durations"), properties(Material3::Durations()) },
        { QStringLiteral("Easings"), properties(Material3::Easings()) },
        { QStringLiteral("Springs"), properties(Material3::Springs()) },
        { QStringLiteral("Shapes"), properties(Material3::Shapes()) },
        { QStringLiteral("Elevations"), properties(Material3::Elevations()) },
        { QStringLiteral("StateLayers"), properties(Material3::StateLayers()) },
        { QStringLiteral("TextTheme"), textTheme() },
    };
    std::fputs(QJsonDocument(all).toJson().constData(), stdout);
    return 0;
}
