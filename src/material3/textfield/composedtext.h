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
//
// On iOS a tap on the word itself, or right behind it, takes it away: the field hands the release
// to the input method as a click on the word and does nothing else with it (Qt 6.11.3:
// qquicktextinput.cpp:1675-1693, qquicktextcontrol.cpp:1289-1313), which for iOS is Qt's default
// for simple ones, a reset (qplatforminputcontext.cpp:107-114, qiosinputcontext.mm:711-743), and
// that empties the word (qiostextresponder.mm:466-470). Android's ignores the click
// (qandroidinputcontext.cpp:948-956). The source's field keeps the word and puts the cursor where
// the tap was (flutter 3.47.9: widgets/editable_text.dart:349-352), and so does UITextField. So
// the style's fields call keepWord(): the word is committed just before the field has the
// release, which then finds a finished text and puts the cursor there as ever.
//
// A long press takes it away as well: the loupe of Qt's plugin sets the cursor with an input
// method event that has the new place and no word (qiostextinputoverlay.mm:633-642,
// qplatforminputcontext.cpp:254-279), and the field has no release then. The word is committed
// before that event. Its place is counted with the word in the text (qquicktextinput.cpp:1433,
// qtextdocumentlayout.cpp:792), so it is right for the finished text.
//
// And a word comes twice where its textEdited() moves the focus on, as the bar of a SearchAnchor
// does when its view opens: Qt has the platform commit before the focus goes
// (qquickdeliveryagent.cpp:458), and iOS, which is about to give the word, has it until the field
// has taken it (qiostextresponder.mm:796-806). A handler that does so with every word would never
// end. So the fields take a word that is arriving one time only.
//
// The faults are those of Qt's plugin, so it is asked for the real platform and not for
// Theme.platform.
class ComposedText : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ComposedText(QObject *parent = nullptr);

    // Ends the composing in the text field that has the focus; without one it does nothing
    Q_INVOKABLE static void commit();

    // Has a text input, a TextInput or a TextEdit, keep the word that a finger taps or holds, and
    // take one that arrives once, for as long as the input is there. Does nothing but on iOS.
    Q_INVOKABLE static void keepWord(QObject *input);
    // Whether a word is being committed because its field is tapped or held: what puts the cursor
    // is still to come, and with a tap what takes the focus
    Q_INVOKABLE static bool isTapped();

    // What asks the platform: QInputMethod::commit(). Tests put another one here.
    static void (*commitOnPlatform)();
    // Whether the platform's input method takes away a word that is tapped: iOS. Tests put
    // another one here, before they make the field.
    static bool (*tapDropsWord)();
};

} // namespace Material3
