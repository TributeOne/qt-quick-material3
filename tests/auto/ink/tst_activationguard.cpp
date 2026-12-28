// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include <QtQuick/QQuickItem>
#include <QtTest/QTest>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>

// The guard of steppedscene.h against a press that another application takes away
// (SKIP_IF_ACTIVATION_LOST): a press test whose application turns inactive during the
// press is skipped, neither failed nor passed, and one that stays active goes on, also when
// its scene has the first window of the program. Offscreen a loss is a failure. The state is
// fed to the scene by the test, as QGuiApplication's signal feeds it in a real run.

// The press tests, run on their own with their output in a file
class PressTests : public QObject
{
    Q_OBJECT

private slots:
    void firstWindow(); // stays the first one
    void deactivatedDuringThePress();
    void undisturbed();

private:
    void press();
};

static const QByteArray pressScene = "Item { width: 100; height: 80\n"
                                     "MouseArea { objectName: \"area\"; anchors.fill: parent } }";

void PressTests::deactivatedDuringThePress()
{
    SteppedScene scene(pressScene);
    QVERIFY(scene.isValid());
    QQuickItem *area = scene.find("area");
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, {}, QPoint(50, 40));
    QVERIFY(area->property("pressed").toBool());
    scene.step(16);
    scene.applicationStateChanged(Qt::ApplicationInactive);
    scene.applicationStateChanged(Qt::ApplicationActive);
    SKIP_IF_ACTIVATION_LOST(scene);
    QFAIL("The test went on past the guard.");
}

// The program is not active before it has a window, and has lost nothing by that
void PressTests::firstWindow()
{
    QVERIFY(QGuiApplication::allWindows().isEmpty());
    press();
}

void PressTests::undisturbed()
{
    press();
}

void PressTests::press()
{
    SteppedScene scene(pressScene);
    QVERIFY(scene.isValid());
    QQuickItem *area = scene.find("area");
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, {}, QPoint(50, 40));
    scene.step(16);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(area->property("pressed").toBool());
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, {}, QPoint(50, 40));
    QVERIFY(!area->property("pressed").toBool());
}

class tst_ActivationGuard : public QObject
{
    Q_OBJECT

public:
    explicit tst_ActivationGuard(QString pressOutput) : m_pressOutput(std::move(pressOutput)) { }

private slots:
    void lost_data();
    void lost();
    void pressTestSkips();

private:
    QString m_pressOutput;
};

void tst_ActivationGuard::lost_data()
{
    using States = QList<Qt::ApplicationState>;
    constexpr Qt::ApplicationState active = Qt::ApplicationActive;
    constexpr Qt::ApplicationState inactive = Qt::ApplicationInactive;
    QTest::addColumn<States>("states");
    QTest::addColumn<bool>("lost");
    QTest::newRow("active") << States { active } << false;
    QTest::newRow("not yet active") << States { inactive } << false;
    QTest::newRow("hidden, then inactive") << States { Qt::ApplicationHidden, inactive } << false;
    QTest::newRow("becomes active") << States { inactive, active } << false;
    QTest::newRow("is lost") << States { active, inactive } << true;
    QTest::newRow("is lost and comes back") << States { active, inactive, active } << true;
    QTest::newRow("becomes active and is lost") << States { inactive, active, inactive } << true;
    QTest::newRow("suspended") << States { active, Qt::ApplicationSuspended } << true;
}

void tst_ActivationGuard::lost()
{
    QFETCH(QList<Qt::ApplicationState>, states);
    ActivationWatch watch(states.takeFirst());
    for (const Qt::ApplicationState state : std::as_const(states))
        watch.stateChanged(state);
    QTEST(watch.lost(), "lost");
}

void tst_ActivationGuard::pressTestSkips()
{
    const bool offscreen = QGuiApplication::platformName() == QLatin1String("offscreen");
    QFile file(m_pressOutput);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString output = QString::fromUtf8(file.readAll());
    QVERIFY2(output.contains(QLatin1String("PASS   : PressTests::firstWindow()")),
             qPrintable(output));
    QVERIFY2(output.contains(QLatin1String(offscreen ? "FAIL!  : " : "SKIP   : ")
                             + QLatin1String("PressTests::deactivatedDuringThePress()")),
             qPrintable(output));
    QVERIFY2(output.contains(QLatin1String("lost the activation")), qPrintable(output));
    QVERIFY2(output.contains(QLatin1String("PASS   : PressTests::undisturbed()")),
             qPrintable(output));
    QVERIFY2(output.contains(QLatin1String(offscreen ? "Totals: 4 passed, 1 failed, 0 skipped"
                                                     : "Totals: 4 passed, 0 failed, 1 skipped")),
             qPrintable(output));
}

int main(int argc, char *argv[])
{
    qputenv("QSG_RENDER_LOOP", "basic");
    QGuiApplication app(argc, argv);
    SteppedAnimationDriver driver;
    driver.install();
    steppedAnimationDriver() = &driver;

    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;
    const QString pressOutput = dir.filePath(QStringLiteral("presstests.txt"));
    PressTests pressTests;
    QTest::qExec(&pressTests,
                 QStringList { QString::fromLocal8Bit(argv[0]), QStringLiteral("-o"),
                               pressOutput + QStringLiteral(",txt") });

    tst_ActivationGuard test(pressOutput);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_activationguard.moc"
