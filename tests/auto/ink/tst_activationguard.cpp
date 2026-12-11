// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include <QtQuick/QQuickItem>
#include <QtTest/QTest>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>

// The guard of steppedscene.h against a press that another application takes away
// (SKIP_IF_ACTIVATION_LOST): a press test whose application turns inactive during the
// press is skipped, neither failed nor passed, and one that stays active goes on. The
// state is fed to the scene by the test, as QGuiApplication's signal feeds it in a real
// run.

// The press tests, run on their own with their output in a file
class PressTests : public QObject
{
    Q_OBJECT

private slots:
    void deactivatedDuringThePress();
    void undisturbed();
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

void PressTests::undisturbed()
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
    void pressTestSkips();

private:
    QString m_pressOutput;
};

void tst_ActivationGuard::pressTestSkips()
{
    QFile file(m_pressOutput);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString output = QString::fromUtf8(file.readAll());
    QVERIFY2(output.contains(QLatin1String("SKIP   : PressTests::deactivatedDuringThePress()")),
             qPrintable(output));
    QVERIFY2(output.contains(QLatin1String("lost the activation")), qPrintable(output));
    QVERIFY2(output.contains(QLatin1String("PASS   : PressTests::undisturbed()")),
             qPrintable(output));
    QVERIFY2(output.contains(QLatin1String("Totals: 3 passed, 0 failed, 1 skipped")),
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
