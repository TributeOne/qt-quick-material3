// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the layout of its chips, the render object
// _RenderChip (chip.dart), inside the Ink of its RawChip (ink_decoration.dart), with the
// label padding of the filter chip's Material 3 defaults
// (generated/filter_chip_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: C is chip.dart, FCD generated/filter_chip_defaults_m3.g.dart, ID
// ink_decoration.dart, BO flutter: painting/borders.dart.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

#include <limits>

namespace Material3 {

// The layout of a chip: how large its container is and where the label, the slot of the
// avatar with the check mark and the slot of the delete icon stand in it. A helper of
// RawChip (ChipContent.qml), not an interface for apps.
//
// The rules are those of _RenderChip._computeSizes and performLayout (C:1927-1968,
// 1971-2071), as a function of numbers: compute(). The object around it is what QML binds
// to; it computes again whenever an input changes, and each result tells of its own changes
// only.
//
// Everything is in the coordinates of the container, the chip's Material. The render object
// lies 1 inside it on every side: the RawChip paints its fill and its side with an Ink
// (C:1413-1417), and an Ink is a Padding of its decoration's padding (ID:263-270, 321-324),
// which is the width of the shape's side (flutter: painting/shape_decoration.dart:178,
// BO:303, 666), 1 also where the side is transparent (BO:71).
//
// The slots are squares of the content's height, which is the label's line where that is
// higher than what the chip's height of 32 leaves (C:1861-1862, 1875-1877, 1931-1934). A
// slot takes the share of its width that its drawer gives it, and its box, always whole,
// slides in from its end of the chip (C:1864-1868, 1879-1882, 2030, 2047). The slot of the
// avatar is there for an avatar and for the check mark; without both it has no width.
//
// A chip without a label (hasLabel false, a chip whose text is empty) is a deviation: the
// source lays the label's padding around an empty label as around any (C:1946-1948). Here it
// has no label's box. While its delete icon does not show, its container is a square as high
// as the source's container, or as wide as the room where that is less, and the box of the
// avatar's slot lies in its middle, whatever the drawer and the direction: the padding adds
// nothing to the width, and the check mark of a chip without an avatar does not widen it.
// While the delete icon shows it is no square: the slots lie side by side between the
// paddings, as the source lays them out.
//
// The delete button is where a tap is the delete icon's and not the chip's: a strip at the
// chip's end, as high as the chip, whatever the height of the tap (C:1886-1909, 2377-2414):
// deleteButtonFor().
class ChipLayout : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal labelWidth MEMBER m_labelWidth WRITE setLabelWidth NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal labelHeight MEMBER m_labelHeight WRITE setLabelHeight
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool hasLabel MEMBER m_hasLabel WRITE setHasLabel NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal availableWidth MEMBER m_availableWidth WRITE setAvailableWidth
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool hasAvatar MEMBER m_hasAvatar WRITE setHasAvatar NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool showCheckmark MEMBER m_showCheckmark WRITE setShowCheckmark
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal avatarDrawer MEMBER m_avatarDrawer WRITE setAvatarDrawer
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal deleteDrawer MEMBER m_deleteDrawer WRITE setDeleteDrawer
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal leftPadding MEMBER m_leftPadding WRITE setLeftPadding
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal topPadding MEMBER m_topPadding WRITE setTopPadding NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal rightPadding MEMBER m_rightPadding WRITE setRightPadding
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal bottomPadding MEMBER m_bottomPadding WRITE setBottomPadding
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal fontSizeRatio MEMBER m_fontSizeRatio WRITE setFontSizeRatio
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal densityDy MEMBER m_densityDy WRITE setDensityDy NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool mirrored MEMBER m_mirrored WRITE setMirrored NOTIFY inputChanged FINAL)

    Q_PROPERTY(qreal implicitWidth READ implicitWidth NOTIFY implicitWidthChanged FINAL)
    Q_PROPERTY(qreal implicitHeight READ implicitHeight NOTIFY implicitHeightChanged FINAL)
    Q_PROPERTY(qreal contentSize READ contentSize NOTIFY contentSizeChanged FINAL)
    Q_PROPERTY(qreal labelX READ labelX NOTIFY labelXChanged FINAL)
    Q_PROPERTY(qreal labelY READ labelY NOTIFY labelYChanged FINAL)
    Q_PROPERTY(qreal labelRoom READ labelRoom NOTIFY labelRoomChanged FINAL)
    Q_PROPERTY(qreal avatarX READ avatarX NOTIFY avatarXChanged FINAL)
    Q_PROPERTY(qreal avatarY READ avatarY NOTIFY avatarYChanged FINAL)
    Q_PROPERTY(qreal checkmarkX READ checkmarkX NOTIFY checkmarkXChanged FINAL)
    Q_PROPERTY(qreal checkmarkY READ checkmarkY NOTIFY checkmarkYChanged FINAL)
    Q_PROPERTY(qreal checkmarkSize READ checkmarkSize NOTIFY checkmarkSizeChanged FINAL)
    Q_PROPERTY(qreal deleteX READ deleteX NOTIFY deleteXChanged FINAL)
    Q_PROPERTY(qreal deleteY READ deleteY NOTIFY deleteYChanged FINAL)
    Q_PROPERTY(qreal deleteButtonX READ deleteButtonX NOTIFY deleteButtonXChanged FINAL)
    Q_PROPERTY(qreal deleteButtonWidth READ deleteButtonWidth NOTIFY deleteButtonWidthChanged
               FINAL)
    QML_ELEMENT

public:
    static constexpr qreal chipHeight = 32.0; // _kChipHeight (C:38)
    // The width of the shape's side, the padding of the Ink (see above): BorderSide.width
    // (BO:71)
    static constexpr qreal sideWidth = 1.0;
    // The check mark's square in the slot of the avatar: 0.75 of its height, 0.125 in
    // (C:2167-2170)
    static constexpr qreal checkmarkShare = 0.75;

    // What the layout is computed from. The defaults are those of the filter chip.
    struct Input
    {
        // The label as one line: the width it wants and its line's height
        qreal labelWidth = 0.0;
        qreal labelHeight = 0.0;
        // Whether there is a label at all: a chip whose text is empty has none (see above)
        bool hasLabel = true;
        // The width the container may have at most; the label gets what is left of it
        // (C:1844-1854)
        qreal maximumWidth = std::numeric_limits<qreal>::infinity();

        // showAvatar and showCheckmark of the source's theme (C:1448-1449)
        bool hasAvatar = false;
        bool showCheckmark = true; // FCD:14
        // The values of the two drawers, 0 to 1 (ChipMotion)
        qreal avatarDrawer = 0.0;
        qreal deleteDrawer = 0.0;

        // padding (FCD:100)
        qreal leftPadding = 8.0;
        qreal topPadding = 8.0;
        qreal rightPadding = 8.0;
        qreal bottomPadding = 8.0;
        // labelPadding, to the left and the right of the label (FCD:115); see
        // labelPaddingFor()
        qreal labelPadding = 8.0;
        // VisualDensity.baseSizeAdjustment.dy; half of it changes the height (C:1947)
        qreal densityDy = 0.0;
        // TextDirection.rtl
        bool mirrored = false;
    };

    struct Geometry
    {
        // The container
        qreal width = 0.0;
        qreal height = 0.0;
        // The height of the content and the side of the slots' squares (C:1931-1934)
        qreal contentSize = 0.0;
        // The line of the label
        qreal labelX = 0.0;
        qreal labelY = 0.0;
        qreal labelWidth = 0.0;
        // The box of the avatar's slot, a square of contentSize, and the width the slot
        // takes of the chip
        qreal avatarX = 0.0;
        qreal avatarY = 0.0;
        qreal avatarWidth = 0.0;
        // The square the check mark is drawn in (C:2166-2171)
        qreal checkmarkX = 0.0;
        qreal checkmarkY = 0.0;
        qreal checkmarkSize = 0.0;
        // The same of the delete icon's slot
        qreal deleteX = 0.0;
        qreal deleteY = 0.0;
        qreal deleteWidth = 0.0;
    };

    // The strip of the container in which a tap is the delete button's
    struct DeleteButton
    {
        qreal x = 0.0;
        qreal width = 0.0;
    };

    // labelPadding of the defaults (FCD:111-119): 8 to each side of the label, 4 at twice
    // the font size and above, and between them by the ratio; fontSizeRatio is the scaled
    // font size by 14
    static qreal labelPaddingFor(qreal fontSizeRatio);
    // _RenderChip._computeSizes and performLayout (C:1927-1968, 1971-2071)
    static Geometry compute(const Input &input);
    // _hitIsOnDeleteIcon (C:2377-2414) inside the render object (C:1886-1889), in a
    // container of containerWidth: the end of the width inside the padding, as wide as the
    // label's padding and the slot, at most 24 from the slot's middle and less than half of
    // that width, and the padding after it. It does not ask whether the chip can be deleted:
    // where it cannot, nothing is there to take the tap (C:1898-1908).
    static DeleteButton deleteButtonFor(const Input &input, qreal containerWidth);

    explicit ChipLayout(QObject *parent = nullptr);

    void setLabelWidth(qreal value) { set(m_labelWidth, value); }
    void setLabelHeight(qreal value) { set(m_labelHeight, value); }
    void setHasLabel(bool value) { set(m_hasLabel, value); }
    void setAvailableWidth(qreal value) { set(m_availableWidth, value); }
    void setHasAvatar(bool value) { set(m_hasAvatar, value); }
    void setShowCheckmark(bool value) { set(m_showCheckmark, value); }
    void setAvatarDrawer(qreal value) { set(m_avatarDrawer, value); }
    void setDeleteDrawer(qreal value) { set(m_deleteDrawer, value); }
    void setLeftPadding(qreal value) { set(m_leftPadding, value); }
    void setTopPadding(qreal value) { set(m_topPadding, value); }
    void setRightPadding(qreal value) { set(m_rightPadding, value); }
    void setBottomPadding(qreal value) { set(m_bottomPadding, value); }
    // The label's scaled font size by 14, for the label's padding (labelPaddingFor())
    void setFontSizeRatio(qreal value) { set(m_fontSizeRatio, value); }
    void setDensityDy(qreal value) { set(m_densityDy, value); }
    void setMirrored(bool value) { set(m_mirrored, value); }

    // The size the container wants, whatever room it has
    qreal implicitWidth() const { return m_implicitWidth; }
    qreal implicitHeight() const { return m_geometry.height; }
    qreal contentSize() const { return m_geometry.contentSize; }
    qreal labelX() const { return m_geometry.labelX; }
    qreal labelY() const { return m_geometry.labelY; }
    // The width the label has in availableWidth
    qreal labelRoom() const { return m_geometry.labelWidth; }
    qreal avatarX() const { return m_geometry.avatarX; }
    qreal avatarY() const { return m_geometry.avatarY; }
    qreal checkmarkX() const { return m_geometry.checkmarkX; }
    qreal checkmarkY() const { return m_geometry.checkmarkY; }
    qreal checkmarkSize() const { return m_geometry.checkmarkSize; }
    qreal deleteX() const { return m_geometry.deleteX; }
    qreal deleteY() const { return m_geometry.deleteY; }
    // The delete button in the container as wide as it is in availableWidth: a container
    // is never wider than it wants to be (chip.dart:1480-1483)
    qreal deleteButtonX() const { return m_deleteButton.x; }
    qreal deleteButtonWidth() const { return m_deleteButton.width; }

signals:
    void inputChanged();
    void implicitWidthChanged();
    void implicitHeightChanged();
    void contentSizeChanged();
    void labelXChanged();
    void labelYChanged();
    void labelRoomChanged();
    void avatarXChanged();
    void avatarYChanged();
    void checkmarkXChanged();
    void checkmarkYChanged();
    void checkmarkSizeChanged();
    void deleteXChanged();
    void deleteYChanged();
    void deleteButtonXChanged();
    void deleteButtonWidthChanged();

private:
    template<typename T>
    void set(T &member, const T &value)
    {
        if (member == value)
            return;
        member = value;
        emit inputChanged();
        update();
    }
    void update();

    qreal m_labelWidth = 0.0;
    qreal m_labelHeight = 0.0;
    bool m_hasLabel = true;
    qreal m_availableWidth = Input().maximumWidth;
    bool m_hasAvatar = false;
    bool m_showCheckmark = Input().showCheckmark;
    qreal m_avatarDrawer = 0.0;
    qreal m_deleteDrawer = 0.0;
    qreal m_leftPadding = Input().leftPadding;
    qreal m_topPadding = Input().topPadding;
    qreal m_rightPadding = Input().rightPadding;
    qreal m_bottomPadding = Input().bottomPadding;
    qreal m_fontSizeRatio = 1.0;
    qreal m_densityDy = 0.0;
    bool m_mirrored = false;

    qreal m_implicitWidth = 0.0;
    Geometry m_geometry;
    DeleteButton m_deleteButton;
};

} // namespace Material3
