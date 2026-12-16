// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton PasswordEntry: makes iOS take a password field for one. It is the inside of
// TextField and not an interface for apps.
//
// iOS has a keyboard of its own for passwords: no keyboard of another vendor, and nothing of
// it in a picture or a recording of the screen. It shows it for a text input with
// secureTextEntry. The source's field asks for that while its text is obscured (flutter
// 3.47.9: FlutterTextInputPlugin.mm:1067). Qt sets it from the hint ImhHiddenText
// (Qt 6.11.3: qiostextresponder.mm:375), and takes that hint out of what a field with
// echoMode Password answers (qquicktextinput.cpp:1203-1204).
//
// So the hint is put back into the answer. It is asked for with every look at the hints, and
// Qt has the platform look again when echoMode changes, so a field that shows its password
// for a moment gets the usual keyboard for that time, as in the source.
//
// Only for echoMode Password. NoEcho has the hint from Qt, and PasswordEchoOnEdit, which the
// source does not have, stays as Qt has it.
class PasswordEntry : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit PasswordEntry(QObject *parent = nullptr);

    // Puts the hint into the answers of a text input, a TextInput or what is made of one,
    // for as long as it is there
    Q_INVOKABLE void watch(QObject *input);

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QObject *m_answering = nullptr;
};

} // namespace Material3
