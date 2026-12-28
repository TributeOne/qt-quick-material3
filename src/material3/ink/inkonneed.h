// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// The ink of a control that is made when it is first needed: most controls are never hovered,
// focused or pressed, and a StateLayer is a dozen objects. Not for apps. A control's C++ part
// gives it the control, the colors and whether a mouse is over it; with the first hover, focus
// or press it makes a ControlInk, which becomes the control's background and stays.
//
// That ink shows from its first moment what one that was there before shows: it is made and has
// its size before it is told the state it was made for (begun), so the ripple begins at the press
// and at its place.
//
// The control is one of Qt's templates: its down, visualFocus and background are used by name,
// since the classes are private. A control that has a background already gets no ink, unless
// the background is one that asks for it (setPlace()).
class InkOnNeed : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *control READ control NOTIFY controlChanged FINAL)
    Q_PROPERTY(bool begun READ isBegun NOTIFY begunChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered NOTIFY hoveredChanged FINAL)
    Q_PROPERTY(QColor overlayColor READ overlayColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor pressedColor READ pressedColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(qreal radius READ radius NOTIFY radiusChanged FINAL)
    Q_PROPERTY(QObject *tapDown READ tapDown NOTIFY tapDownChanged FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("Made by the C++ part of a control")

public:
    explicit InkOnNeed(QObject *parent = nullptr);
    ~InkOnNeed() override;

    QQuickItem *control() const { return m_control; }
    void setControl(QQuickItem *control);
    // Another type of the module than ControlInk, made as a child of an item that is there
    // already, a background with a fill of its own, instead of as the control's background
    void setPlace(const char *type, QQuickItem *parent);
    // A mouse over the control, never a finger (HoverSensor)
    bool isHovered() const { return m_hovered; }
    void setHovered(bool hovered);
    // The color while hovered and focused, and that while pressed, shown at the opacities of
    // ControlInk
    QColor overlayColor() const { return m_overlayColor; }
    QColor pressedColor() const { return m_pressedColor; }
    void setColors(const QColor &overlay, const QColor &pressed);
    // The corners of a ControlInk, 0 by default
    qreal radius() const { return m_radius; }
    void setRadius(qreal radius);
    // The TapDown whose press a ControlInk shows instead of the control's own, null by default
    QObject *tapDown() const { return m_tapDown; }
    void setTapDown(QObject *tapDown);

    // Whether the ink is in its place and shows the states
    bool isBegun() const { return m_begun; }
    // Null until it was needed
    QQuickItem *ink() const { return m_ink; }

signals:
    void controlChanged();
    void begunChanged();
    void hoveredChanged();
    void colorsChanged();
    void radiusChanged();
    void tapDownChanged();

private slots:
    void makeIfNeeded();

private:
    QPointer<QQuickItem> m_control;
    QPointer<QQuickItem> m_ink;
    QPointer<QObject> m_tapDown;
    const char *m_type = "ControlInk";
    QPointer<QQuickItem> m_parent;
    QColor m_overlayColor;
    QColor m_pressedColor;
    qreal m_radius = 0.0;
    bool m_hovered = false;
    bool m_begun = false;
};

} // namespace Material3
