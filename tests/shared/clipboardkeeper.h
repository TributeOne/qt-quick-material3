// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_TESTS_CLIPBOARDKEEPER_H
#define MATERIAL3_TESTS_CLIPBOARDKEEPER_H

#include <QtCore/QByteArray>
#include <QtCore/QList>
#include <QtCore/QPair>
#include <QtCore/QString>

// The clipboard of a run: what a scene asks for, and what was there before. Shared by the
// programs that change the clipboard (clipboardkeeper.cmake): the capture program of the
// comparison (tools/compare/capture) and the test programs.
//
// A scene of the comparison that needs the clipboard declares it on its root (Scene.qml,
// clipboard): a text to put there, or an empty text for an empty clipboard. In a window on the
// desktop that is the system's clipboard, the user's. So it is saved, with every format and its
// data, when the run starts, and put back when the run ends, also when a scene failed or the
// run was stopped early (restore(), from the destructor and from main()'s ends).
//
// What cannot be saved faithfully is never overwritten: with no clipboard, or one that holds a
// format whose data comes back empty, apply() does nothing and the scenes that need the
// clipboard are skipped, with reason().
class ClipboardKeeper
{
public:
    ClipboardKeeper();
    ~ClipboardKeeper();

    ClipboardKeeper(const ClipboardKeeper &) = delete;
    ClipboardKeeper &operator=(const ClipboardKeeper &) = delete;

    // Whether a scene may change the clipboard; else why not
    bool usable() const { return m_usable; }
    QString reason() const { return m_reason; }

    // Puts the text there, or empties the clipboard for an empty text. False when the clipboard
    // is not usable or did not take the text, and nothing was changed.
    bool apply(const QString &text);

    // Puts back what was there when the run started, if a scene changed it
    void restore();

private:
    bool m_usable = false;
    QString m_reason;
    bool m_changed = false;
    QList<QPair<QString, QByteArray>> m_saved;
};

#endif
