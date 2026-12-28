// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ExpansionPanel and the slice its
// ExpansionPanelList builds of one (expansion_panel.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short reference: EP is expansion_panel.dart.

#pragma once

#include "dialog/pointermask.h"
#include "expansionpanelmotion.h"
#include "mergeablematerial.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtGui/QColor>
#include <QtCore/QPointer>
#include <QtCore/QVariant>

namespace Material3 {

class ExpansionPanelsLayout;

// The item that ExpansionPanel is, and nothing an app uses: it holds what the app gives and what
// the QML file draws, and puts it where the list says. The list has the state and the clock.
class ExpansionPanelFrame : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *header READ header WRITE setHeader NOTIFY headerChanged FINAL)
    Q_PROPERTY(QQuickItem *body READ body WRITE setBody NOTIFY bodyChanged FINAL)
    Q_PROPERTY(bool expanded READ isExpanded WRITE setExpanded NOTIFY expandedChanged FINAL)
    Q_PROPERTY(bool canTapOnHeader READ canTapOnHeader WRITE setCanTapOnHeader
               NOTIFY canTapOnHeaderChanged FINAL)
    Q_PROPERTY(QVariant value READ value WRITE setValue NOTIFY valueChanged FINAL)
    Q_PROPERTY(QColor splashColor READ splashColor WRITE setSplashColor RESET resetSplashColor
               NOTIFY splashColorChanged FINAL)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor
               RESET resetHighlightColor NOTIFY highlightColorChanged FINAL)
    // The inside, for ExpansionPanel.qml: whether the app has set the two colors, the list
    // around the panel, and what is shown at the moment
    Q_PROPERTY(bool hasSplashColor READ hasSplashColor NOTIFY splashColorChanged FINAL)
    Q_PROPERTY(bool hasHighlightColor READ hasHighlightColor NOTIFY highlightColorChanged FINAL)
    Q_PROPERTY(Material3::ExpansionPanelsLayout *list READ list NOTIFY listChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    Q_PROPERTY(qreal iconTurns READ iconTurns NOTIFY moved FINAL)
    Q_PROPERTY(qreal bodyOpacity READ bodyOpacity NOTIFY moved FINAL)
    Q_PROPERTY(qreal topRadius READ topRadius NOTIFY moved FINAL)
    Q_PROPERTY(qreal bottomRadius READ bottomRadius NOTIFY moved FINAL)
    Q_PROPERTY(qreal topDividerWidth READ topDividerWidth NOTIFY moved FINAL)
    Q_PROPERTY(qreal bottomDividerWidth READ bottomDividerWidth NOTIFY moved FINAL)
    Q_PROPERTY(QColor topDividerColor READ topDividerColor NOTIFY moved FINAL)
    Q_PROPERTY(QColor bottomDividerColor READ bottomDividerColor NOTIFY moved FINAL)
    // The items of the QML file that hold the header with the arrow, and the body: its box, and
    // in it the item of the body's whole height
    Q_PROPERTY(QQuickItem *row MEMBER m_row WRITE setRow NOTIFY partsChanged FINAL)
    Q_PROPERTY(QQuickItem *expandIcon MEMBER m_icon WRITE setExpandIcon NOTIFY partsChanged FINAL)
    Q_PROPERTY(QQuickItem *bodyBox MEMBER m_bodyBox WRITE setBodyBox NOTIFY partsChanged FINAL)
    Q_PROPERTY(QQuickItem *bodyHolder MEMBER m_bodyHolder WRITE setBodyHolder NOTIFY partsChanged
               FINAL)
    Q_MOC_INCLUDE("expansionpanel/expansionpanelslayout.h")
    QML_ELEMENT

public:
    static constexpr double minimumHeaderHeight = 48.0; // EP:19, constants.dart:27
    static constexpr double iconMargin = 8.0; // after the arrow (EP:410)

    explicit ExpansionPanelFrame(QQuickItem *parent = nullptr);

    QQuickItem *header() const { return m_header; }
    void setHeader(QQuickItem *header);
    QQuickItem *body() const { return m_body; }
    void setBody(QQuickItem *body);
    bool isExpanded() const { return m_expanded; }
    // The app's; without effect in a list with radio, which has the state itself
    void setExpanded(bool expanded);
    bool canTapOnHeader() const { return m_canTapOnHeader; }
    void setCanTapOnHeader(bool canTapOnHeader);
    QVariant value() const { return m_value; }
    void setValue(const QVariant &value);
    QColor splashColor() const { return m_splashColor; }
    void setSplashColor(const QColor &color);
    void resetSplashColor() { setSplashColor(QColor()); }
    bool hasSplashColor() const { return m_splashColor.isValid(); }
    QColor highlightColor() const { return m_highlightColor; }
    void setHighlightColor(const QColor &color);
    void resetHighlightColor() { setHighlightColor(QColor()); }
    bool hasHighlightColor() const { return m_highlightColor.isValid(); }

    ExpansionPanelsLayout *list() const;
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    void setRow(QQuickItem *row);
    void setExpandIcon(QQuickItem *icon);
    void setBodyBox(QQuickItem *box);
    void setBodyHolder(QQuickItem *holder);

    qreal iconTurns() const { return m_iconTurns; }
    qreal bodyOpacity() const { return m_bodyOpacity; }
    qreal topRadius() const { return m_topRadius; }
    qreal bottomRadius() const { return m_bottomRadius; }
    qreal topDividerWidth() const { return m_topDivider.width; }
    qreal bottomDividerWidth() const { return m_bottomDivider.width; }
    QColor topDividerColor() const { return m_topDivider.color; }
    QColor bottomDividerColor() const { return m_bottomDivider.color; }

    // A tap on the arrow, or on the header
    Q_INVOKABLE void press();

signals:
    void headerChanged();
    void bodyChanged();
    void expandedChanged();
    void canTapOnHeaderChanged();
    void valueChanged();
    void splashColorChanged();
    void highlightColorChanged();
    void listChanged();
    void mirroredChanged();
    void partsChanged();
    void moved();

protected:
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void tellList();
    void passFocusOn();

private:
    friend class ExpansionPanelsLayout;

    // The list's calls, in this order
    void applyExpanded(bool expanded);
    void giveWidth(double width, const ExpansionPanelMotion &motion);
    double wholeBodyHeight() const { return m_body ? m_body->height() : 0.0; }
    // Its height with its dividers
    double place(const ExpansionPanelMotion &motion, const MergeableMaterial &material,
                 qsizetype index);

    // The arrow is as large as its IconButton is on the platform: 48 on phones
    double iconWidth() const { return m_icon ? m_icon->width() : 0.0; }
    double iconHeight() const { return m_icon ? m_icon->height() : 0.0; }
    void adopt(QQuickItem *item, QQuickItem *parent);
    bool isInBody(const QQuickItem *item) const;
    void keepFocus();
    void watchFocus(QQuickWindow *window);

    QPointer<QQuickItem> m_header;
    QPointer<QQuickItem> m_body;
    QPointer<ExpansionPanelsLayout> m_list;
    QQuickItem *m_row = nullptr;
    QQuickItem *m_icon = nullptr;
    QQuickItem *m_bodyBox = nullptr;
    QQuickItem *m_bodyHolder = nullptr;
    QVariant m_value;
    QColor m_splashColor;
    QColor m_highlightColor;
    bool m_expanded = false;
    bool m_canTapOnHeader = false;
    bool m_mirrored = false;
    double m_iconTurns = 0.0;
    double m_bodyOpacity = 0.0;
    double m_topRadius = 0.0;
    double m_bottomRadius = 0.0;
    // on what is in the body while it fades out (IgnorePointer, flutter:
    // widgets/animated_cross_fade.dart)
    PointerMask m_bodyMask;
    // The window while the body fades out (ExcludeFocus): the focus that comes into the body is
    // passed on. Qt has no public way to leave an item out of the chain of the Tab key with
    // everything in it but to disable it, which would show, and does not tell why an item has the
    // focus; so the direction is that of the key that is down, 1 for Tab and -1 for Backtab.
    QPointer<QQuickWindow> m_watched;
    int m_tabbing = 0;
    MergeableMaterial::Divider m_topDivider;
    MergeableMaterial::Divider m_bottomDivider;
};

} // namespace Material3
