// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ExpansionPanelList (expansion_panel.dart) with the
// MergeableMaterial it is made of (mergeable_material.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: EP is expansion_panel.dart, MM mergeable_material.dart.

#pragma once

#include "expansionpanelmotion.h"
#include "mergeablematerial.h"
#include "motion/motionclock.h"
#include "wrap/childlayout.h"

#include <QtQml/QQmlComponent>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QList>
#include <QtCore/QPointer>
#include <QtCore/QVariant>

namespace Material3 {

class ExpansionPanelFrame;

// The item that ExpansionPanelList is, and nothing an app uses: it places the panels among its
// children one below the other, parts and merges them, and has the state with radio.
//
// What moves belongs to the place in the list and not to the panel, as in the source, whose keys
// count the places (EP:462): when a panel in the middle goes, the ones after it move up into the
// state of the place before them and go from there to their own.
//
// All panels have one clock (motion/motionclock.h), and a list at rest has none. A change is
// shown at once, without a clock, before the list was drawn for the first time or again after it
// was hidden, where nobody sees the list (motion/itemseen.h), and in the delegate of a view with
// reuseItems that the view gives to another index: it is another row then. Whether somebody sees
// it is asked when the change comes, and never on the way: a window that is covered for a moment
// ends no motion. Everything else is laid out before the next frame, as ChildLayout does it.
class ExpansionPanelsLayout : public ChildLayout, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration
               NOTIFY animationDurationChanged FINAL)
    Q_PROPERTY(qreal expandedHeaderTopPadding READ expandedHeaderTopPadding
               WRITE setExpandedHeaderTopPadding NOTIFY expandedHeaderPaddingChanged FINAL)
    Q_PROPERTY(qreal expandedHeaderLeftPadding READ expandedHeaderLeftPadding
               WRITE setExpandedHeaderLeftPadding NOTIFY expandedHeaderPaddingChanged FINAL)
    Q_PROPERTY(qreal expandedHeaderRightPadding READ expandedHeaderRightPadding
               WRITE setExpandedHeaderRightPadding NOTIFY expandedHeaderPaddingChanged FINAL)
    Q_PROPERTY(qreal expandedHeaderBottomPadding READ expandedHeaderBottomPadding
               WRITE setExpandedHeaderBottomPadding NOTIFY expandedHeaderPaddingChanged FINAL)
    Q_PROPERTY(QColor dividerColor READ dividerColor WRITE setDividerColor
               NOTIFY dividerColorChanged FINAL)
    Q_PROPERTY(qreal elevation READ elevation WRITE setElevation NOTIFY elevationChanged FINAL)
    Q_PROPERTY(QColor expandIconColor READ expandIconColor WRITE setExpandIconColor
               NOTIFY expandIconColorChanged FINAL)
    Q_PROPERTY(qreal materialGapSize READ materialGapSize WRITE setMaterialGapSize
               NOTIFY materialGapSizeChanged FINAL)
    Q_PROPERTY(bool expandable READ isExpandable WRITE setExpandable NOTIFY expandableChanged
               FINAL)
    Q_PROPERTY(bool radio READ isRadio WRITE setRadio NOTIFY radioChanged FINAL)
    Q_PROPERTY(QVariant initialOpenPanelValue READ initialOpenPanelValue
               WRITE setInitialOpenPanelValue NOTIFY initialOpenPanelValueChanged FINAL)
    // The shadow of one piece of material, which the list makes for each
    Q_PROPERTY(QQmlComponent *shadow READ shadow WRITE setShadow NOTIFY shadowChanged FINAL)
    QML_ELEMENT

public:
    explicit ExpansionPanelsLayout(QQuickItem *parent = nullptr);

    int animationDuration() const { return m_animationDuration; }
    void setAnimationDuration(int milliseconds);
    qreal expandedHeaderTopPadding() const { return m_headerPadding.top(); }
    void setExpandedHeaderTopPadding(qreal padding);
    qreal expandedHeaderLeftPadding() const { return m_headerPadding.left(); }
    void setExpandedHeaderLeftPadding(qreal padding);
    qreal expandedHeaderRightPadding() const { return m_headerPadding.right(); }
    void setExpandedHeaderRightPadding(qreal padding);
    qreal expandedHeaderBottomPadding() const { return m_headerPadding.bottom(); }
    void setExpandedHeaderBottomPadding(qreal padding);
    QColor dividerColor() const { return m_dividerColor; }
    void setDividerColor(const QColor &color);
    qreal elevation() const { return m_elevation; }
    void setElevation(qreal elevation);
    QColor expandIconColor() const { return m_expandIconColor; }
    void setExpandIconColor(const QColor &color);
    qreal materialGapSize() const { return m_gapSize; }
    void setMaterialGapSize(qreal size);
    bool isExpandable() const { return m_expandable; }
    void setExpandable(bool expandable);
    bool isRadio() const { return m_radio; }
    void setRadio(bool radio);
    QVariant initialOpenPanelValue() const { return m_initialValue; }
    void setInitialOpenPanelValue(const QVariant &value);
    QQmlComponent *shadow() const { return m_shadow; }
    void setShadow(QQmlComponent *shadow);

    // Whether the list says which panel is open, and not the panels
    bool hasTheState() const { return m_radio && isComponentComplete(); }
    // _handlePressed (EP:354-375)
    void press(ExpansionPanelFrame *panel);
    // Something in a panel has another size or another state
    void panelChanged();
    // For an app whose model moves a row, which nobody tells (ChildLayout)
    Q_INVOKABLE void forceLayout();
    void valuesChanged();

signals:
    void animationDurationChanged();
    void expandedHeaderPaddingChanged();
    void dividerColorChanged();
    void elevationChanged();
    void expandIconColorChanged();
    void materialGapSizeChanged();
    void expandableChanged();
    void radioChanged();
    void initialOpenPanelValueChanged();
    void shadowChanged();
    // The source's expansionCallback: a tap has turned the panel at panelIndex, or, with
    // expandable false, asks for it. With radio told of the panel that closes first.
    void toggled(int panelIndex, bool expanded);

protected:
    void arrange(const QList<QQuickItem *> &children) override;
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void updatePolish() override;

private slots:
    void decide();
    void beginAnew();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    void setHeaderPadding(const QMarginsF &padding);
    QList<ExpansionPanelFrame *> panels() const;
    void openInitialPanel();
    void applyState();
    void checkValues() const;
    void checkElevation() const;
    void placeShadows(const QList<QRectF> &pieces);

    int m_animationDuration = 200; // EP:198, theme.dart:20
    QMarginsF m_headerPadding { 0.0, 16.0, 0.0, 16.0 }; // EP:20-22
    QColor m_dividerColor;
    double m_elevation = 2.0; // EP:201
    QColor m_expandIconColor;
    double m_gapSize = 16.0; // EP:203
    bool m_expandable = true;
    bool m_radio = false;
    QVariant m_initialValue;
    // _currentOpenPanel, by its value (EP:303, 349)
    bool m_isOneOpen = false;
    QVariant m_openValue;
    QPointer<QQmlComponent> m_shadow;
    QList<QPointer<QQuickItem>> m_shadows;

    // Until the next frame is prepared, and the list has a width: what is shown is there for the
    // first time
    bool m_new = true;
    // Until the next arrangement: a change has come that nobody sees
    bool m_atOnce = false;
    bool m_placing = false;
    // Until the next frame is prepared: a radio list has another value or another panel
    bool m_checksValues = false;
    QList<ExpansionPanelMotion> m_motions;
    MergeableMaterial m_material;
};

} // namespace Material3
