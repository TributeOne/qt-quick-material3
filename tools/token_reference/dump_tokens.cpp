// SPDX-License-Identifier: BSD-3-Clause
// Prints the token singletons of the module as JSON, one object per singleton with its
// properties: what the library exposes, for check_tokens.py to compare with the source.
// Built with the tests only.
#include "elevation/elevations.h"
#include "motion/durations.h"
#include "motion/easings.h"
#include "shape/shapes.h"
#include "spring/springs.h"
#include "state/statelayers.h"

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

int main()
{
    const QJsonObject all {
        { QStringLiteral("Durations"), properties(Material3::Durations()) },
        { QStringLiteral("Easings"), properties(Material3::Easings()) },
        { QStringLiteral("Springs"), properties(Material3::Springs()) },
        { QStringLiteral("Shapes"), properties(Material3::Shapes()) },
        { QStringLiteral("Elevations"), properties(Material3::Elevations()) },
        { QStringLiteral("StateLayers"), properties(Material3::StateLayers()) },
    };
    std::fputs(QJsonDocument(all).toJson().constData(), stdout);
    return 0;
}
