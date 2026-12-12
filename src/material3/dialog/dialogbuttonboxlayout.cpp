// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework (https://github.com/flutter/flutter), see
// dialogbuttonboxlayout.h.

#include "dialogbuttonboxlayout.h"

#include <QtCore/QMetaObject>
#include <QtCore/QVariant>

namespace Material3 {

DialogButtonBoxLayout::DialogButtonBoxLayout(QQuickItem *parent) : QQuickItem(parent)
{
    // The box gives its first button with the accept role the focus whenever it lays
    // itself out; inside a scope of its own that focus stays there until the item itself
    // is given the focus (see the header)
    setFlag(ItemIsFocusScope);
}

void DialogButtonBoxLayout::setBox(QQuickItem *box)
{
    if (m_box == box)
        return;
    if (m_box)
        disconnect(m_box, nullptr, this, nullptr);
    m_box = box;
    if (m_box) {
        // contentChildren changes with every insertion, removal and move, and the box
        // moves its buttons when it sorts them by their roles
        const QMetaObject *meta = m_box->metaObject();
        if (meta->indexOfSignal("contentChildrenChanged()") >= 0)
            connect(m_box, SIGNAL(contentChildrenChanged()), this, SLOT(rescan()));
        if (meta->indexOfSignal("countChanged()") >= 0)
            connect(m_box, SIGNAL(countChanged()), this, SLOT(rescan()));
    }
    emit boxChanged();
    rescan();
}

void DialogButtonBoxLayout::setSpacing(qreal spacing)
{
    if (m_spacing == spacing)
        return;
    m_spacing = spacing;
    emit spacingChanged();
    arrange();
}

void DialogButtonBoxLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit mirroredChanged();
    arrange();
}

void DialogButtonBoxLayout::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.width() != oldGeometry.width())
        arrange();
}

void DialogButtonBoxLayout::componentComplete()
{
    QQuickItem::componentComplete();
    rescan();
}

void DialogButtonBoxLayout::rescan()
{
    QList<QPointer<QQuickItem>> buttons;
    if (m_box) {
        const int count = m_box->property("count").toInt();
        buttons.reserve(count);
        for (int i = 0; i < count; ++i) {
            QQuickItem *item = nullptr;
            QMetaObject::invokeMethod(m_box, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                      Q_ARG(int, i));
            if (item)
                buttons.append(item);
        }
    }

    for (const QPointer<QQuickItem> &button : std::as_const(m_buttons)) {
        if (button && !buttons.contains(button))
            disconnect(button, nullptr, this, nullptr);
    }
    for (const QPointer<QQuickItem> &button : std::as_const(buttons)) {
        if (!m_buttons.contains(button)) {
            // the box of Qt Quick Controls sets the sizes of its buttons too (to the height
            // of the content, which is this item's); each is given its implicit size again
            connect(button, &QQuickItem::implicitWidthChanged, this,
                    &DialogButtonBoxLayout::arrange);
            connect(button, &QQuickItem::implicitHeightChanged, this,
                    &DialogButtonBoxLayout::arrange);
            connect(button, &QQuickItem::widthChanged, this, &DialogButtonBoxLayout::arrange);
            connect(button, &QQuickItem::heightChanged, this, &DialogButtonBoxLayout::arrange);
            connect(button, &QQuickItem::visibleChanged, this, &DialogButtonBoxLayout::arrange);
        }
    }
    m_buttons = buttons;
    // a button came or went while the buttons are placed: they are placed once more then
    m_rescanned = m_arranging;
    arrange();
}

void DialogButtonBoxLayout::arrange()
{
    // placing a button must not start this again
    if (m_arranging || !isComponentComplete())
        return;
    m_arranging = true;
    m_rescanned = false;

    // A button an app hides is none of the buttons. isVisible() is false below a hidden
    // parent too, whatever the button itself says, so while the box is not shown (in a
    // closed dialog) every button counts; they are told apart again when it is shown.
    const bool boxShown = isVisible();
    // A button tells its new size at once, and an app may answer by adding, removing or
    // deleting a button, which makes m_buttons anew: the loop goes over a copy, and the
    // buttons are held by guarded pointers
    const QList<QPointer<QQuickItem>> buttons = m_buttons;
    QList<QPointer<QQuickItem>> shown;
    shown.reserve(m_buttons.size());
    qreal widths = 0.0;
    qreal heights = 0.0;
    qreal maxHeight = 0.0;
    for (const QPointer<QQuickItem> &button : buttons) {
        if (!button || (boxShown && !button->isVisible()))
            continue;
        button->setSize(QSizeF(button->implicitWidth(), button->implicitHeight()));
        if (m_rescanned)
            return arrangeAgain();
        shown.append(button);
        widths += button->width();
        heights += button->height();
        maxHeight = qMax(maxHeight, button->height());
    }

    // flutter: widgets/overflow_bar.dart:520
    const qreal rowWidth = widths + m_spacing * qMax(0, int(shown.size()) - 1);
    // flutter: widgets/overflow_bar.dart:522
    const bool overflowing = rowWidth > width();

    // Assistive technology reads the items in the order of their stacking: the buttons
    // are stacked in the box's order, so that they are read as they stand
    for (qsizetype i = 1; i < shown.size(); ++i) {
        const QList<QQuickItem *> siblings = childItems();
        if (shown.at(i) && shown.at(i - 1) && shown.at(i)->parentItem() == this
            && shown.at(i - 1)->parentItem() == this
            && siblings.indexOf(shown.at(i)) < siblings.indexOf(shown.at(i - 1)))
            shown.at(i)->stackAfter(shown.at(i - 1));
    }

    if (overflowing) {
        // flutter: widgets/overflow_bar.dart:524-539, the alignment end, downwards, with
        // nothing between the buttons (dialog.dart:898-900)
        qreal y = 0.0;
        for (const QPointer<QQuickItem> &button : std::as_const(shown)) {
            if (m_rescanned || !button)
                return arrangeAgain();
            const qreal height = button->height();
            button->setPosition(QPointF(m_mirrored ? 0.0 : width() - button->width(), y));
            y += height;
        }
    } else {
        // flutter: widgets/overflow_bar.dart:543-578, MainAxisAlignment.end
        // (dialog.dart:896): the row ends at the end edge, and each button stands in the
        // middle of the height of the highest
        qreal x = m_mirrored ? rowWidth : width() - rowWidth;
        for (const QPointer<QQuickItem> &button : std::as_const(shown)) {
            if (m_rescanned || !button)
                return arrangeAgain();
            const qreal buttonWidth = button->width();
            if (m_mirrored)
                x -= buttonWidth;
            button->setPosition(QPointF(x, (maxHeight - button->height()) / 2));
            x += m_mirrored ? -m_spacing : buttonWidth + m_spacing;
        }
    }
    if (m_rescanned)
        return arrangeAgain();

    const bool rowWidthWas = m_rowWidth != rowWidth;
    const bool rowHeightWas = m_rowHeight != maxHeight;
    const bool columnHeightWas = m_columnHeight != heights;
    const bool overflowingWas = m_overflowing != overflowing;
    const bool buttonCountWas = m_buttonCount != shown.size();
    m_rowWidth = rowWidth;
    m_rowHeight = maxHeight;
    m_columnHeight = heights;
    m_overflowing = overflowing;
    m_buttonCount = int(shown.size());
    m_arranging = false;
    // the box may answer a new height with a new width, which is arranged for at once
    setImplicitSize(rowWidth, overflowing ? heights : maxHeight);

    if (rowWidthWas)
        emit rowWidthChanged();
    if (rowHeightWas)
        emit rowHeightChanged();
    if (columnHeightWas)
        emit columnHeightChanged();
    if (overflowingWas)
        emit overflowingChanged();
    if (buttonCountWas)
        emit buttonCountChanged();
}

// The buttons changed while they were being placed: from the start, with those of now
void DialogButtonBoxLayout::arrangeAgain()
{
    m_arranging = false;
    arrange();
}

void DialogButtonBoxLayout::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged)
        arrange();
}

} // namespace Material3
