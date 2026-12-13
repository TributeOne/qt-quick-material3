// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointF>

namespace Material3 {

// The containmentMask of an item that is not to be found under the pointer: it contains no
// point. The inside of the style's popups and tiles, and not an interface for apps.
//
//     containmentMask: control.closing ? noPointer : null
//
// Qt asks a mask at every press, move and hover that could reach its item, also while items are
// made and removed, when the engine may have no function of a QML object to call: "Exception
// occurred during compilation of function: contains(QPointF)" (Qt 6.11.3: qqmlvmemetaobject.cpp:
// 1222-1234). So this is no function in QML. An Item of no size would contain nothing either
// (qquickitem.cpp:8929-8931), but as a child of a popup it would be a part of its content.
class NoPointer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    Q_INVOKABLE bool contains(const QPointF &) const { return false; }
};

} // namespace Material3
