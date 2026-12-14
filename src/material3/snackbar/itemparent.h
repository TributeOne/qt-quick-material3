// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmllist.h>
#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

// An object that is no item and knows the item it is declared in, as a popup of Qt does: its
// parent, unless an app gives it another one. Nothing an app uses by itself: what SnackBarMessenger
// is made of. An item would do the same, but it would take a place in a layout and count among the
// children of a page.
class ItemParent : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuickItem *parent READ parentItem WRITE setParentItem NOTIFY parentChanged FINAL)
    // The objects declared in it, as an item has them
    Q_PROPERTY(QQmlListProperty<QObject> data READ data FINAL)
    Q_CLASSINFO("DefaultProperty", "data")
    QML_ELEMENT

public:
    explicit ItemParent(QObject *parent = nullptr);

    QQuickItem *parentItem() const { return m_parentItem; }
    void setParentItem(QQuickItem *item);
    QQmlListProperty<QObject> data() { return { this, &m_data }; }

signals:
    void parentChanged();

protected:
    void classBegin() override { }
    void componentComplete() override;

private:
    QPointer<QQuickItem> m_parentItem;
    QList<QObject *> m_data;
    bool m_given = false;
};

} // namespace Material3
