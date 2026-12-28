// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart); and from the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter): its Scrollable.ensureVisible
// (widgets/scrollable.dart, widgets/scroll_position.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// The references S are lines of stepper.dart.

#pragma once

#include "color/colorscheme.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>

#include <memory>
#include <vector>

namespace Material3 {

class FlickableScroll;
class StepLook;

// The item that Stepper is, and nothing an app uses: the values that all its steps share, the
// moment in which their looks change together, and the way of the views around it to a step that
// was tapped.
//
// The source draws the icon of a step by whether its state is another one than at the build
// before (S:593, 445-447). A build is here the next frame after the app changed currentStep, a
// step or a color of the connectors: what it changes in one go is one build. In a Stepper that
// was not drawn yet or that nobody sees, every change is shown at once.
class StepperFrame : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(int currentStep READ currentStep WRITE setCurrentStep NOTIFY currentStepChanged
               FINAL)
    // Not valid: not set
    Q_PROPERTY(QColor connectorColor READ connectorColor WRITE setConnectorColor
               RESET resetConnectorColor NOTIFY connectorColorChanged FINAL)
    Q_PROPERTY(QColor disabledConnectorColor READ disabledConnectorColor
               WRITE setDisabledConnectorColor RESET resetDisabledConnectorColor
               NOTIFY connectorColorChanged FINAL)
    // The color of a line from an active step and from another one (S:486-492)
    Q_PROPERTY(QColor activeLineColor READ activeLineColor NOTIFY lineColorsChanged FINAL)
    Q_PROPERTY(QColor inactiveLineColor READ inactiveLineColor NOTIFY lineColorsChanged FINAL)
    // The theme around the Stepper
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY themeChanged FINAL)
    Q_PROPERTY(bool dark READ isDark WRITE setDark NOTIFY themeChanged FINAL)

    // 1 (S:497, 843, 947)
    Q_PROPERTY(qreal connectorThickness MEMBER m_connectorThickness NOTIFY layoutChanged FINAL)
    // 0: not set, 24 (S:124, 538-539)
    Q_PROPERTY(qreal stepIconWidth MEMBER m_stepIconWidth NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal stepIconHeight MEMBER m_stepIconHeight NOTIFY layoutChanged FINAL)
    // Below 0: not set
    Q_PROPERTY(qreal stepIconMargin MEMBER m_stepIconMargin NOTIFY layoutChanged FINAL)
    // _kDefaultHeaderPadding (S:134)
    Q_PROPERTY(qreal headerHorizontalPadding MEMBER m_headerHorizontalPadding
               NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal headerVerticalPadding MEMBER m_headerVerticalPadding NOTIFY layoutChanged
               FINAL)

    // What follows of them
    Q_PROPERTY(qreal iconWidth READ iconWidth NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal iconHeight READ iconHeight NOTIFY layoutChanged FINAL)
    // The room around an icon: 8 above and below (S:536)
    Q_PROPERTY(qreal iconSideMargin READ iconSideMargin NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal iconVerticalMargin READ iconVerticalMargin NOTIFY layoutChanged FINAL)
    QML_ELEMENT

public:
    static constexpr int scrollDuration = 200; // S:888 (theme.dart:20)

    explicit StepperFrame(QQuickItem *parent = nullptr);
    ~StepperFrame() override;

    int currentStep() const { return m_currentStep; }
    void setCurrentStep(int step);
    QColor connectorColor() const { return m_connectorColor; }
    void setConnectorColor(const QColor &color);
    void resetConnectorColor() { setConnectorColor({}); }
    QColor disabledConnectorColor() const { return m_disabledConnectorColor; }
    void setDisabledConnectorColor(const QColor &color);
    void resetDisabledConnectorColor() { setDisabledConnectorColor({}); }
    ColorScheme colorScheme() const { return m_colors; }
    void setColorScheme(const ColorScheme &colors);
    bool isDark() const { return m_dark; }
    void setDark(bool dark);

    qreal iconWidth() const { return m_stepIconWidth > 0 ? m_stepIconWidth : 24.0; }
    qreal iconHeight() const { return m_stepIconHeight > 0 ? m_stepIconHeight : 24.0; }
    qreal iconSideMargin() const { return m_stepIconMargin >= 0 ? m_stepIconMargin : 0.0; }
    qreal iconVerticalMargin() const { return m_stepIconMargin >= 0 ? m_stepIconMargin : 8.0; }

    QColor lineColor(bool active) const;
    QColor activeLineColor() const { return lineColor(true); }
    QColor inactiveLineColor() const { return lineColor(false); }
    // The color of a circle whose step has none of its own (S:519-532)
    QColor circleColor(bool active) const;

    void addLook(StepLook *look);
    void removeLook(StepLook *look);
    // The app changed something: the next frame is another build
    void rebuild();

    // Scrolls every Flickable around the Stepper to where the top of the item, one of its
    // steps, is at the top of the view, as far as it can (S:885-889; flutter:
    // widgets/scrollable.dart:492-534, scroll_position.dart:838-840)
    Q_INVOKABLE void scrollToTop(QQuickItem *item);

signals:
    void currentStepChanged();
    void connectorColorChanged();
    void lineColorsChanged();
    void themeChanged();
    void layoutChanged();

protected:
    void componentComplete() override;
    void updatePolish() override;

private:
    void refresh();

    std::vector<StepLook *> m_looks;
    std::vector<std::unique_ptr<FlickableScroll>> m_scrolls;
    ColorScheme m_colors;
    QColor m_connectorColor;
    QColor m_disabledConnectorColor;
    qreal m_connectorThickness = 1.0;
    qreal m_stepIconWidth = 0.0;
    qreal m_stepIconHeight = 0.0;
    qreal m_stepIconMargin = -1.0;
    qreal m_headerHorizontalPadding = 24.0;
    qreal m_headerVerticalPadding = 0.0;
    int m_currentStep = 0; // S:224
    bool m_dark = false;
    // Until the next frame is prepared: what is shown is there for the first time
    bool m_new = true;
    bool m_changed = false;
};

} // namespace Material3
