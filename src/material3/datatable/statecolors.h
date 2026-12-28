// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the colors for the states of the rows of its DataTable
// (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>

namespace Material3 {

// The colors of a row for its states, the source's WidgetStateProperty<Color?>: the group
// DataTable.dataRowColor, DataTable.headingRowColor and DataRow.color.
//
//     dataRowColor.base: Theme.colorScheme.surfaceContainerLow
//     dataRowColor.selected: Theme.colorScheme.secondaryContainer
//
// base holds in every state that has no color of its own. A color that is not set, which each is
// by default and again with undefined, is the source's null: what is there without the group.
class StateColors : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QColor base MEMBER m_base RESET resetBase NOTIFY changed FINAL)
    // The fill of a row
    Q_PROPERTY(QColor selected MEMBER m_selected RESET resetSelected NOTIFY changed FINAL)
    Q_PROPERTY(QColor disabled MEMBER m_disabled RESET resetDisabled NOTIFY changed FINAL)
    // What is drawn below the fill while a mouse is over it, the keyboard is in it, or it is
    // pressed
    Q_PROPERTY(QColor hovered MEMBER m_hovered RESET resetHovered NOTIFY changed FINAL)
    Q_PROPERTY(QColor focused MEMBER m_focused RESET resetFocused NOTIFY changed FINAL)
    Q_PROPERTY(QColor pressed MEMBER m_pressed RESET resetPressed NOTIFY changed FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("A group of a DataTable or a DataRow")

public:
    explicit StateColors(QObject *parent = nullptr) : QObject(parent) { }

    void resetBase() { reset(m_base); }
    void resetSelected() { reset(m_selected); }
    void resetDisabled() { reset(m_disabled); }
    void resetHovered() { reset(m_hovered); }
    void resetFocused() { reset(m_focused); }
    void resetPressed() { reset(m_pressed); }

    // Whether the app has set any of them
    bool isSet() const
    {
        return m_base.isValid() || m_selected.isValid() || m_disabled.isValid()
                || m_hovered.isValid() || m_focused.isValid() || m_pressed.isValid();
    }
    // The color of a row's fill; not valid: none is given
    QColor fill(bool selected, bool disabled) const
    {
        if (selected && m_selected.isValid())
            return m_selected;
        if (disabled && m_disabled.isValid())
            return m_disabled;
        return m_base;
    }

signals:
    void changed();

private:
    void reset(QColor &color)
    {
        if (!color.isValid())
            return;
        // {} would be the first of Qt::GlobalColor, a white
        color = QColor();
        emit changed();
    }

    QColor m_base;
    QColor m_selected;
    QColor m_disabled;
    QColor m_hovered;
    QColor m_focused;
    QColor m_pressed;
};

} // namespace Material3
