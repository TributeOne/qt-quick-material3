// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QEvent;
QT_END_NAMESPACE

namespace Material3 {

// Adds hints to the answer of an input method query that asks for Qt::ImHints, in the event
// filter of watched, and says whether the filter takes the event. The filters of the text
// controls each add their own (EditorHints, PasswordEntry), so none answers in place of the
// others: the event goes to watched once more, through the other filters to the item, with
// answering set to watched, during which the filter lets it pass. Any other event passes.
bool addInputMethodHints(QObject *watched, QEvent *event, int hints, QObject *&answering);

// Adds hints to what a text input tells the platform's input method, besides the ones the app
// sets. It is the inside of the text controls and not an interface for apps: with
// Theme.StyleControls they ask the platform for no selection UI of its own.
//
// Qt's plugin for iOS shows its own handles, magnifier and menu of a selection unless the hints
// of the focus object have ImhNoTextHandles, and no menu with ImhNoEditMenu; it reads them when
// an item gets the focus (Qt 6.11.3: qiostextinputoverlay.mm:1063-1086). The hints are the
// input's inputMethodHints, which an app sets on many fields and which a binding of the style
// would lose then. So the answer to the query is changed instead, with an event filter on the
// input (addInputMethodHints()), which is there only while hints is not 0.
class EditorHints : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *target READ target WRITE setTarget NOTIFY targetChanged FINAL)
    Q_PROPERTY(int hints READ hints WRITE setHints NOTIFY hintsChanged FINAL)
    QML_ELEMENT

public:
    explicit EditorHints(QObject *parent = nullptr);

    // The input whose answers get the hints: the item that has the focus
    QQuickItem *target() const { return m_target; }
    void setTarget(QQuickItem *target);

    // The Qt::InputMethodHints added to the input's own
    int hints() const { return m_hints; }
    void setHints(int hints);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void targetChanged();
    void hintsChanged();

private:
    void watch(bool watched);

    QPointer<QQuickItem> m_target;
    int m_hints = 0;
    QObject *m_answering = nullptr;
};

} // namespace Material3
