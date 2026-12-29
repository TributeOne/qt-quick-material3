// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): a cell and a row of its DataTable as
// what takes a tap (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "ink/inkonneed.h"
#include "statecolors.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QCursor>
#include <QtCore/QPointer>

Q_MOC_INCLUDE("datatablelayout.h")

namespace Material3 {

class DataTableLayout;

// What a column, a row and a cell of a DataTable have in common, and nothing an app uses: the
// table they are in, and the DataTableButton that is made for one that reacts. Most cells do not,
// and a table has many.
class DataTablePart : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(Material3::DataTableLayout *table READ table NOTIFY tableChanged FINAL)
    // Whether a tap or a long press does something
    Q_PROPERTY(bool interactive READ isInteractive NOTIFY interactiveChanged FINAL)
    // Whether a mouse is over it, while it reacts; its button says so
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY hoveredChanged FINAL)
    // Whether something in it has the mouse for itself
    Q_PROPERTY(bool hoverTaken READ isHoverTaken NOTIFY hoverTakenChanged FINAL)
    Q_PROPERTY(bool tellsDoubleTap READ tellsDoubleTap NOTIFY interactiveChanged FINAL)
    // The colors the app gave for its states; null for none
    Q_PROPERTY(Material3::StateColors *stateColors READ stateColors NOTIFY stateColorsChanged FINAL)
    Q_PROPERTY(QQuickItem *buttonItem READ buttonItem NOTIFY buttonItemChanged FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("What the parts of a DataTable have in common")

public:
    explicit DataTablePart(QQuickItem *parent = nullptr);

    DataTableLayout *table() const;
    void setTable(DataTableLayout *table);
    virtual bool isInteractive() const = 0;
    virtual bool tellsDoubleTap() const { return false; }
    bool isHovered() const { return m_hovered; }
    virtual void setHovered(bool hovered);
    bool isHoverTaken() const { return m_hoverTaken; }
    void setHoverTaken(bool taken);
    virtual StateColors *stateColors() const { return nullptr; }
    QQuickItem *buttonItem() const { return m_button; }
    // What its button has drawn, null until it was needed
    QQuickItem *inkItem() const { return m_ink.ink(); }

    // Whether a press there may become a long one
    Q_INVOKABLE virtual bool takesLongPress(qreal x) const
    {
        Q_UNUSED(x)
        return false;
    }
    // What the button tells
    Q_INVOKABLE virtual void tap() { }
    // The first tap of two, told after all, unless the part has gone meanwhile or takes no input
    // any more
    Q_INVOKABLE void tapLate();
    Q_INVOKABLE virtual void doubleTap() { }
    Q_INVOKABLE virtual void longPress() { }
    Q_INVOKABLE virtual void tapDown() { }
    Q_INVOKABLE virtual void tapCancel() { }

signals:
    void tableChanged();
    void interactiveChanged();
    void hoveredChanged();
    void hoverTakenChanged();
    void stateColorsChanged();
    void buttonItemChanged();

protected:
    // The item in which the ink lies: the source paints all of it on the one Material below the
    // table, under the colors of the rows
    virtual QQuickItem *inkPlace() = 0;
    virtual void tableWillChange() { }
    void componentComplete() override;
    // The table lays itself out anew
    void layoutChanged();
    Qt::CursorShape mouseCursor() const { return cursor().shape(); }

private slots:
    void makeButton();

private:
    QPointer<DataTableLayout> m_table;
    QPointer<QQuickItem> m_button;
    bool m_hovered = false;
    bool m_hoverTaken = false;
    // goes before the items it asks
    InkOnNeed m_ink;
};

} // namespace Material3
