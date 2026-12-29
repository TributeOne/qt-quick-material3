// SPDX-License-Identifier: BSD-3-Clause

// The self-test of material3_pipelines: what it draws and what it says about the rest. It runs
// the program on a few scenes of tools/compare and shows no window.

#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QProcess>
#include <QtCore/QTemporaryDir>
#include <QtTest/QTest>

using namespace Qt::StringLiterals;

namespace {

struct Run
{
    int exitCode = -1;
    QString output; // stdout and stderr
};

} // namespace

class tst_Pipelines : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void onlyMatchesNothing();
    void otherIndex();
    void unreadableIndex();
    void fileWithoutEntry();
    void entryWithoutFile();
    void leftOutAlone();
    void pageAlone();

private:
    Run run(const QStringList &arguments);
    // An index with these scenes, each to be drawn once
    QString index(const QStringList &scenes);

    QTemporaryDir m_dir;
};

void tst_Pipelines::initTestCase()
{
    QVERIFY(m_dir.isValid());
}

Run tst_Pipelines::run(const QStringList &arguments)
{
    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // the program takes the one without windows by itself
    environment.remove(u"QT_QPA_PLATFORM"_s);
    process.setProcessEnvironment(environment);
    process.start(QStringLiteral(PIPELINES_PROGRAM),
                  arguments + QStringList { u"--out"_s, m_dir.filePath(u"kinds.md"_s) });
    Run run;
    if (!process.waitForFinished(120000)) {
        process.kill();
        process.waitForFinished();
        run.output = u"did not end\n"_s;
    } else if (process.exitStatus() == QProcess::NormalExit) {
        run.exitCode = process.exitCode();
    }
    run.output += QString::fromUtf8(process.readAll());
    return run;
}

QString tst_Pipelines::index(const QStringList &scenes)
{
    QJsonArray entries;
    for (const QString &scene : scenes) {
        entries.append(QJsonObject {
                { "id"_L1, scene },
                { "size"_L1, QJsonArray { 240, 120 } },
                { "states"_L1, QJsonArray { u"enabled"_s } },
                { "platforms"_L1, QJsonArray { u"macos"_s } },
                { "themes"_L1, QJsonArray { u"light"_s } },
        });
    }
    const QString path = m_dir.filePath(u"index.json"_s);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write(QJsonDocument(QJsonObject {
                                     { "schema"_L1, 1 },
                                     { "dpr"_L1, 3 },
                                     { "font"_L1, u"roboto"_s },
                                     { "scenes"_L1, entries },
                             })
                       .toJson());
    return path;
}

void tst_Pipelines::onlyMatchesNothing()
{
    const Run run = this->run({ u"--only"_s, u"no_such_part/*"_s });
    QVERIFY2(run.exitCode == 2, qPrintable(run.output));
    QVERIFY2(run.output.contains("no_such_part/*"_L1), qPrintable(run.output));
    // nothing was drawn for it either
    QVERIFY2(!run.output.contains("scenes and pages"_L1), qPrintable(run.output));
}

void tst_Pipelines::otherIndex()
{
    // The index of the tree has this scene for two platforms and in both themes
    const Run run = this->run(
            { u"--index"_s, index({ u"tooltip/above"_s }), u"--only"_s, u"tooltip/above"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QVERIFY2(run.output.contains("1 scenes and pages, 3 basic pictures"_L1),
             qPrintable(run.output));
}

void tst_Pipelines::unreadableIndex()
{
    const QString path = m_dir.filePath(u"none.json"_s);
    const Run run = this->run({ u"--index"_s, path });
    QVERIFY2(run.exitCode == 2, qPrintable(run.output));
    QVERIFY2(run.output.contains(path), qPrintable(run.output));
}

void tst_Pipelines::fileWithoutEntry()
{
    const Run run = this->run(
            { u"--index"_s, index({ u"tooltip/above"_s }), u"--only"_s, u"tooltip/*"_s });
    QVERIFY2(run.exitCode == 1, qPrintable(run.output));
    QVERIFY2(run.output.contains("Not drawn: tooltip/below is not in the index"_L1),
             qPrintable(run.output));
    // neither the helper TooltipScene.qml nor what --only leaves out
    QVERIFY2(run.output.count("Not drawn: "_L1) == 1, qPrintable(run.output));
    QVERIFY2(run.output.contains("1 scenes and pages, "_L1), qPrintable(run.output));
}

void tst_Pipelines::entryWithoutFile()
{
    const QString path = index({ u"tooltip/above"_s, u"tooltip/below"_s, u"tooltip/nowhere"_s,
                                 u"no_such_part/nowhere"_s });
    const Run run = this->run({ u"--index"_s, path, u"--only"_s, u"tooltip/*"_s });
    QVERIFY2(run.exitCode == 1, qPrintable(run.output));
    QVERIFY2(run.output.contains("Not drawn: tooltip/nowhere is in the index"_L1),
             qPrintable(run.output));
    QVERIFY2(run.output.count("Not drawn: "_L1) == 1, qPrintable(run.output));
    QVERIFY2(run.output.contains("2 scenes and pages, "_L1), qPrintable(run.output));
}

void tst_Pipelines::leftOutAlone()
{
    // A new part whose scenes are in no index yet is no mistake in the pattern
    const Run run = this->run(
            { u"--index"_s, index({ u"badge/own"_s }), u"--only"_s, u"tooltip/*"_s });
    QVERIFY2(run.exitCode == 1, qPrintable(run.output));
    QVERIFY2(run.output.contains("Not drawn: tooltip/above "_L1), qPrintable(run.output));
    QVERIFY2(run.output.contains("Not drawn: tooltip/below "_L1), qPrintable(run.output));
    QVERIFY2(run.output.contains("0 scenes and pages, "_L1), qPrintable(run.output));
}

void tst_Pipelines::pageAlone()
{
#ifdef PIPELINES_GALLERY
    // once for macOS and once for iOS
    const Run run = this->run({ u"--only"_s, u"gallery: Divider"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QVERIFY2(run.output.contains("2 scenes and pages, "_L1), qPrintable(run.output));
#else
    QSKIP("Built without the gallery");
#endif
}

QTEST_GUILESS_MAIN(tst_Pipelines)
#include "tst_pipelines.moc"
