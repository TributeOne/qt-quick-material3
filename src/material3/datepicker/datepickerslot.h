// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what dayBuilder and weekdayBuilder of its
// CalendarDatePicker are given (calendar_date_picker.dart:74-126).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/QQmlComponent>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>
#include <QtCore/QVariantMap>

namespace Material3 {

// The place of an item that an app gives for a day or a weekday (CalendarDatePicker.dayDelegate,
// weekdayDelegate), and nothing an app uses. The item is made from the component, as large as this
// place, and gets of the values those that it has properties for, required ones too: day,
// selected, ... An item with a property child is given what the picker itself shows there (shown),
// which becomes the lowest one of its children; without one that is not shown.
class DatePickerSlot : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQmlComponent *component READ component WRITE setComponent NOTIFY componentChanged
               FINAL)
    Q_PROPERTY(QVariantMap values READ values WRITE setValues NOTIFY valuesChanged FINAL)
    Q_PROPERTY(QQuickItem *shown READ shown WRITE setShown NOTIFY shownChanged FINAL)
    // The app's item, and whether it has taken what the picker shows
    Q_PROPERTY(QQuickItem *item READ item NOTIFY itemChanged FINAL)
    Q_PROPERTY(bool takesShown READ takesShown NOTIFY itemChanged FINAL)
    QML_ELEMENT

public:
    using QQuickItem::QQuickItem;
    ~DatePickerSlot() override;

    QQmlComponent *component() const { return m_component; }
    void setComponent(QQmlComponent *component);
    QVariantMap values() const { return m_values; }
    void setValues(const QVariantMap &values);
    QQuickItem *shown() const { return m_shown; }
    void setShown(QQuickItem *shown);
    QQuickItem *item() const { return m_item; }
    bool takesShown() const { return m_takesShown; }

signals:
    void componentChanged();
    void valuesChanged();
    void shownChanged();
    void itemChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void make();
    void place();
    void giveBack();

    QPointer<QQmlComponent> m_component;
    QVariantMap m_values;
    QPointer<QQuickItem> m_shown;
    // Where that is without the app's item
    QPointer<QQuickItem> m_home;
    QPointer<QQuickItem> m_item;
    bool m_takesShown = false;
};

} // namespace Material3
