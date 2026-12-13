// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the keyboard
// of its RadioGroup (widgets/radio_group.dart) and the order of its ReadingOrderTraversalPolicy
// (widgets/focus_traversal.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: RG is flutter: widgets/radio_group.dart, FT flutter:
// widgets/focus_traversal.dart.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QRectF>

QT_BEGIN_NAMESPACE
class QQuickWindow;
QT_END_NAMESPACE

namespace Material3 {

class RadioStops;

// The keyboard of a radio button in its group, and nothing an app uses: RadioButton.qml and
// RadioListTile.qml give it the button and the keys. It may change with them at any time.
//
// The arrow keys go to the next or the previous button that is enabled, in reading order and
// around the ends, choose it as a click does and give it the focus (RG:170-206). The Tab key
// stops once in a group: at the chosen button, or at the first one in reading order while none
// is chosen (_SkipUnselectedRadioPolicy, RG:343-386).
//
// A group is the ButtonGroup a button names with ButtonGroup.group, and else the buttons with
// the same parent that are autoExclusive, as QtQuick.Templates has it. A button cannot tell that
// a ButtonGroup has it in its list buttons: such buttons are a group by their parent.
//
// Known deviation: a chosen button that is disabled or not visible counts as none. The source
// skips all buttons but the chosen one, so a group whose chosen one takes no focus seems to be
// left out by the Tab key (read, not tried).
class RadioChoice : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *button READ button WRITE setButton NOTIFY buttonChanged FINAL)
    Q_PROPERTY(QObject *group READ group WRITE setGroup NOTIFY groupChanged FINAL)
    // What assistive technology is told: a button that is selected, or a radio button that is
    // checked. iOS has no radio button, and the source tells it the first
    // (flutter 3.47.9: engine/src/flutter/shell/platform/darwin/ios/framework/Source/
    // SemanticsObject.mm:826-836). Qt would make a switch with the value 1 or 0 of the second
    // (Qt 6.11.3: quiaccessibilityelement.mm:113-117, 182-185). Set by tests only.
    Q_PROPERTY(bool toldAsSelected MEMBER m_toldAsSelected NOTIFY toldAsSelectedChanged FINAL)
    QML_ELEMENT

public:
    explicit RadioChoice(QObject *parent = nullptr);
    ~RadioChoice() override;

    // A button of Qt's templates, used by name since the classes are private
    QQuickItem *button() const { return m_button; }
    void setButton(QQuickItem *button);
    // The ButtonGroup the button names, or null
    QObject *group() const { return m_group; }
    void setGroup(QObject *group);

    // What a key does; false for a key that is not the button's
    Q_INVOKABLE bool takesKey(int key, int modifiers);

    // The indices of rectangles in reading order (FT:1575-1730): the topmost one or, where
    // others stand beside it, the one at the start of that line; then the next one of those
    // left. The source asks for the direction of each item; here all have one.
    static QList<int> readingOrder(const QList<QRectF> &places, bool mirrored);

signals:
    void buttonChanged();
    void groupChanged();
    void toldAsSelectedChanged();

private:
    friend class RadioStops;

    void enrol();
    // What makes a group, null for a button that is in none
    const QObject *choosesWith() const;
    bool canBeChosen() const;
    bool isChosen() const;
    static QList<RadioChoice *> inReadingOrder(const QList<RadioChoice *> &choices);
    bool step(bool forward);

    QPointer<QQuickItem> m_button;
    QPointer<QObject> m_group;
#ifdef Q_OS_IOS
    bool m_toldAsSelected = true;
#else
    bool m_toldAsSelected = false;
#endif
    QPointer<RadioStops> m_stops;
};

// The radio buttons of a window, for the Tab key: one event filter on the window, while there
// is a radio button in it.
//
// Qt's way to leave an item out is its activeFocusOnTab. So when Tab or Backtab is pressed,
// before the window passes it on, the buttons that are no stop lose it, and get it back when the
// key has moved the focus. At any other time every button has the value its app gave it, and
// nothing has to follow what is checked, enabled or where.
//
// Known limit: an app that sets activeFocusOnTab of a button that is left out to false in the
// moment between, in a handler of the key itself or of visualFocus, gets true. A binding to
// activeFocus comes later and counts.
class RadioStops : public QObject
{
    Q_OBJECT

public:
    static RadioStops *of(QQuickWindow *window);

    void add(RadioChoice *choice);
    void remove(RadioChoice *choice);
    const QList<RadioChoice *> &choices() const { return m_choices; }
    // Whether the filter is on the window
    bool isWatching() const { return m_watching; }

    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void giveBack();

private:
    explicit RadioStops(QQuickWindow *window);

    void leaveOut();

    bool m_watching = false;
    QList<RadioChoice *> m_choices;
    QList<QPointer<QQuickItem>> m_leftOut;
};

} // namespace Material3
