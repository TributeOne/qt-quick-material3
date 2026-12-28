// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DataCell of its DataTable
// (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "datatablepart.h"
#include "tablelabel.h"

#include <QtQml/qqmlregistration.h>

namespace Material3 {

class DataRowFrame;

// The item that DataCell is, and nothing an app uses: the row places it and what is in it.
class DataCellFrame : public DataTablePart
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *content READ content WRITE setContent NOTIFY contentChanged FINAL)
    Q_PROPERTY(bool showEditIcon READ showsEditIcon WRITE setShowEditIcon
               NOTIFY showEditIconChanged FINAL)
    // The text, which the QML file draws
    Q_PROPERTY(QQuickItem *labelItem READ labelItem WRITE setLabelItem NOTIFY labelItemChanged
               FINAL)
    Q_PROPERTY(QQuickItem *editIconItem READ editIconItem NOTIFY editIconItemChanged FINAL)
    // Whether the table has a column for it that is shown
    Q_PROPERTY(bool placed READ isPlaced NOTIFY placedChanged FINAL)
    QML_ELEMENT

public:
    static constexpr qreal editIconSize = 18; // data_table.dart:1020

    explicit DataCellFrame(QQuickItem *parent = nullptr);

    QQuickItem *content() const { return m_label.content(); }
    void setContent(QQuickItem *content);
    bool showsEditIcon() const { return m_showEditIcon; }
    void setShowEditIcon(bool show);
    QQuickItem *labelItem() const { return m_label.text(); }
    void setLabelItem(QQuickItem *label);
    QQuickItem *editIconItem() const { return m_editIcon; }

    bool isInteractive() const override { return m_interactive; }
    bool takesLongPress(qreal x) const override
    {
        Q_UNUSED(x)
        return m_tellsLongPress;
    }
    bool tellsDoubleTap() const override { return m_tellsDoubleTap; }
    void setHovered(bool hovered) override;
    StateColors *stateColors() const override;
    void tap() override { emit tapped(); }
    void doubleTap() override { emit doubleTapped(); }
    void longPress() override { emit longPressed(); }
    void tapDown() override { emit pressed(); }
    void tapCancel() override { emit canceled(); }

    bool isPlaced() const { return m_placed; }
    // One without a place is hidden by the table
    void setPlaced(bool placed);

    // Without the paddings
    qreal wantedWidth() const { return m_label.wantedWidth() + iconWidth(); }
    qreal leastWidth() const { return m_label.leastWidth() + iconWidth(); }
    // Places what is in it, with the paddings on the left and on the right, and gives its height,
    // which is one between the two
    qreal layOut(qreal width, qreal left, qreal right, qreal minHeight, qreal maxHeight,
                 bool numeric, bool mirrored);

signals:
    void contentChanged();
    void showEditIconChanged();
    void editIconItemChanged();
    void placedChanged();
    void labelItemChanged();
    // The source's onTap, onDoubleTap, onLongPress, onTapDown and onTapCancel. A cell with a
    // handler for one of them takes the taps itself, and its row gets none of them.
    void tapped();
    void doubleTapped();
    void longPressed();
    void pressed();
    void canceled();

protected:
    void connectNotify(const QMetaMethod &signal) override;
    void componentComplete() override;
    QQuickItem *inkPlace() override;

private:
    DataRowFrame *row() const;
    qreal iconWidth() const { return m_showEditIcon ? editIconSize : 0; }
    void watch(QQuickItem *item);
    void makeEditIcon();

    TableLabel m_label;
    QPointer<QQuickItem> m_editIcon;
    bool m_showEditIcon = false;
    bool m_placed = true;
    bool m_interactive = false;
    bool m_tellsLongPress = false;
    bool m_tellsDoubleTap = false;
};

} // namespace Material3
