// SPDX-License-Identifier: BSD-3-Clause
// The switch for Qt's garbage collector (tests/shared/wholecollection.cpp) is in the test
// programs, set before main().
#include <QtTest/QTest>

class tst_WholeCollection : public QObject
{
    Q_OBJECT

private slots:
    void isSetBeforeTheFirstEngine()
    {
#if QT_VERSION < QT_VERSION_CHECK(6, 12, 2)
        QVERIFY(qEnvironmentVariableIsSet("QV4_GC_TIMELIMIT"));
#else
        QSKIP("This Qt has the fix of QTBUG-152364");
#endif
    }
};

QTEST_GUILESS_MAIN(tst_WholeCollection)
#include "tst_wholecollection.moc"
