// SPDX-License-Identifier: BSD-3-Clause
#include "clipboardkeeper.h"

#include <QtQuickControls2/QQuickStyle>
#include <QtQuickTest/quicktest.h>

#include <memory>

// The one program that runs every tst_*.qml below tests/auto, with this project's style and
// no fallback style: a control that is not ported yet shows up as Qt's Basic one.
//
// The tests that write the clipboard run only offscreen. Should one write it in a window, the
// clipboard of the run start is back at its end, after failed tests too (clipboardkeeper.h):
// Qt calls cleanupTestCase() after the last test file, before the application goes.
class Setup : public QObject
{
    Q_OBJECT

public slots:
    void applicationAvailable()
    {
        QQuickStyle::setStyle(QStringLiteral("Material3"));
        m_clipboard = std::make_unique<ClipboardKeeper>();
    }

    void cleanupTestCase()
    {
        if (m_clipboard)
            m_clipboard->restoreIfChanged();
        m_clipboard.reset();
    }

private:
    std::unique_ptr<ClipboardKeeper> m_clipboard;
};

QUICK_TEST_MAIN_WITH_SETUP(Material3, Setup)

#include "quicktestmain.moc"
