// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton ComposedText: what the style's controls do about a word that is still being
// composed in a text field when they are used. It is their inside and not an interface for
// apps, which call InputMethod.commit(); it may change with them at any time.
//
// Such a word is in the source's controller.text already. Qt keeps it apart, in preeditText,
// until the platform commits it, which Qt has it do when the field loses the focus (Qt 6.11.3:
// qquicktextinput.cpp:114-121, qquickdeliveryagent.cpp:458). A press on a control leaves the
// field the focus, so the control asks for it: otherwise an app that reads the field's text in
// clicked() would miss the last word. Where a control calls it:
// - in released(), which comes before clicked() and does not come when a press turns into a
//   scroll
// - controls that toggle: when pressed ends. The template emits toggled() before released()
//   (qquickabstractbutton.cpp:182-195)
class ComposedText : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ComposedText(QObject *parent = nullptr);

    // Ends the composing in the text field that has the focus; without one it does nothing
    Q_INVOKABLE static void commit();

    // What asks the platform: QInputMethod::commit(). Tests put another one here.
    static void (*commitOnPlatform)();
};

} // namespace Material3
