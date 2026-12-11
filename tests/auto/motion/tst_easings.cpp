// SPDX-License-Identifier: BSD-3-Clause
#include "motion/easings.h"

#include <QtTest/QTest>
#include <QtCore/QEasingCurve>
#include <QtCore/QHash>
#include <QtCore/QMetaProperty>
#include <QtCore/QPointF>

#include <limits>

using Material3::Cubic;
using Material3::Easings;

// Every curve against the source: its control points, the list QML reads, and its values.
class tst_Easings : public QObject
{
    Q_OBJECT

private slots:
    void controlPoints_data();
    void controlPoints();
    void nothingElse();
    void transformEnds();
    void transformReference_data();
    void transformReference();
    void transformAgainstEasingCurve_data();
    void transformAgainstEasingCurve();
};

static const QHash<QByteArray, Cubic> &curves()
{
    static const QHash<QByteArray, Cubic> all {
        { "emphasizedAccelerate", Easings::emphasizedAccelerate },
        { "emphasizedDecelerate", Easings::emphasizedDecelerate },
        { "linear", Easings::linear },
        { "standard", Easings::standard },
        { "standardAccelerate", Easings::standardAccelerate },
        { "standardDecelerate", Easings::standardDecelerate },
        { "legacyDecelerate", Easings::legacyDecelerate },
        { "legacyAccelerate", Easings::legacyAccelerate },
        { "legacy", Easings::legacy },
    };
    return all;
}

void tst_Easings::controlPoints_data()
{
    QTest::addColumn<double>("a");
    QTest::addColumn<double>("b");
    QTest::addColumn<double>("c");
    QTest::addColumn<double>("d");

    // motion_defaults_m3.g.dart:162
    QTest::newRow("emphasizedAccelerate") << 0.3 << 0.0 << 0.8 << 0.15;
    // motion_defaults_m3.g.dart:170
    QTest::newRow("emphasizedDecelerate") << 0.05 << 0.7 << 0.1 << 1.0;
    QTest::newRow("linear") << 0.0 << 0.0 << 1.0 << 1.0; // motion_defaults_m3.g.dart:178
    QTest::newRow("standard") << 0.2 << 0.0 << 0.0 << 1.0; // motion_defaults_m3.g.dart:186
    // motion_defaults_m3.g.dart:194
    QTest::newRow("standardAccelerate") << 0.3 << 0.0 << 1.0 << 1.0;
    // motion_defaults_m3.g.dart:202
    QTest::newRow("standardDecelerate") << 0.0 << 0.0 << 0.0 << 1.0;
    QTest::newRow("legacyDecelerate") << 0.0 << 0.0 << 0.2 << 1.0; // motion_defaults_m3.g.dart:210
    QTest::newRow("legacyAccelerate") << 0.4 << 0.0 << 1.0 << 1.0; // motion_defaults_m3.g.dart:218
    QTest::newRow("legacy") << 0.4 << 0.0 << 0.2 << 1.0; // motion_defaults_m3.g.dart:226
}

void tst_Easings::controlPoints()
{
    QFETCH(double, a);
    QFETCH(double, b);
    QFETCH(double, c);
    QFETCH(double, d);

    // the row is named like the constant and the property
    QVERIFY(curves().contains(QTest::currentDataTag()));
    const Cubic curve = curves().value(QTest::currentDataTag());
    QCOMPARE(curve.a, a);
    QCOMPARE(curve.b, b);
    QCOMPARE(curve.c, c);
    QCOMPARE(curve.d, d);

    // what easing.bezierCurve of a QML animation takes: control point 1, control point 2,
    // the end point 1, 1
    const QList<qreal> expected { a, b, c, d, 1.0, 1.0 };
    QCOMPARE(curve.bezierCurve(), expected);
    const Easings easings;
    const QVariant property = easings.property(QTest::currentDataTag());
    QCOMPARE(property.metaType(), QMetaType::fromType<QList<qreal>>());
    QCOMPARE(property.value<QList<qreal>>(), expected);
}

// A property that is added gets its row above.
void tst_Easings::nothingElse()
{
    const QMetaObject &type = Easings::staticMetaObject;
    QCOMPARE(type.propertyCount() - type.propertyOffset(), 9);
    QCOMPARE(curves().size(), 9);
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i)
        QVERIFY2(type.property(i).isConstant(), type.property(i).name());
}

// flutter: animation/curves.dart:92-96 and 407-412
void tst_Easings::transformEnds()
{
    for (const Cubic &curve : curves()) {
        QCOMPARE(curve.transform(0.0), 0.0);
        QCOMPARE(curve.transform(1.0), 1.0);
        QCOMPARE(curve.transform(-0.5), 0.0);
        QCOMPARE(curve.transform(1.5), 1.0);
        QVERIFY(qIsNaN(curve.transform(std::numeric_limits<double>::quiet_NaN())));
    }
}

void tst_Easings::transformReference_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<double>("t");
    QTest::addColumn<double>("expected");

    // The values of the source's algorithm, computed by a second implementation of it:
    // the output of tools/token_reference/cubic_reference.py (see its README to make them
    // again).
    static const struct
    {
        const char *name;
        double t;
        double expected;
    } rows[] = {
        // cubic_reference.py: begin
        { "emphasizedAccelerate", 0.0, 0.0 },
        { "emphasizedAccelerate", 0.001, 1.720711588859558e-06 },
        { "emphasizedAccelerate", 0.1, 0.005432039126753807 },
        { "emphasizedAccelerate", 0.2, 0.02220828831195831 },
        { "emphasizedAccelerate", 0.25, 0.035450139641761774 },
        { "emphasizedAccelerate", 0.3, 0.05166591964662075 },
        { "emphasizedAccelerate", 0.4, 0.09452622830867767 },
        { "emphasizedAccelerate", 0.5, 0.1539977926760912 },
        { "emphasizedAccelerate", 0.6, 0.23429288528859615 },
        { "emphasizedAccelerate", 0.7, 0.33916914463043213 },
        { "emphasizedAccelerate", 0.75, 0.40522859059274197 },
        { "emphasizedAccelerate", 0.8, 0.48203157968819144 },
        { "emphasizedAccelerate", 0.9, 0.6814050674438477 },
        { "emphasizedAccelerate", 0.999, 0.9950275380164385 },
        { "emphasizedAccelerate", 1.0, 1.0 },
        { "emphasizedDecelerate", 0.0, 0.0 },
        { "emphasizedDecelerate", 0.001, 0.016333055496215818 },
        { "emphasizedDecelerate", 0.1, 0.619154542684555 },
        { "emphasizedDecelerate", 0.2, 0.7847760677337645 },
        { "emphasizedDecelerate", 0.25, 0.8323108673095703 },
        { "emphasizedDecelerate", 0.3, 0.866759442538023 },
        { "emphasizedDecelerate", 0.4, 0.9180622100830078 },
        { "emphasizedDecelerate", 0.5, 0.9501265235245228 },
        { "emphasizedDecelerate", 0.6, 0.971647709608078 },
        { "emphasizedDecelerate", 0.7, 0.9857421875 },
        { "emphasizedDecelerate", 0.75, 0.9904293543659151 },
        { "emphasizedDecelerate", 0.8, 0.9941773943603038 },
        { "emphasizedDecelerate", 0.9, 0.9986889907158911 },
        { "emphasizedDecelerate", 0.999, 0.9999997854116373 },
        { "emphasizedDecelerate", 1.0, 1.0 },
        { "linear", 0.0, 0.0 },
        { "linear", 0.001, 0.00072479248046875 },
        { "linear", 0.1, 0.09953975677490234 },
        { "linear", 0.2, 0.19996149837970734 },
        { "linear", 0.25, 0.2497626692056656 },
        { "linear", 0.3, 0.30003297328948975 },
        { "linear", 0.4, 0.400976300239563 },
        { "linear", 0.5, 0.5 },
        { "linear", 0.6, 0.599023699760437 },
        { "linear", 0.7, 0.6999670267105103 },
        { "linear", 0.75, 0.7502373307943344 },
        { "linear", 0.8, 0.8000385016202927 },
        { "linear", 0.9, 0.9004602432250977 },
        { "linear", 0.999, 0.9992752075195312 },
        { "linear", 1.0, 1.0 },
        { "standard", 0.0, 0.0 },
        { "standard", 0.001, 1.1429190635681152e-05 },
        { "standard", 0.1, 0.15625 },
        { "standard", 0.2, 0.5 },
        { "standard", 0.25, 0.607643648982048 },
        { "standard", 0.3, 0.6890753507614136 },
        { "standard", 0.4, 0.8024321794509888 },
        { "standard", 0.5, 0.87738037109375 },
        { "standard", 0.6, 0.9288841318339109 },
        { "standard", 0.7, 0.9632235020399094 },
        { "standard", 0.75, 0.97528076171875 },
        { "standard", 0.8, 0.9848907992709428 },
        { "standard", 0.9, 0.9964777284767479 },
        { "standard", 0.999, 0.9999992849770933 },
        { "standard", 1.0, 1.0 },
        { "standardAccelerate", 0.0, 0.0 },
        { "standardAccelerate", 0.001, 1.1429190635681152e-05 },
        { "standardAccelerate", 0.1, 0.02778942883014679 },
        { "standardAccelerate", 0.2, 0.08962338231503963 },
        { "standardAccelerate", 0.25, 0.12868531048297882 },
        { "standardAccelerate", 0.3, 0.17190612852573395 },
        { "standardAccelerate", 0.4, 0.2666680160909891 },
        { "standardAccelerate", 0.5, 0.3723630905151367 },
        { "standardAccelerate", 0.6, 0.48535342514514923 },
        { "standardAccelerate", 0.7, 0.6047735214233398 },
        { "standardAccelerate", 0.75, 0.667014479637146 },
        { "standardAccelerate", 0.8, 0.7320183515548706 },
        { "standardAccelerate", 0.9, 0.8630510419607162 },
        { "standardAccelerate", 0.999, 0.9992752075195312 },
        { "standardAccelerate", 1.0, 1.0 },
        { "standardDecelerate", 0.0, 0.0 },
        { "standardDecelerate", 0.001, 0.04296875 },
        { "standardDecelerate", 0.1, 0.4473525285720825 },
        { "standardDecelerate", 0.2, 0.6247918158769608 },
        { "standardDecelerate", 0.25, 0.6904420908540487 },
        { "standardDecelerate", 0.3, 0.7450703531503677 },
        { "standardDecelerate", 0.4, 0.828093871474266 },
        { "standardDecelerate", 0.5, 0.8901219572871923 },
        { "standardDecelerate", 0.6, 0.93438720703125 },
        { "standardDecelerate", 0.7, 0.9649958219379187 },
        { "standardDecelerate", 0.75, 0.976267084479332 },
        { "standardDecelerate", 0.8, 0.9852836306672543 },
        { "standardDecelerate", 0.9, 0.9965751077979803 },
        { "standardDecelerate", 0.999, 0.9999992849770933 },
        { "standardDecelerate", 1.0, 1.0 },
        { "legacyDecelerate", 0.0, 0.0 },
        { "legacyDecelerate", 0.001, 0.00286865234375 },
        { "legacyDecelerate", 0.1, 0.3054666519165039 },
        { "legacyDecelerate", 0.2, 0.5 },
        { "legacyDecelerate", 0.25, 0.5788082629442215 },
        { "legacyDecelerate", 0.3, 0.644621729850769 },
        { "legacyDecelerate", 0.4, 0.755372479557991 },
        { "legacyDecelerate", 0.5, 0.8393326997756958 },
        { "legacyDecelerate", 0.6, 0.9022950381040573 },
        { "legacyDecelerate", 0.7, 0.9476436227560043 },
        { "legacyDecelerate", 0.75, 0.9644094705581665 },
        { "legacyDecelerate", 0.8, 0.9777115043252707 },
        { "legacyDecelerate", 0.9, 0.9946197271347046 },
        { "legacyDecelerate", 0.999, 0.9999992849770933 },
        { "legacyDecelerate", 1.0, 1.0 },
        { "legacyAccelerate", 0.0, 0.0 },
        { "legacyAccelerate", 0.001, 2.859160304069519e-06 },
        { "legacyAccelerate", 0.1, 0.0182105153799057 },
        { "legacyAccelerate", 0.2, 0.06561279296875 },
        { "legacyAccelerate", 0.25, 0.09862061031162739 },
        { "legacyAccelerate", 0.3, 0.13590516708791256 },
        { "legacyAccelerate", 0.4, 0.22317485325038433 },
        { "legacyAccelerate", 0.5, 0.32467134296894073 },
        { "legacyAccelerate", 0.6, 0.4386145621538162 },
        { "legacyAccelerate", 0.7, 0.5642944574356079 },
        { "legacyAccelerate", 0.75, 0.6304780691862106 },
        { "legacyAccelerate", 0.8, 0.6999670267105103 },
        { "legacyAccelerate", 0.9, 0.84375 },
        { "legacyAccelerate", 0.999, 0.99713134765625 },
        { "legacyAccelerate", 1.0, 1.0 },
        { "legacy", 0.0, 0.0 },
        { "legacy", 0.001, 2.859160304069519e-06 },
        { "legacy", 0.1, 0.025724157691001892 },
        { "legacy", 0.2, 0.1348644495010376 },
        { "legacy", 0.25, 0.23698604106903076 },
        { "legacy", 0.3, 0.36668479442596436 },
        { "legacy", 0.4, 0.6133738905191422 },
        { "legacy", 0.5, 0.7755804806947708 },
        { "legacy", 0.6, 0.8753712326288223 },
        { "legacy", 0.7, 0.938200181350112 },
        { "legacy", 0.75, 0.9595602750778198 },
        { "legacy", 0.8, 0.97528076171875 },
        { "legacy", 0.9, 0.9943761620670557 },
        { "legacy", 0.999, 0.9999992849770933 },
        { "legacy", 1.0, 1.0 },
        // cubic_reference.py: end
    };
    for (const auto &row : rows) {
        QTest::addRow("%s at %g", row.name, row.t) << QByteArray(row.name) << row.t
                                                   << row.expected;
    }
}

void tst_Easings::transformReference()
{
    QFETCH(QByteArray, name);
    QFETCH(double, t);
    QFETCH(double, expected);

    QVERIFY(curves().contains(name));
    // Both implementations do the same steps in double precision. The margin is for a
    // compiler that contracts a multiplication and an addition into one operation, which
    // changes the last bits.
    const double value = curves().value(name).transform(t);
    QVERIFY2(qAbs(value - expected) <= 1e-9,
             qPrintable(QStringLiteral("%1, expected %2").arg(value, 0, 'g', 17)
                                .arg(expected, 0, 'g', 17)));
}

void tst_Easings::transformAgainstEasingCurve_data()
{
    QTest::addColumn<QByteArray>("name");
    for (auto it = curves().cbegin(); it != curves().cend(); ++it)
        QTest::newRow(it.key().constData()) << it.key();
}

// Against Qt's own Bezier easing with the same control points, which is what a QML
// animation runs when it is given the list. The two do not agree exactly, and by how much
// follows from the source's algorithm: it stops at a point of the curve whose x is closer
// to t than 0.001 (flutter: animation/curves.dart:396, 418) and returns y there. All
// curves rise from start to end, so that y lies between the exact values at t - 0.001 and
// at t + 0.001. Where a curve is steep that is far more than 0.001 (standardDecelerate
// starts vertically), which is why the margin is taken from the curve and not a number.
// 0.0005 on top is for Qt's solution of the cubic, which is itself approximate.
void tst_Easings::transformAgainstEasingCurve()
{
    QFETCH(QByteArray, name);

    const Cubic curve = curves().value(name);
    QEasingCurve exact(QEasingCurve::BezierSpline);
    exact.addCubicBezierSegment(QPointF(curve.a, curve.b), QPointF(curve.c, curve.d),
                                QPointF(1.0, 1.0));

    const double errorBound = 0.001;
    const double margin = 0.0005;
    for (int i = 0; i <= 1000; ++i) {
        const double t = i / 1000.0;
        const double value = curve.transform(t);
        const double low = exact.valueForProgress(qMax(0.0, t - errorBound)) - margin;
        const double high = exact.valueForProgress(qMin(1.0, t + errorBound)) + margin;
        QVERIFY2(value >= low && value <= high,
                 qPrintable(QStringLiteral("at %1: %2 is not within [%3, %4]")
                                    .arg(t)
                                    .arg(value, 0, 'g', 10)
                                    .arg(low, 0, 'g', 10)
                                    .arg(high, 0, 'g', 10)));
    }
}

QTEST_APPLESS_MAIN(tst_Easings)

#include "tst_easings.moc"
