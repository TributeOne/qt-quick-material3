// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework (https://github.com/flutter/flutter): the layout of
// its OverflowBar, the render object _RenderOverflowBar (widgets/overflow_bar.dart), as
// the Material library's AlertDialog uses it for its actions (the package material_ui
// 1.14.0, https://github.com/flutter/packages, dialog.dart:909-916). The framework's lines
// were read at 3.41.7, not at the pinned 3.47.9.
// Copyright 2014 The Flutter Authors. Copyright 2013 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QPointer>

namespace Material3 {

// The inside of the style's DialogButtonBox, its contentItem, and nothing an app uses: it
// may change with DialogButtonBox.qml at any time. It places the buttons of the box the way
// the source's AlertDialog places its actions:
//
// - in a row at the end edge, in the order the box has them, with the spacing between
//   them, each centered on the height of the highest (flutter:
//   widgets/overflow_bar.dart:543-578, with MainAxisAlignment.end, dialog.dart:910);
// - or, when the row is wider than the item, all of them below each other, the first on
//   top, each at the end edge, with nothing between them (flutter:
//   widgets/overflow_bar.dart:520-539, with OverflowBarAlignment.end,
//   VerticalDirection.down and the overflow spacing 0, dialog.dart:912-914).
// Where each one stands is computed by OverflowRow (wrap/overflowrow.h).
//
// The end edge is the right one, and the left one when mirrored. Every button has its
// implicit size, as the source's buttons size themselves (flutter:
// widgets/overflow_bar.dart:506); the box of Qt Quick Controls would give them other
// sizes. A button that is not visible is none of the buttons. The item's implicit
// height is the height of the row or of the column; rowWidth is the width the row needs,
// rowHeight and columnHeight the heights of the row and of the column. Those three do not
// depend on the item's width, so that a dialog can tell the height of its buttons at a
// width before the item has it (see DialogButtonBox.implicitHeightAt()).
//
// The item is a focus scope. Qt's box gives its first button with the accept role the
// focus (focus: true) each time it lays itself out, shows itself or is completed
// (QQuickDialogButtonBoxPrivate::updateFocus() in qquickdialogbuttonbox.cpp of
// qtdeclarative 6.11.3), which in the dialog's scope would be the active focus: Space,
// Return and Enter would accept a dialog that has just opened. The source's route keeps
// the focus on its own scope and no button has it until Tab brings it there (flutter
// 3.47.9: widgets/routes.dart:1136-1138). Inside this scope the button's focus is only
// its focus within the scope, and a button gets the active focus when the keyboard or a
// click gives it, as every item in a scope does. Tab goes through the buttons as before.
//
// Left out of the source's OverflowBar: the other alignments and the other overflow
// direction, which the source's dialog can be given and this one cannot, and the upper
// limit of a button's width (flutter: widgets/overflow_bar.dart:506), so a button wider
// than the box is not made narrower.
class DialogButtonBoxLayout : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *box READ box WRITE setBox NOTIFY boxChanged FINAL)
    Q_PROPERTY(qreal spacing READ spacing WRITE setSpacing NOTIFY spacingChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    Q_PROPERTY(qreal rowWidth READ rowWidth NOTIFY rowWidthChanged FINAL)
    Q_PROPERTY(qreal rowHeight READ rowHeight NOTIFY rowHeightChanged FINAL)
    Q_PROPERTY(qreal columnHeight READ columnHeight NOTIFY columnHeightChanged FINAL)
    Q_PROPERTY(bool overflowing READ isOverflowing NOTIFY overflowingChanged FINAL)
    Q_PROPERTY(int buttonCount READ buttonCount NOTIFY buttonCountChanged FINAL)
    QML_ELEMENT

public:
    explicit DialogButtonBoxLayout(QQuickItem *parent = nullptr);

    // The box: a Container of Qt Quick Controls, whose class is not public. Its buttons
    // are read in its own order, through count and itemAt().
    QQuickItem *box() const { return m_box; }
    void setBox(QQuickItem *box);

    // The space between two buttons of the row (dialog.dart:899, 911)
    qreal spacing() const { return m_spacing; }
    void setSpacing(qreal spacing);

    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);

    // The widths of the buttons and the spacing between them (flutter:
    // widgets/overflow_bar.dart:520)
    qreal rowWidth() const { return m_rowWidth; }
    // The height of the highest button: the row's height (flutter:
    // widgets/overflow_bar.dart:545)
    qreal rowHeight() const { return m_rowHeight; }
    // The heights of the buttons together: the column's height (flutter:
    // widgets/overflow_bar.dart:539, with the overflow spacing 0)
    qreal columnHeight() const { return m_columnHeight; }
    // Whether the buttons are below each other
    bool isOverflowing() const { return m_overflowing; }
    // How many buttons are placed: those that are visible, and all of them while the box
    // is not shown
    int buttonCount() const { return m_buttonCount; }

signals:
    void boxChanged();
    void spacingChanged();
    void mirroredChanged();
    void rowWidthChanged();
    void rowHeightChanged();
    void columnHeightChanged();
    void overflowingChanged();
    void buttonCountChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private slots:
    void rescan();
    void arrange();

private:
    void arrangeAgain();

    QPointer<QQuickItem> m_box;
    QList<QPointer<QQuickItem>> m_buttons;
    qreal m_spacing = 0.0;
    bool m_mirrored = false;
    qreal m_rowWidth = 0.0;
    qreal m_rowHeight = 0.0;
    qreal m_columnHeight = 0.0;
    bool m_overflowing = false;
    int m_buttonCount = 0;
    bool m_arranging = false;
    // The buttons changed while they were being placed
    bool m_rescanned = false;
};

} // namespace Material3
