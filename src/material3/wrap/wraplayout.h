// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the layout of
// its Wrap, the render object RenderWrap (rendering/wrap.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "childlayout.h"

#include <QtQml/qqmlregistration.h>

namespace Material3 {

// What Wrap is but for the direction, which only QML tells (LayoutMirroring). Not for apps.
class WrapLayout : public ChildLayout
{
    Q_OBJECT
    Q_PROPERTY(qreal spacing READ spacing WRITE setSpacing NOTIFY spacingChanged FINAL)
    Q_PROPERTY(qreal runSpacing READ runSpacing WRITE setRunSpacing NOTIFY runSpacingChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    QML_ELEMENT

public:
    explicit WrapLayout(QQuickItem *parent = nullptr);

    qreal spacing() const { return m_spacing; }
    void setSpacing(qreal spacing);
    qreal runSpacing() const { return m_runSpacing; }
    void setRunSpacing(qreal spacing);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);

signals:
    void spacingChanged();
    void runSpacingChanged();
    void mirroredChanged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;

private:
    qreal m_spacing = 0;
    qreal m_runSpacing = 0;
    bool m_mirrored = false;
};

} // namespace Material3
