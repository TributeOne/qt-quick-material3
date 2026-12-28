// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Step, StepState and StepStyle (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// The references S are lines of stepper.dart.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

// One step of a Stepper, as it is declared: a description, not an item. The Stepper draws it.
//
//     Step {
//         title: qsTr("Address")
//         subtitle: qsTr("Where it goes")
//         state: stepper.currentStep > 0 ? Step.Complete : Step.Editing
//         isActive: stepper.currentStep >= 0
//         content: TextField { labelText: qsTr("Street") }
//     }
//
// content is an item that is there from the begin on, whichever step is the current one, so what
// was typed into it stays (S:959-968, maintainState). The Stepper makes it its child and gives
// it the width of the content's room; it is as high as it wants to be.
//
// icon is an item in the middle of the circle, or of the triangle of an error, in the place of
// what the state shows there: the source's stepIconBuilder (S:385), for this step. Null, the
// default, is the icon of the state, as a builder that returns null. It keeps its size, which for
// an error is at most 14 (S:381-382), and its color.
//
// color, errorColor, connectorColor and connectorThickness are those of the source's StepStyle
// (S:1083); not set, which is the default (assign undefined to go back), the Stepper's hold.
// connectorColor and connectorThickness count in a horizontal Stepper only (S:1104, 1109).
//
// Not ported: the rest of StepStyle (border, boxShadow, gradient, indexStyle): an app draws a
// circle of its own as icon, as large as the Stepper's stepIconWidth.
class Step : public QObject
{
    Q_OBJECT
    // The texts; an empty one is not there and takes no room (S:158, 164, 180)
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged FINAL)
    Q_PROPERTY(QString subtitle READ subtitle WRITE setSubtitle NOTIFY subtitleChanged FINAL)
    // Under the circle of a horizontal Stepper (S:178); a vertical one does not show it
    Q_PROPERTY(QString label READ label WRITE setLabel NOTIFY labelChanged FINAL)
    Q_PROPERTY(QQuickItem *content READ content WRITE setContent NOTIFY contentChanged FINAL)
    Q_PROPERTY(QQuickItem *icon READ icon WRITE setIcon NOTIFY iconChanged FINAL)
    Q_PROPERTY(State state READ state WRITE setState NOTIFY stateChanged FINAL)
    // Only the look, not which step is the current one (S:175)
    Q_PROPERTY(bool isActive READ isActive WRITE setActive NOTIFY isActiveChanged FINAL)
    Q_PROPERTY(QColor color READ color WRITE setColor RESET resetColor NOTIFY styleChanged FINAL)
    Q_PROPERTY(QColor errorColor READ errorColor WRITE setErrorColor RESET resetErrorColor
               NOTIFY styleChanged FINAL)
    Q_PROPERTY(QColor connectorColor READ connectorColor WRITE setConnectorColor
               RESET resetConnectorColor NOTIFY styleChanged FINAL)
    // Below 0, the default: not set
    Q_PROPERTY(qreal connectorThickness READ connectorThickness WRITE setConnectorThickness
               RESET resetConnectorThickness NOTIFY styleChanged FINAL)
    QML_ELEMENT

public:
    // StepState (S:34-50)
    enum State {
        Indexed, // its number
        Editing, // a pencil
        Complete, // a check mark
        Disabled, // its number, and no tap
        Error, // an exclamation mark in a triangle
    };
    Q_ENUM(State)

    explicit Step(QObject *parent = nullptr) : QObject(parent) { }

    QString title() const { return m_title; }
    void setTitle(const QString &title);
    QString subtitle() const { return m_subtitle; }
    void setSubtitle(const QString &subtitle);
    QString label() const { return m_label; }
    void setLabel(const QString &label);
    QQuickItem *content() const { return m_content; }
    void setContent(QQuickItem *content);
    QQuickItem *icon() const { return m_icon; }
    void setIcon(QQuickItem *icon);
    State state() const { return m_state; }
    void setState(State state);
    bool isActive() const { return m_active; }
    void setActive(bool active);
    // Not valid: not set
    QColor color() const { return m_color; }
    void setColor(const QColor &color) { setStyleColor(m_color, color); }
    void resetColor() { setStyleColor(m_color, {}); }
    QColor errorColor() const { return m_errorColor; }
    void setErrorColor(const QColor &color) { setStyleColor(m_errorColor, color); }
    void resetErrorColor() { setStyleColor(m_errorColor, {}); }
    QColor connectorColor() const { return m_connectorColor; }
    void setConnectorColor(const QColor &color) { setStyleColor(m_connectorColor, color); }
    void resetConnectorColor() { setStyleColor(m_connectorColor, {}); }
    qreal connectorThickness() const { return m_connectorThickness; }
    void setConnectorThickness(qreal thickness);
    void resetConnectorThickness() { setConnectorThickness(-1.0); }

signals:
    void titleChanged();
    void subtitleChanged();
    void labelChanged();
    void contentChanged();
    void iconChanged();
    void stateChanged();
    void isActiveChanged();
    void styleChanged();
    // Any of them
    void changed();

private:
    void setStyleColor(QColor &color, const QColor &newColor);

    QString m_title;
    QString m_subtitle;
    QString m_label;
    QPointer<QQuickItem> m_content;
    QPointer<QQuickItem> m_icon;
    QColor m_color;
    QColor m_errorColor;
    QColor m_connectorColor;
    qreal m_connectorThickness = -1.0;
    State m_state = Indexed; // S:151
    bool m_active = false; // S:152
};

} // namespace Material3
