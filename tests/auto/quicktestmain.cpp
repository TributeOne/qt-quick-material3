// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuickTest/quicktest.h>

// The one program that runs every tst_*.qml below tests/auto, with this project's style and
// no fallback style: a control that is not ported yet shows up as Qt's Basic one.
class Setup : public QObject
{
    Q_OBJECT

public slots:
    void applicationAvailable() { QQuickStyle::setStyle(QStringLiteral("Material3")); }
};

QUICK_TEST_MAIN_WITH_SETUP(Material3, Setup)

#include "quicktestmain.moc"
