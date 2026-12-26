// SPDX-License-Identifier: BSD-3-Clause
#include "spring/springs.h"

#include <QtTest/QTest>
#include <QtCore/QMetaProperty>

using Material3::SpringDescription;
using Material3::Springs;
using Material3::Theme;

// Every spring against the source, as the constant C++ code reads and as the property QML
// reads, and the spring of a role under a motion scheme.
class tst_Springs : public QObject
{
    Q_OBJECT

private slots:
    void values_data();
    void values();
    void nothingElse();
    void roles_data();
    void roles();
    void roleThatIsNone();
};

void tst_Springs::values_data()
{
    QTest::addColumn<SpringDescription>("constant");
    QTest::addColumn<double>("stiffness");
    QTest::addColumn<double>("damping");

    // motion_defaults_m3e.g.dart:67-71
    QTest::newRow("standardDefaultSpatial")
            << Springs::standardDefaultSpatial << 700.0 << 47.62352359916263;
    // motion_defaults_m3e.g.dart:80-84
    QTest::newRow("standardFastSpatial")
            << Springs::standardFastSpatial << 1400.0 << 67.34983296193096;
    // motion_defaults_m3e.g.dart:93-97
    QTest::newRow("standardSlowSpatial")
            << Springs::standardSlowSpatial << 300.0 << 31.176914536239796;
    // motion_defaults_m3e.g.dart:106-110
    QTest::newRow("standardDefaultEffects") << Springs::standardDefaultEffects << 1600.0 << 80.0;
    // motion_defaults_m3e.g.dart:119-123
    QTest::newRow("standardFastEffects")
            << Springs::standardFastEffects << 3800.0 << 123.28828005937953;
    // motion_defaults_m3e.g.dart:132-136
    QTest::newRow("standardSlowEffects")
            << Springs::standardSlowEffects << 800.0 << 56.568542494923804;
    // motion_defaults_m3e.g.dart:145-149
    QTest::newRow("expressiveDefaultSpatial")
            << Springs::expressiveDefaultSpatial << 380.0 << 31.189741903388683;
    // motion_defaults_m3e.g.dart:158-162
    QTest::newRow("expressiveFastSpatial")
            << Springs::expressiveFastSpatial << 800.0 << 33.94112549695428;
    // motion_defaults_m3e.g.dart:171-175
    QTest::newRow("expressiveSlowSpatial")
            << Springs::expressiveSlowSpatial << 200.0 << 22.627416997969522;
    // motion_defaults_m3e.g.dart:184-188
    QTest::newRow("expressiveDefaultEffects")
            << Springs::expressiveDefaultEffects << 1600.0 << 80.0;
    // motion_defaults_m3e.g.dart:197-201
    QTest::newRow("expressiveFastEffects")
            << Springs::expressiveFastEffects << 3800.0 << 123.28828005937953;
    // motion_defaults_m3e.g.dart:210-214
    QTest::newRow("expressiveSlowEffects")
            << Springs::expressiveSlowEffects << 800.0 << 56.568542494923804;
}

void tst_Springs::values()
{
    QFETCH(SpringDescription, constant);
    QFETCH(double, stiffness);
    QFETCH(double, damping);

    // every spring of the source has the mass 1
    QCOMPARE(constant.mass(), 1.0);
    QCOMPARE(constant.stiffness(), stiffness);
    QCOMPARE(constant.damping(), damping);
    // the row is named like the property
    const Springs springs;
    const QVariant property = springs.property(QTest::currentDataTag());
    QCOMPARE(property.metaType(), QMetaType::fromType<SpringDescription>());
    QCOMPARE(property.value<SpringDescription>(), constant);
}

// A property that is added gets its row above.
void tst_Springs::nothingElse()
{
    const QMetaObject &type = Springs::staticMetaObject;
    QCOMPARE(type.propertyCount() - type.propertyOffset(), 12);
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i)
        QVERIFY2(type.property(i).isConstant(), type.property(i).name());
}

void tst_Springs::roles_data()
{
    QTest::addColumn<Springs::Role>("role");
    QTest::addColumn<SpringDescription>("standard");
    QTest::addColumn<SpringDescription>("expressive");

    QTest::newRow("DefaultSpatial") << Springs::DefaultSpatial << Springs::standardDefaultSpatial
                                    << Springs::expressiveDefaultSpatial;
    QTest::newRow("FastSpatial") << Springs::FastSpatial << Springs::standardFastSpatial
                                 << Springs::expressiveFastSpatial;
    QTest::newRow("SlowSpatial") << Springs::SlowSpatial << Springs::standardSlowSpatial
                                 << Springs::expressiveSlowSpatial;
    QTest::newRow("DefaultEffects") << Springs::DefaultEffects << Springs::standardDefaultEffects
                                    << Springs::expressiveDefaultEffects;
    QTest::newRow("FastEffects") << Springs::FastEffects << Springs::standardFastEffects
                                 << Springs::expressiveFastEffects;
    QTest::newRow("SlowEffects") << Springs::SlowEffects << Springs::standardSlowEffects
                                 << Springs::expressiveSlowEffects;
}

// The six springs of each scheme, by their roles
void tst_Springs::roles()
{
    QFETCH(Springs::Role, role);
    QFETCH(SpringDescription, standard);
    QFETCH(SpringDescription, expressive);

    QCOMPARE(Springs::spring(Theme::StandardMotion, role), standard);
    QCOMPARE(Springs::spring(Theme::ExpressiveMotion, role), expressive);
    // the row is named like the enumerator
    const QMetaEnum roles = QMetaEnum::fromType<Springs::Role>();
    QCOMPARE(roles.keyCount(), 6);
    QCOMPARE(roles.keyToValue(QTest::currentDataTag()), int(role));
}

// A number that is no role, as QML can give one: said aloud, and the default spatial spring
// of the scheme, never a spring without a mass
void tst_Springs::roleThatIsNone()
{
    QTest::ignoreMessage(QtWarningMsg,
                         "Material3: Springs.spring(): 99 is no role, DefaultSpatial is taken");
    QCOMPARE(Springs::spring(Theme::StandardMotion, Springs::Role(99)),
             Springs::standardDefaultSpatial);
    QTest::ignoreMessage(QtWarningMsg,
                         "Material3: Springs.spring(): -1 is no role, DefaultSpatial is taken");
    QCOMPARE(Springs::spring(Theme::ExpressiveMotion, Springs::Role(-1)),
             Springs::expressiveDefaultSpatial);
}

QTEST_APPLESS_MAIN(tst_Springs)

#include "tst_springs.moc"
