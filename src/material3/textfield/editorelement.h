// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

// The element for assistive technology in the place of an editor that is larger than what is seen
// of it: everything is asked of the editor's own, its name, its text as the value, its state, but
// the frame is this item's. It is the inside of MultilineTextField on iOS and not an interface for
// apps.
//
//     EditorElement {
//         anchors.fill: parent
//         editor: edit // with Accessible.ignored: true
//         Accessible.role: Accessible.EditableText
//     }
//
// Qt takes the whole item for the frame of an element (Qt 6.11.3: qaccessiblequickitem.cpp, rect()),
// and only the element of a TextEdit tells iOS the text as its value (quiaccessibilityelement.mm:127,
// qaccessiblequicktextedit.cpp, interface_cast()): the field in the editor's place would have none.
// Qt tells of the focus only for an item that is not ignored (qquickitem.cpp:4224), so this one does
// it when the editor gets it: VoiceOver then goes to the field.
// A double tap of VoiceOver is a tap in the middle of the frame, which goes through this item into
// the field.
class EditorElement : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *editor READ editor WRITE setEditor NOTIFY editorChanged FINAL)
    QML_ELEMENT

public:
    explicit EditorElement(QQuickItem *parent = nullptr);

    QQuickItem *editor() const { return m_editor; }
    void setEditor(QQuickItem *editor);

signals:
    void editorChanged();

private:
    void tellFocus(bool focused);

    QPointer<QQuickItem> m_editor;
};

} // namespace Material3
