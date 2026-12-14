// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "childlayout.h"

#include <QtQml/qqmlregistration.h>

namespace Material3 {

// The source's OverflowBar (flutter: widgets/overflow_bar.dart) around its children, with the
// places of OverflowRow. Not for apps: the actions of a MaterialBanner.
//
// Its implicit width is that of the row. The children keep their sizes; one that is not visible
// has no place and is not counted, nor is one without a size, which a Repeater is.
class OverflowBarLayout : public ChildLayout
{
    Q_OBJECT
    Q_PROPERTY(qreal spacing READ spacing WRITE setSpacing NOTIFY spacingChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    // How many children are placed
    Q_PROPERTY(int shownCount READ shownCount NOTIFY shownCountChanged FINAL)
    QML_ELEMENT

public:
    explicit OverflowBarLayout(QQuickItem *parent = nullptr);

    qreal spacing() const { return m_spacing; }
    void setSpacing(qreal spacing);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    int shownCount() const { return m_shownCount; }

signals:
    void spacingChanged();
    void mirroredChanged();
    void shownCountChanged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;

private:
    qreal m_spacing = 0;
    bool m_mirrored = false;
    int m_shownCount = 0;
};

} // namespace Material3
