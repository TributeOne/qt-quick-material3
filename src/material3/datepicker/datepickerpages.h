// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the pages of the months of its CalendarDatePicker and the
// keyboard on them (calendar_date_picker.dart, _MonthPicker); and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): how its PageView comes to rest on a page
// (widgets/page_view.dart, widgets/scroll_physics.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive the spring that brings a page to rest is that of Material's library
// for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/DatePicker.kt). Copyright 2023 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// The references C are lines of calendar_date_picker.dart, K of DatePicker.kt.

#pragma once

#include "calendardates.h"
#include "reveal/flickablevelocity_p.h"

#include <QtQml/QQmlComponent>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QBasicTimer>
#include <QtCore/QPointer>

#include <map>
#include <memory>
#include <optional>

namespace Material3 {

class FlickableScroll;

// The months of a CalendarDatePicker side by side, and nothing an app uses: which of them are
// made, where they lie, who moves them, and the keyboard on their days.
//
// Making. A month is an item of the component monthDelegate with the property month, as large as
// this item. One is made when it comes into sight, and those beside the shown one while nothing
// moves, 500 ms after the first and 100 ms after a later one came to rest, so that a swipe finds
// them. Those three stay, and on the way of a turn the one that comes after. A range of a hundred
// years costs what one of three months does.
//
// Places. A Flickable (view) has the drag, since it is what shares a finger with the scrollers
// around it: a swipe sideways is its own, one up or down goes to the page or the dialog that the
// picker is in. Its content is as wide as all months together, but it is empty: the months are
// its children beside the content, placed by this item from the place that it has scrolled to. So
// no place is ever a large number, whose digits a graphics card would not have.
//
// Moves. An arrow goes to the month beside in 200 ms along Curves.ease (C:29, 829-840), from where
// the pages are, also from under a finger, which loses them. What a finger lets go comes to rest
// on a whole page as in the source, by the spring of its scrollers (flutter:
// widgets/scroll_physics.dart:411-415, 815-816), and with Material 3 Expressive by the default
// effects spring of the motion scheme, as Compose's list of months does (K:762-784), with the
// velocity of the finger. One that has stopped has none
// (reveal/flickablevelocity_p.h). While they move by themselves the days hear no
// press, and a finger holds the pages (flutter: widgets/scroll_activity.dart,
// DrivenScrollActivity.shouldIgnorePointer).
//
// A swipe on a touchpad is a drag as that of a finger, with the velocity it is lifted with; the
// momentum that macOS sends after it moves nothing, as the source's embedder drops it
// (gesture/touchpadpan.h). So a quick one turns one month and not as many as the momentum reaches.
//
// Another width or range on the way of a turn does not end it: the month it goes to is there at
// once. Under a finger it takes the pages from the finger, for whose place there is no month then.
//
// The shown month is the one that has more than half of the view, also under the finger (flutter:
// widgets/page_view.dart, onPageChanged).
//
// Keyboard. The day in tabDay is the one that the Tab key comes to; this item takes the arrow keys
// that the day leaves to it, and brings the focus to another day when tabDay changes while the
// focus is in the months. While there is no such day it has the focus itself.
class DatePickerPages : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(Material3::CalendarDates *dates READ dates WRITE setDates NOTIFY datesChanged FINAL)
    Q_PROPERTY(QQuickItem *view READ view WRITE setView NOTIFY viewChanged FINAL)
    Q_PROPERTY(QQmlComponent *monthDelegate READ monthDelegate WRITE setMonthDelegate
               NOTIFY monthDelegateChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    // Whether the scrollers have the spring of a Mac
    Q_PROPERTY(bool macOS READ isMacOS WRITE setMacOS NOTIFY macOSChanged FINAL)
    Q_PROPERTY(int tabDay READ tabDay WRITE setTabDay NOTIFY tabDayChanged FINAL)
    // What the months read, which cannot name the CalendarDatePicker that has them: whether the
    // window is wider than it is high, whether a mouse is over the days, and the app's components
    // for a day and for a weekday
    Q_PROPERTY(bool landscape MEMBER m_landscape NOTIFY landscapeChanged FINAL)
    Q_PROPERTY(bool mouseOver MEMBER m_mouseOver NOTIFY mouseOverChanged FINAL)
    Q_PROPERTY(QQmlComponent *dayDelegate READ dayDelegate WRITE setDayDelegate
               NOTIFY dayDelegateChanged FINAL)
    Q_PROPERTY(QQmlComponent *weekdayDelegate READ weekdayDelegate WRITE setWeekdayDelegate
               NOTIFY weekdayDelegateChanged FINAL)
    // Whether they move by themselves or a finger has them
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    QML_ELEMENT

public:
    static constexpr int scrollDuration = 200; // _monthScrollDuration (C:29)

    explicit DatePickerPages(QQuickItem *parent = nullptr);
    ~DatePickerPages() override;

    CalendarDates *dates() const { return m_dates; }
    void setDates(CalendarDates *dates);
    QQuickItem *view() const { return m_view; }
    void setView(QQuickItem *view);
    QQmlComponent *monthDelegate() const { return m_delegate; }
    void setMonthDelegate(QQmlComponent *delegate);
    QQmlComponent *dayDelegate() const { return m_dayDelegate; }
    void setDayDelegate(QQmlComponent *delegate);
    QQmlComponent *weekdayDelegate() const { return m_weekdayDelegate; }
    void setWeekdayDelegate(QQmlComponent *delegate);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    bool isMacOS() const { return m_macOS; }
    void setMacOS(bool macOS);
    // A day that has become disabled, which takes it the focus: it goes on to the one that the Tab
    // key comes to now, or stays here. shown says whether it was one to show.
    Q_INVOKABLE void dayDisabled(QQuickItem *day, bool shown);
    // A day can be chosen now: the focus may have waited for it
    Q_INVOKABLE void dayEnabled();
    // A day has the focus, whoever gave it that
    Q_INVOKABLE void dayFocused(int day);
    int tabDay() const { return m_tabDay; }
    void setTabDay(int day);
    bool isMoving() const { return m_moving; }

    // To the month before, -1, or after, 1 (C:829-840)
    Q_INVOKABLE void turn(int months);
    // The item of a month that is made, else null
    Q_INVOKABLE QQuickItem *monthItem(int month) const;
    // How many there are
    Q_INVOKABLE int monthItemCount() const { return int(m_months.size()); }

signals:
    void datesChanged();
    void viewChanged();
    void monthDelegateChanged();
    void mirroredChanged();
    void macOSChanged();
    void tabDayChanged();
    void movingChanged();
    void landscapeChanged();
    void mouseOverChanged();
    void dayDelegateChanged();
    void weekdayDelegateChanged();

protected:
    void updatePolish() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void timerEvent(QTimerEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool childMouseEventFilter(QQuickItem *item, QEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private slots:
    void readMovement();
    void viewMoved();
    void monthChanged();
    void endLostDrag();

private:
    class Shield;
    class Touchpad;

    int first() const { return m_dates->firstMonth(); }
    int count() const { return m_dates->lastMonth() - first() + 1; }
    bool canPlace() const { return m_dates && m_view && width() > 0.0; }
    double page() const;
    int nearest(double page) const;
    double contentPlace(double page) const;
    // Whether the range or the width is another one than what the pages lie for
    bool isStale() const;
    void write(double page);
    void takeFromFinger();
    void tell(int month);
    void goTo(int page);
    void hold();
    void letGo();
    void settle();
    void rest();
    void readMoving();
    FlickableScroll *scroll();

    void place();
    QQuickItem *make(int month);
    void prepareNext();
    void remove(QQuickItem *month);

    bool hasFocusInside() const;
    void followFocus();
    void keepFocus(const QQuickItem *of);
    void takeFocus();
    // The button of a day in a month that is seen, else null
    QQuickItem *dayItem(int day) const;

    QPointer<CalendarDates> m_dates;
    QPointer<QQuickItem> m_view;
    QPointer<QQmlComponent> m_delegate;
    QPointer<QQmlComponent> m_dayDelegate;
    QPointer<QQmlComponent> m_weekdayDelegate;
    std::map<int, QPointer<QQuickItem>> m_months;
    std::unique_ptr<FlickableScroll> m_scroll;
    QPointer<Shield> m_shield;
    QPointer<Touchpad> m_touchpad;
    FlickableVelocity m_release;

    // The range and the size that the Flickable is laid out for
    int m_first = 0;
    int m_count = 0;
    QSizeF m_size;
    // The page an animation goes to, or -1
    int m_goal = -1;
    double m_velocity = 0.0;
    // That of the fingers on a touchpad as they lift, by their own way
    std::optional<double> m_lifted;
    int m_tabDay = 0;
    bool m_landscape = false;
    bool m_mouseOver = false;
    bool m_mirrored = false;
    bool m_macOS = false;
    bool m_moving = false;
    bool m_dragged = false;
    bool m_held = false;
    bool m_taking = false;
    // Whether the finger that is down has lost them
    bool m_fingerLost = false;
    bool m_writing = false;
    // Whether the shown month comes from the place of the pages
    bool m_turning = false;
    bool m_hasRested = false;
    // Whether the focus that moves on is one to show
    bool m_showsFocus = false;
    bool m_keying = false;
    bool m_settingTabDay = false;
    QBasicTimer m_ahead;
};

} // namespace Material3
