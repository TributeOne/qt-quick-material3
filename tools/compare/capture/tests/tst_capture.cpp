// SPDX-License-Identifier: BSD-3-Clause

// The self-test of material3_capture. It runs the program on the scenes of
// selftest/scenes, which need no style, and reads what the program wrote.
// The windowed runs show small windows for a moment.

#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QHash>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QLockFile>
#include <QtCore/QProcess>
#include <QtCore/QTemporaryDir>
#include <QtCore/QtEndian>
#include <QtGui/QFontMetricsF>
#include <QtGui/QGuiApplication>
#include <QtGui/QImage>
#include <QtTest/QTest>

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#ifdef Q_OS_UNIX
#  include <signal.h>
#endif

using namespace Qt::StringLiterals;

namespace {

// What an earlier run left in the folder of a series: a header and a picture
// with a number no run of the tests reaches.
bool writeEarlierSeries(const QString &dir)
{
    if (!QDir().mkpath(dir))
        return false;
    for (const QString &name : { u"series.json"_s, u"frame_0099.png"_s }) {
        QFile file(dir + u'/' + name);
        if (!file.open(QIODevice::WriteOnly))
            return false;
    }
    return true;
}

const QColor white(0xff, 0xff, 0xff);
const QColor blue(0x33, 0x66, 0x99);

struct SceneSpec
{
    QString id;
    QStringList states;
};

struct Run
{
    int exitCode = -1;
    QString output; // stdout and stderr
    QString outDir;
    QString platform;
    QJsonObject summary;

    QString captureDir(const QString &id, const QString &state) const
    {
        return u"%1/%2.%3.%4.light"_s.arg(outDir, id, state, platform);
    }

    QByteArray file(const QString &id, const QString &state, const QString &name) const
    {
        QFile file(captureDir(id, state) + u'/' + name);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    QJsonObject measures(const QString &id, const QString &state) const
    {
        return QJsonDocument::fromJson(file(id, state, u"qt.json"_s)).object();
    }

    // [x, y, w, h] of a part; empty when the part or the file is missing.
    QList<double> rect(const QString &id, const QString &state, const QString &part) const
    {
        QList<double> numbers;
        const QJsonArray rect = measures(id, state)["parts"_L1][part]["rect"_L1].toArray();
        for (const QJsonValue &value : rect)
            numbers.append(value.toDouble());
        return numbers;
    }

    QImage picture(const QString &id, const QString &state) const
    {
        return QImage(captureDir(id, state) + "/qt.png"_L1);
    }

    QJsonObject capture(const QString &id, const QString &state) const
    {
        const QJsonArray captures = summary["captures"_L1].toArray();
        for (const QJsonValue &capture : captures) {
            if (capture["scene"_L1] == id && capture["state"_L1] == state)
                return capture.toObject();
        }
        return {};
    }

    QString status(const QString &id, const QString &state) const
    {
        return capture(id, state)["status"_L1].toString();
    }
};

const QStringList offscreen { u"-platform"_s, u"offscreen"_s, u"--measures-only"_s };

// One track.json of a series run: its header, and the directory it lies in
// when that is not the one its header names.
struct TrackSpec
{
    QString id;
    QString scheme;
    int stepMs = 15;
    int frames = 3;
    QJsonObject parts { { "bar"_L1, QJsonObject { { "color"_L1, u"#336699"_s } } } };
    int dpr = 2; // 0 leaves it out of the file
    QString directory;
    QJsonArray size { 240, 120 };
    QJsonValue gesture { QJsonValue::Undefined }; // left out of the file unless set
    QJsonValue still { QJsonValue::Undefined };
};

struct SeriesRun
{
    int exitCode = -1;
    QString output; // stdout and stderr
    QString outDir;
    QJsonObject summary;

    QString dir(const QString &id, const QString &scheme) const
    {
        return u"%1/%2.%3"_s.arg(outDir, id, scheme);
    }

    QJsonObject header(const QString &id, const QString &scheme) const
    {
        QFile file(dir(id, scheme) + "/series.json"_L1);
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object()
                                              : QJsonObject();
    }

    QString framePath(const QString &id, const QString &scheme, int frame) const
    {
        return u"%1/frame_%2.png"_s.arg(dir(id, scheme)).arg(frame, 4, 10, QChar(u'0'));
    }

    QImage frame(const QString &id, const QString &scheme, int frame) const
    {
        return QImage(framePath(id, scheme, frame));
    }

    QJsonObject capture(const QString &id, const QString &scheme) const
    {
        const QJsonArray captures = summary["captures"_L1].toArray();
        for (const QJsonValue &capture : captures) {
            if (capture["scene"_L1] == id && capture["motionScheme"_L1] == scheme)
                return capture.toObject();
        }
        return {};
    }

    QString status(const QString &id, const QString &scheme) const
    {
        return capture(id, scheme)["status"_L1].toString();
    }
};

// Replaces a word in the names of a TrueType font (its 'name' table), in
// both encodings names are stored in. The result is a font whose family the
// system cannot know.
bool renameFont(QByteArray *font, const QByteArray &from, const QByteArray &to)
{
    if (from.size() != to.size() || font->size() < 12)
        return false;
    const auto u16 = [font](qsizetype at) {
        return qFromBigEndian<quint16>(font->constData() + at);
    };
    const auto u32 = [font](qsizetype at) {
        return qFromBigEndian<quint32>(font->constData() + at);
    };
    const int tables = u16(4);
    for (int table = 0; table < tables; ++table) {
        const qsizetype record = 12 + 16 * table;
        if (record + 16 > font->size())
            return false;
        if (font->mid(record, 4) != "name")
            continue;
        const qsizetype offset = u32(record + 8);
        const qsizetype length = u32(record + 12);
        if (offset + length > font->size())
            return false;
        QByteArray wideFrom;
        QByteArray wideTo;
        for (qsizetype i = 0; i < from.size(); ++i) {
            wideFrom.append('\0').append(from.at(i));
            wideTo.append('\0').append(to.at(i));
        }
        QByteArray names = font->mid(offset, length);
        const QByteArray before = names;
        names.replace(wideFrom, wideTo).replace(from, to);
        font->replace(offset, length, names);
        return names != before;
    }
    return false;
}

} // namespace

class tst_Capture : public QObject
{
    Q_OBJECT

private slots:
    void cleanup()
    {
        m_dirs.clear();
        m_indexFont = u"roboto"_s;
        m_indexDpr = 2;
        m_platform = u"macos"_s;
    }

    void rectangle();
    void rectangleOffscreen();
    void text();
    void fontFromFontDir();
    void textOffscreen();
    void scaledText();
    void clippedAtATimePoint_data();
    void clippedAtATimePoint();
    void animationTime_data();
    void animationTime();
    void animationTimeRepeats();
    void animatorTime();
    void timerTime();
    void pointerAndFocus_data();
    void pointerAndFocus();
    void pressPoint_data();
    void pressPoint();
    void pointerTarget_data();
    void pointerTarget();
    void steadyTextCursor();
    void colorSchemeOfTheRun();
    void touchHoversNothing_data();
    void touchHoversNothing();
    void pressGivenUp_data();
    void pressGivenUp();
    void applicationDeactivatedDuringPress_data();
    void applicationDeactivatedDuringPress();
    void focusTakenAway();
    void windowCovered_data();
    void windowCovered();
    void focusInRunsThatOverlap();
    void windowOfARunThatEnded();
    void windowThatStaysOpen();
    void runsLongerThanTheWait();
    void popup_data();
    void popup();
    void notImplemented();
    void failures();
    void only();
    void platformAndThemeFilter();
    void platforms_data();
    void platforms();
    void font();
    void wrongDevicePixelRatio();
    void clipboard();
    void clipboardThatCannotBeSaved();
    void clipboardAfterAFailure();
    void scaleFactorForTheDisplay_data();
    void scaleFactorForTheDisplay();
    void series_data();
    void series();
    void seriesTheme();
    void seriesSettledBeforeTheTrigger();
    void seriesNotImplemented();
    void seriesFailures();
    void seriesGesture_data();
    void seriesGesture();
    void seriesStill();
    void seriesFocusTakenAway();
    void seriesWindowCovered();
    void seriesOnly();
    void seriesThatCannotStart();

private:
    Run run(const QList<SceneSpec> &scenes, const QStringList &arguments = {},
            const QString &scenesDir = QStringLiteral(SELFTEST_SCENES),
            const QStringList &environment = {});
    // run() in two halves, for runs that overlap.
    Run start(QProcess *process, const QList<SceneSpec> &scenes, const QStringList &arguments,
              const QString &scenesDir, const QStringList &environment);
    void finish(QProcess *process, Run *run);
    // The program in its series mode, on tracks written for the run.
    SeriesRun series(const QList<TrackSpec> &tracks, const QStringList &arguments = {},
                     const QString &outDir = {},
                     const QString &scenesDir = QStringLiteral(SELFTEST_SCENES),
                     const QStringList &environment = {});
    static void prepare(QProcess *process, const QStringList &environment);
    static bool waitFor(QProcess *process, QString *output);
    QString newDir();
    bool makeProbeFont();

    // A font of the system under a family name the system does not have, so
    // that only --font-dir can provide it, and a scene set in it.
    QTemporaryDir m_probe;
    QString m_probeFontDir;
    QString m_probeScenesDir;

    std::vector<std::unique_ptr<QTemporaryDir>> m_dirs;
    QString m_indexFont = u"roboto"_s; // "font" of the index run() writes
    int m_indexDpr = 2; // "dpr" of the index run() writes
    QString m_platform = u"macos"_s; // the platform run() captures for
};

QString tst_Capture::newDir()
{
    m_dirs.push_back(std::make_unique<QTemporaryDir>());
    return m_dirs.back()->path();
}

Run tst_Capture::start(QProcess *process, const QList<SceneSpec> &scenes,
                       const QStringList &arguments, const QString &scenesDir,
                       const QStringList &environment)
{
    Run run;
    run.outDir = newDir();
    run.platform = m_platform;

    QJsonArray entries;
    for (const SceneSpec &scene : scenes) {
        entries.append(QJsonObject {
                { "id"_L1, scene.id },
                { "size"_L1, QJsonArray { 240, 120 } },
                { "states"_L1, QJsonArray::fromStringList(scene.states) },
                { "platforms"_L1, QJsonArray { m_platform } },
                { "themes"_L1, QJsonArray { u"light"_s } },
        });
    }
    const QJsonObject index {
        { "schema"_L1, 1 },
        { "dpr"_L1, m_indexDpr },
        { "font"_L1, m_indexFont },
        { "scenes"_L1, entries },
    };
    const QString indexPath = run.outDir + "/index.json"_L1;
    QFile indexFile(indexPath);
    if (!indexFile.open(QIODevice::WriteOnly))
        return run;
    indexFile.write(QJsonDocument(index).toJson());
    indexFile.close();

    prepare(process, environment);
    QStringList all { u"--index"_s, indexPath, u"--scenes"_s, scenesDir, u"--out"_s, run.outDir,
                      u"--target-platform"_s, m_platform, u"--theme"_s, u"light"_s };
    process->start(QStringLiteral(CAPTURE_PROGRAM), all + arguments);
    return run;
}

void tst_Capture::prepare(QProcess *process, const QStringList &environment)
{
    process->setProcessChannelMode(QProcess::MergedChannels);
    QProcessEnvironment processEnvironment = QProcessEnvironment::systemEnvironment();
    processEnvironment.remove(u"QT_QPA_PLATFORM"_s);
    // The display decides, as for a caller who sets nothing.
    processEnvironment.remove(u"QT_SCALE_FACTOR"_s);
    for (const QString &variable : environment)
        processEnvironment.insert(variable.section(u'=', 0, 0), variable.section(u'=', 1));
    process->setProcessEnvironment(processEnvironment);
}

// Whether the program ended by itself; its output either way.
bool tst_Capture::waitFor(QProcess *process, QString *output)
{
    if (!process->waitForFinished(120000)) {
        process->kill();
        process->waitForFinished();
        *output = u"timed out\n"_s;
    }
    *output += QString::fromUtf8(process->readAll());
    return process->exitStatus() == QProcess::NormalExit;
}

void tst_Capture::finish(QProcess *process, Run *run)
{
    if (waitFor(process, &run->output))
        run->exitCode = process->exitCode();
    QFile summary(u"%1/captures.%2.light.json"_s.arg(run->outDir, run->platform));
    if (summary.open(QIODevice::ReadOnly))
        run->summary = QJsonDocument::fromJson(summary.readAll()).object();
}

Run tst_Capture::run(const QList<SceneSpec> &scenes, const QStringList &arguments,
                     const QString &scenesDir, const QStringList &environment)
{
    QProcess process;
    Run run = start(&process, scenes, arguments, scenesDir, environment);
    finish(&process, &run);
    return run;
}

void tst_Capture::rectangle()
{
    const QString id = u"selftest/rect"_s;
    const Run run = this->run({ { id, { u"enabled"_s } } });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    const QJsonObject summary {
        { "schema"_L1, 1 },
        { "platform"_L1, u"macos"_s },
        { "theme"_L1, u"light"_s },
        { "captures"_L1,
          QJsonArray { QJsonObject { { "scene"_L1, id },
                                     { "state"_L1, u"enabled"_s },
                                     { "status"_L1, u"captured"_s } } } },
    };
    QCOMPARE(run.summary, summary);

    const QJsonObject measures = run.measures(id, u"enabled"_s);
    const QJsonObject expected {
        { "schema"_L1, 1 },
        { "scene"_L1, id },
        { "state"_L1, u"enabled"_s },
        { "platform"_L1, u"macos"_s },
        { "theme"_L1, u"light"_s },
        { "font"_L1, u"roboto"_s },
        { "size"_L1, QJsonArray { 240, 120 } },
        { "dpr"_L1, 2 },
        { "parts"_L1,
          QJsonObject { { "box"_L1,
                          QJsonObject { { "kind"_L1, u"surface"_s },
                                        { "rect"_L1, QJsonArray { 70, 40, 100, 40 } } } } } },
    };
    QCOMPARE(measures, expected);

    const QImage picture = run.picture(id, u"enabled"_s);
    QCOMPARE(picture.size(), QSize(480, 240));
    // The PNG header: bit depth 8, color type 6 (RGBA).
    QCOMPARE(run.file(id, u"enabled"_s, u"qt.png"_s).mid(24, 2), QByteArray("\x08\x06"));
    // The box covers the device pixels 140..339 x 80..159.
    QCOMPARE(picture.pixelColor(240, 120), blue);
    QCOMPARE(picture.pixelColor(140, 80), blue);
    QCOMPARE(picture.pixelColor(339, 159), blue);
    QCOMPARE(picture.pixelColor(139, 80), white);
    QCOMPARE(picture.pixelColor(140, 79), white);
    QCOMPARE(picture.pixelColor(340, 159), white);
    QCOMPARE(picture.pixelColor(339, 160), white);
    QCOMPARE(picture.pixelColor(0, 0), white);
    QCOMPARE(picture.pixelColor(479, 239), white);
}

void tst_Capture::rectangleOffscreen()
{
    const QString id = u"selftest/rect"_s;
    const QList<SceneSpec> scenes { { id, { u"enabled"_s } } };
    const Run windowed = run(scenes);
    QVERIFY2(windowed.exitCode == 0, qPrintable(windowed.output));
    const Run measured = run(scenes, offscreen);
    QVERIFY2(measured.exitCode == 0, qPrintable(measured.output));

    QVERIFY(!measured.file(id, u"enabled"_s, u"qt.json"_s).isEmpty());
    QCOMPARE(measured.file(id, u"enabled"_s, u"qt.json"_s),
             windowed.file(id, u"enabled"_s, u"qt.json"_s));
    QVERIFY(!QFile::exists(measured.captureDir(id, u"enabled"_s) + "/qt.png"_L1));
}

void tst_Capture::text()
{
    const QString id = u"selftest/text"_s;
    const Run run = this->run({ { id, { u"enabled"_s } } });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    // What the Text item of the scene is laid out with.
    QFont font = QGuiApplication::font();
    font.setPixelSize(20);
    const QFontMetricsF metrics(font);

    const QJsonObject parts = run.measures(id, u"enabled"_s)["parts"_L1].toObject();
    const QJsonObject label = parts["label"_L1].toObject();
    QCOMPARE(label["kind"_L1], u"text"_s);
    const QList<double> rect = run.rect(id, u"enabled"_s, u"label"_s);
    QCOMPARE(rect.size(), 4);
    QCOMPARE(rect.at(0), 30.0);
    QCOMPARE(rect.at(1), 20.0);
    // The box is the line (its height is the font's line height), not the ink.
    QVERIFY2(qAbs(rect.at(2) - metrics.horizontalAdvance(u"Hamburg"_s)) <= 1.0,
             qPrintable(QString::number(rect.at(2))));
    QVERIFY2(qAbs(rect.at(3) - metrics.height()) <= 1.0, qPrintable(QString::number(rect.at(3))));
    QVERIFY(label["baseline"_L1].isDouble());
    const double baseline = label["baseline"_L1].toDouble();
    QVERIFY2(qAbs(baseline - (20.0 + metrics.ascent())) <= 1.0,
             qPrintable(QString::number(baseline)));

    // The same line centered in a box of 50 at y = 60: the box is the item's,
    // the baseline moves with the line.
    const QList<double> boxed = run.rect(id, u"enabled"_s, u"boxed"_s);
    QCOMPARE(boxed.mid(0, 2), (QList<double> { 30.0, 60.0 }));
    QCOMPARE(boxed.at(2), rect.at(2));
    QCOMPARE(boxed.at(3), 50.0);
    const double boxedBaseline = parts["boxed"_L1]["baseline"_L1].toDouble();
    const double centered = 60.0 + (50.0 - rect.at(3)) / 2 + (baseline - 20.0);
    QVERIFY2(qAbs(boxedBaseline - centered) <= 0.501, qPrintable(QString::number(boxedBaseline)));

    // The picture has ink where the line is and none above it.
    const QImage picture = run.picture(id, u"enabled"_s);
    bool ink = false;
    for (int x = 60; x < 60 + int(rect.at(2) * 2); ++x)
        ink = ink || picture.pixelColor(x, int(baseline * 2) - 6) != white;
    QVERIFY(ink);
    QCOMPARE(picture.pixelColor(70, 20), white);
}

bool tst_Capture::makeProbeFont()
{
    if (!m_probeFontDir.isEmpty())
        return true;
    struct Candidate
    {
        QString file;
        QByteArray word;
    };
    const QList<Candidate> candidates {
        { u"/System/Library/Fonts/Supplemental/Arial.ttf"_s, "Arial" },
        { u"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"_s, "DejaVu" },
        { u"/usr/share/fonts/dejavu/DejaVuSans.ttf"_s, "DejaVu" },
        { u"C:/Windows/Fonts/arial.ttf"_s, "Arial" },
    };
    QByteArray font;
    for (const Candidate &candidate : candidates) {
        QFile file(candidate.file);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        font = file.readAll();
        if (renameFont(&font, candidate.word, "Zq" + candidate.word.mid(2)))
            break;
        font.clear();
    }
    if (font.isEmpty())
        return false;

    const QString fontDir = m_probe.filePath(u"fonts"_s);
    const QString scenesDir = m_probe.filePath(u"scenes"_s);
    if (!QDir().mkpath(fontDir) || !QDir().mkpath(scenesDir + "/selftest"_L1))
        return false;
    QFile fontFile(fontDir + "/probe.ttf"_L1);
    // Not a font: the program must leave it alone.
    QFile note(fontDir + "/LICENSE.txt"_L1);
    if (!fontFile.open(QIODevice::WriteOnly) || fontFile.write(font) != font.size()
        || !note.open(QIODevice::WriteOnly)) {
        return false;
    }
    fontFile.close();

    // The program prints what it loaded: "font  probe.ttf  <families>".
    const Run probe = run({}, offscreen + QStringList { u"--font-dir"_s, fontDir });
    const QString marker = u"font  probe.ttf  "_s;
    const qsizetype at = probe.output.indexOf(marker);
    if (probe.exitCode != 0 || at < 0)
        return false;
    const QString family = probe.output.mid(at + marker.size()).section(u'\n', 0, 0).trimmed();
    if (!family.startsWith("Zq"_L1))
        return false;

    // The scene checks itself that the family it asked for is the one in use.
    QFile scene(scenesDir + "/selftest/font.qml"_L1);
    if (!scene.open(QIODevice::WriteOnly))
        return false;
    scene.write(uR"(import QtQuick
import Material3Compare

Scene {
    parts: ({ label: text(label) })

    Text {
        id: label

        font.family: "%1"
        font.pixelSize: 20
        text: "Hamburg"

        Component.onCompleted: {
            if (fontInfo.family !== font.family)
                console.error("the font in use is " + fontInfo.family);
        }
    }
}
)"_s.arg(family).toUtf8());
    m_probeFontDir = fontDir;
    m_probeScenesDir = scenesDir;
    return true;
}

void tst_Capture::fontFromFontDir()
{
    if (!makeProbeFont())
        QSKIP("No known TrueType font file on this system");
    const QString id = u"selftest/font"_s;
    const QList<SceneSpec> scenes { { id, { u"enabled"_s } } };

    const Run with = run(scenes, offscreen + QStringList { u"--font-dir"_s, m_probeFontDir },
                         m_probeScenesDir);
    QVERIFY2(with.exitCode == 0, qPrintable(with.output));
    QCOMPARE(with.status(id, u"enabled"_s), u"captured"_s);

    // Without the font directory the family does not exist.
    const Run without = run(scenes, offscreen, m_probeScenesDir);
    QCOMPARE(without.exitCode, 1);
    QCOMPARE(without.status(id, u"enabled"_s), u"failed"_s);
    QVERIFY(without.capture(id, u"enabled"_s)["message"_L1].toString().contains(
            "the font in use is"_L1));
}

void tst_Capture::textOffscreen()
{
    // Text in a font that is named and loaded from a file is laid out the
    // same without a screen. (The default font is not: the offscreen platform
    // plugin has another one, which is why the scene names its family.)
    if (!makeProbeFont())
        QSKIP("No known TrueType font file on this system");
    const QString id = u"selftest/font"_s;
    const QList<SceneSpec> scenes { { id, { u"enabled"_s } } };
    const QStringList fontDir { u"--font-dir"_s, m_probeFontDir };
    const Run windowed = run(scenes, fontDir, m_probeScenesDir);
    QVERIFY2(windowed.exitCode == 0, qPrintable(windowed.output));
    const Run measured = run(scenes, offscreen + fontDir, m_probeScenesDir);
    QVERIFY2(measured.exitCode == 0, qPrintable(measured.output));
    QVERIFY(windowed.rect(id, u"enabled"_s, u"label"_s).value(2) > 0);
    QCOMPARE(measured.file(id, u"enabled"_s, u"qt.json"_s),
             windowed.file(id, u"enabled"_s, u"qt.json"_s));
}

void tst_Capture::scaledText()
{
    // Two lines of the same text, both 20 px: "plain" at (30, 20), and
    // "scaled" at (30, 60) with a scale of 0.75 around its top left corner.
    const QString id = u"selftest/scaled_text"_s;
    const Run run = this->run({ { id, { u"enabled"_s } } });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    QFont font = QGuiApplication::font();
    font.setPixelSize(20);
    const QFontMetricsF metrics(font);

    const QJsonObject parts = run.measures(id, u"enabled"_s)["parts"_L1].toObject();
    const QList<double> plain = run.rect(id, u"enabled"_s, u"plain"_s);
    QCOMPARE(plain.size(), 4);
    QCOMPARE(plain.mid(0, 2), (QList<double> { 30.0, 20.0 }));
    // Without a scale the baseline is the box's top plus the line's ascent.
    const double ascent = parts["plain"_L1]["baseline"_L1].toDouble() - 20.0;
    QVERIFY2(qAbs(ascent - metrics.ascent()) <= 1.0, qPrintable(QString::number(ascent)));

    // The scaled box keeps its top left corner and is 0.75 times as large;
    // the baseline is 0.75 times the ascent below its top. Measures are
    // written with three decimals.
    const QList<double> scaled = run.rect(id, u"enabled"_s, u"scaled"_s);
    QCOMPARE(scaled.size(), 4);
    QCOMPARE(scaled.mid(0, 2), (QList<double> { 30.0, 60.0 }));
    QVERIFY2(qAbs(scaled.at(2) - plain.at(2) * 0.75) <= 0.002,
             qPrintable(QString::number(scaled.at(2))));
    QVERIFY2(qAbs(scaled.at(3) - plain.at(3) * 0.75) <= 0.002,
             qPrintable(QString::number(scaled.at(3))));
    const double scaledBaseline = parts["scaled"_L1]["baseline"_L1].toDouble();
    QVERIFY2(qAbs(scaledBaseline - (60.0 + ascent * 0.75)) <= 0.002,
             qPrintable(QString::number(scaledBaseline)));
}

void tst_Capture::clippedAtATimePoint_data()
{
    animationTime_data();
}

void tst_Capture::clippedAtATimePoint()
{
    // The scene is 240 x 120. Its box is 100 x 40 at (70, 100) and its line
    // of text is at (10, 110): both are half below the bottom edge. In the
    // states "gone" they are at y = 130, below the scene altogether.
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/clipped"_s;
    const Run run = this->run(
            { { id, { u"enabled"_s, u"shown-0000"_s, u"gone"_s, u"gone-0000"_s } } }, arguments);

    using Box = QList<double>;
    // A settled state reports the whole box, also where it leaves the scene.
    QCOMPARE(run.status(id, u"enabled"_s), u"captured"_s);
    QCOMPARE(run.rect(id, u"enabled"_s, u"box"_s), (Box { 70, 100, 100, 40 }));
    const Box line = run.rect(id, u"enabled"_s, u"label"_s);
    QCOMPARE(line.size(), 4);
    QCOMPARE(line.mid(0, 2), (Box { 10, 110 }));
    QVERIFY2(line.at(3) > 10.0, qPrintable(QString::number(line.at(3))));
    QCOMPARE(run.status(id, u"gone"_s), u"captured"_s);
    QCOMPARE(run.rect(id, u"gone"_s, u"box"_s), (Box { 70, 130, 100, 40 }));

    // At a time point a part is what is inside the scene.
    QCOMPARE(run.status(id, u"shown-0000"_s), u"captured"_s);
    QCOMPARE(run.rect(id, u"shown-0000"_s, u"box"_s), (Box { 70, 100, 100, 20 }));
    QCOMPARE(run.rect(id, u"shown-0000"_s, u"label"_s), (Box { 10, 110, line.at(2), 10 }));
    // The baseline stays where the line has it, here below the scene.
    const auto baseline = [&](const QString &state) {
        return run.measures(id, state)["parts"_L1]["label"_L1]["baseline"_L1].toDouble();
    };
    QVERIFY2(baseline(u"enabled"_s) > 120.0, qPrintable(QString::number(baseline(u"enabled"_s))));
    QCOMPARE(baseline(u"shown-0000"_s), baseline(u"enabled"_s));

    // A part that is not in the scene at all at a time point is an error.
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(id, u"gone-0000"_s), u"failed"_s);
    QVERIFY2(run.capture(id, u"gone-0000"_s)["message"_L1].toString().contains(
                     "part \"box\" at 70, 130, 100 x 40 is outside the scene of 240 x 120"_L1),
             qPrintable(run.output));
}

void tst_Capture::animationTime_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::newRow("windowed") << QStringList();
    QTest::newRow("offscreen") << offscreen;
}

void tst_Capture::animationTime()
{
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/timeline"_s;
    const QStringList states { u"enabled"_s,      u"pressed-0000"_s,  u"pressed-0075"_s,
                               u"pressed-0150"_s, u"pressed-0300"_s,  u"pressed-0999"_s,
                               u"released-0000"_s, u"released-0050"_s, u"released-0400"_s };
    const Run run = this->run({ { id, states } }, arguments);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    const auto bar = [&](const QString &state) { return run.rect(id, state, u"bar"_s).mid(0, 2); };
    using Position = QList<double>;
    QCOMPARE(bar(u"enabled"_s), (Position { 0, 0 }));
    // 300 ms to the right, linearly, from the press on.
    QCOMPARE(bar(u"pressed-0000"_s), (Position { 0, 0 }));
    QCOMPARE(bar(u"pressed-0075"_s), (Position { 50, 0 }));
    QCOMPARE(bar(u"pressed-0150"_s), (Position { 100, 0 }));
    QCOMPARE(bar(u"pressed-0300"_s), (Position { 200, 0 }));
    QCOMPARE(bar(u"pressed-0999"_s), (Position { 200, 0 }));
    // The release comes 200 ms after the press; 200 ms down from then on.
    QCOMPARE(bar(u"released-0000"_s), (Position { 133.333, 0 }));
    QCOMPARE(bar(u"released-0050"_s), (Position { 166.667, 25 }));
    QCOMPARE(bar(u"released-0400"_s), (Position { 200, 100 }));

    if (arguments.isEmpty()) {
        // The bar is 20 x 20 at (100, 0): device pixels 200..239.
        const QImage picture = run.picture(id, u"pressed-0150"_s);
        QCOMPARE(picture.pixelColor(200, 10), blue);
        QCOMPARE(picture.pixelColor(239, 10), blue);
        QCOMPARE(picture.pixelColor(199, 10), white);
        QCOMPARE(picture.pixelColor(240, 10), white);
    }
}

void tst_Capture::animationTimeRepeats()
{
    const QString id = u"selftest/timeline"_s;
    const QList<SceneSpec> scenes { { id, { u"pressed-0150"_s, u"released-0050"_s } } };
    const Run first = run(scenes);
    QVERIFY2(first.exitCode == 0, qPrintable(first.output));
    const Run second = run(scenes);
    QVERIFY2(second.exitCode == 0, qPrintable(second.output));
    for (const QString &state : scenes.at(0).states) {
        QVERIFY(!first.file(id, state, u"qt.png"_s).isEmpty());
        QCOMPARE(first.file(id, state, u"qt.png"_s), second.file(id, state, u"qt.png"_s));
        QCOMPARE(first.file(id, state, u"qt.json"_s), second.file(id, state, u"qt.json"_s));
    }
}

void tst_Capture::animatorTime()
{
    // An Animator does not change the item's x while it runs, so only the
    // picture shows where the bar is: 20 wide, from 0 to 200 in 300 ms.
    const QString id = u"selftest/animator"_s;
    const Run run = this->run(
            { { id, { u"pressed-0000"_s, u"pressed-0150"_s, u"pressed-0300"_s } } });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    const auto barLeft = [&](const QString &state) {
        const QImage picture = run.picture(id, state);
        for (int x = 0; x < picture.width(); ++x) {
            if (picture.pixelColor(x, 10) == blue)
                return x;
        }
        return -1;
    };
    QCOMPARE(barLeft(u"pressed-0000"_s), 0);
    QCOMPARE(barLeft(u"pressed-0150"_s), 200);
    QCOMPARE(barLeft(u"pressed-0300"_s), 400);
}

void tst_Capture::timerTime()
{
    // A Timer alone is a pause to Qt's animation system, which then leaves
    // the animation driver for the wall clock unless the program prevents it.
    const QString id = u"selftest/timer"_s;
    const Run run = this->run(
            { { id, { u"pressed-0099"_s, u"pressed-0100"_s, u"pressed-0500"_s } } }, offscreen);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.rect(id, u"pressed-0099"_s, u"flag"_s).at(2), 10.0);
    QCOMPARE(run.rect(id, u"pressed-0100"_s, u"flag"_s).at(2), 20.0);
    QCOMPARE(run.rect(id, u"pressed-0500"_s, u"flag"_s).at(2), 20.0);
}

void tst_Capture::pointerAndFocus_data()
{
    animationTime_data();
}

void tst_Capture::pointerAndFocus()
{
    QFETCH(QStringList, arguments);
    const QString pointer = u"selftest/pointer"_s;
    const QString control = u"selftest/control"_s;
    const QStringList states { u"enabled"_s,      u"hovered"_s,       u"focused"_s,
                               u"hovered_focused"_s, u"pressed-0050"_s, u"released-0050"_s,
                               u"other"_s };
    const Run run = this->run({ { pointer, states }, { control, states } }, arguments);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    // A mark is 20 wide while its condition holds, 10 wide otherwise.
    const auto marks = [&](const QString &id, const QString &state, const QStringList &parts) {
        QList<double> widths;
        for (const QString &part : parts)
            widths.append(run.rect(id, state, part).value(2));
        return widths;
    };
    using Marks = QList<double>;

    // Pointer handlers: hovered by a mouse, hovered by any pointer, pressed.
    const QStringList handlers { u"hoverMark"_s, u"anyHoverMark"_s, u"pressMark"_s };
    QCOMPARE(marks(pointer, u"enabled"_s, handlers), (Marks { 10, 10, 10 }));
    QCOMPARE(marks(pointer, u"hovered"_s, handlers), (Marks { 20, 20, 10 }));
    QCOMPARE(marks(pointer, u"hovered_focused"_s, handlers), (Marks { 20, 20, 10 }));
    // The press is a touch and held. A HoverHandler that accepts every device
    // counts the finger as hovering; one for the mouse does not.
    QCOMPARE(marks(pointer, u"pressed-0050"_s, handlers), (Marks { 10, 20, 20 }));
    QCOMPARE(marks(pointer, u"released-0050"_s, handlers), (Marks { 10, 10, 10 }));
    // A state the program does not know changes nothing by itself, and
    // nothing of the captures before it is left.
    QCOMPARE(marks(pointer, u"other"_s, handlers), (Marks { 10, 10, 10 }));

    // A control: focus (20 visual focus, 15 active focus only), hovered, down.
    const QStringList button { u"focusMark"_s, u"hoverMark"_s, u"pressMark"_s };
    QCOMPARE(marks(control, u"enabled"_s, button), (Marks { 10, 10, 10 }));
    QCOMPARE(marks(control, u"hovered"_s, button), (Marks { 10, 20, 10 }));
    QCOMPARE(marks(control, u"focused"_s, button), (Marks { 20, 10, 10 }));
    // Both at once: the focus as the tab key gives it, and the mouse on it.
    QCOMPARE(marks(control, u"hovered_focused"_s, button), (Marks { 20, 20, 10 }));
    QCOMPARE(marks(control, u"pressed-0050"_s, button), (Marks { 10, 10, 20 }));
    QCOMPARE(marks(control, u"released-0050"_s, button), (Marks { 10, 10, 10 }));
    QCOMPARE(marks(control, u"other"_s, button), (Marks { 10, 10, 10 }));
}

void tst_Capture::pressPoint_data()
{
    animationTime_data();
}

void tst_Capture::pressPoint()
{
    // The button is 100 x 40 at (70, 40); the dot is where it was pressed.
    // Without a press point that is the button's center, with one it is that
    // far from the button's top left corner.
    QFETCH(QStringList, arguments);
    const QString center = u"selftest/press_center"_s;
    const QString point = u"selftest/press_point"_s;
    const QStringList states { u"enabled"_s, u"pressed-0050"_s, u"released-0050"_s };
    const Run run = this->run({ { center, states }, { point, states } }, arguments);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    const auto dot = [&](const QString &id, const QString &state) {
        return run.rect(id, state, u"dot"_s).mid(0, 2);
    };
    using Position = QList<double>;
    QCOMPARE(dot(center, u"enabled"_s), (Position { 70, 40 }));
    QCOMPARE(dot(center, u"pressed-0050"_s), (Position { 120, 60 }));
    QCOMPARE(dot(center, u"released-0050"_s), (Position { 120, 60 }));
    QCOMPARE(dot(point, u"enabled"_s), (Position { 70, 40 }));
    QCOMPARE(dot(point, u"pressed-0050"_s), (Position { 94, 56 }));
    QCOMPARE(dot(point, u"released-0050"_s), (Position { 94, 56 }));

    // A press point that is no point.
    const Run wrong = this->run({ { u"selftest/press_point_wrong"_s, { u"pressed-0050"_s } } },
                                arguments);
    QCOMPARE(wrong.exitCode, 1);
    QVERIFY2(wrong.capture(u"selftest/press_point_wrong"_s, u"pressed-0050"_s)["message"_L1]
                     .toString()
                     .contains("pressPoint is not a point"_L1),
             qPrintable(wrong.output));
}

void tst_Capture::pointerTarget_data()
{
    animationTime_data();
}

void tst_Capture::pointerTarget()
{
    // A state of the scene's own, for which the scene names an item the mouse
    // has to rest on: the second item of a menu the scene opens, or a pad of
    // the scene itself.
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/pointer_target"_s;
    const QStringList states { u"open"_s, u"item_hovered"_s, u"item_hovered-0100"_s,
                               u"pad_hovered"_s, u"hovered"_s };
    const Run run = this->run({ { id, states } }, arguments);
    // "hovered" is the program's and needs the target, which the scene lacks.
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(id, u"hovered"_s), u"failed"_s);

    // A mark is 20 wide while its condition holds, 10 wide otherwise: the
    // first item highlighted, the second item highlighted, the pad hovered.
    const auto marks = [&](const QString &state) {
        QList<double> widths;
        for (const QString &part : { u"firstMark"_s, u"secondMark"_s, u"padMark"_s })
            widths.append(run.rect(id, state, part).value(2));
        return widths;
    };
    using Marks = QList<double>;
    QCOMPARE(run.status(id, u"open"_s), u"captured"_s);
    QCOMPARE(marks(u"open"_s), (Marks { 10, 10, 10 }));
    QCOMPARE(marks(u"item_hovered"_s), (Marks { 10, 20, 10 }));
    // A time point is the scene's alone: the pointer stays away.
    QCOMPARE(marks(u"item_hovered-0100"_s), (Marks { 10, 10, 10 }));
    QCOMPARE(marks(u"pad_hovered"_s), (Marks { 10, 10, 20 }));

    // The item is in the popup, at (120, 50) of the scene.
    QCOMPARE(run.rect(id, u"item_hovered"_s, u"second"_s), (QList<double> { 120, 50, 100, 30 }));
    if (arguments.isEmpty()) {
        // The picture shows the item highlighted: device pixels 240..439 x 100..159.
        const QImage picture = run.picture(id, u"item_hovered"_s);
        QCOMPARE(picture.pixelColor(340, 130), blue);
        QCOMPARE(picture.pixelColor(340, 70), QColor(0xcc, 0xcc, 0xcc));
        QCOMPARE(run.picture(id, u"open"_s).pixelColor(340, 130), QColor(0xcc, 0xcc, 0xcc));
    }
}

void tst_Capture::colorSchemeOfTheRun()
{
    // The application reports the opposite of the run's theme as its color
    // scheme, whatever the desktop's appearance is. The references do not
    // depend on the desktop, and content that took its brightness from the
    // application's color scheme instead of from the theme in effect would
    // then show the wrong one in every run and deviate, instead of matching
    // by chance on a desktop with the same appearance. run() captures light.
    // Windowed only: the offscreen platform ignores the override and reports
    // no color scheme at all, which matters for no measure.
    const QString id = u"selftest/color_scheme"_s;
    const Run run = this->run({ { id, { u"enabled"_s } } });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.rect(id, u"enabled"_s, u"schemeMark"_s).value(2), 30.0);
}

void tst_Capture::steadyTextCursor()
{
    // Qt blinks the text cursor on the wall clock, and a capture takes a time
    // on that clock which nothing defines. The program switches the blinking
    // off: the cursor of a focused input is in every picture. The longest of
    // these captures lasts well beyond one period of the blinking.
    const QString id = u"selftest/cursor"_s;
    const QStringList states { u"editing-0000"_s, u"editing-0300"_s, u"editing-0700"_s,
                               u"editing-1200"_s, u"editing-2000"_s };
    const Run run = this->run({ { id, states } });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    for (const QString &state : states) {
        QCOMPARE(run.rect(id, state, u"focusMark"_s).value(2), 20.0);
        // The input is 100 x 40 at (40, 40) and empty: all ink is the cursor.
        const QImage picture = run.picture(id, state);
        QCOMPARE(picture.size(), QSize(480, 240));
        int ink = 0;
        for (int y = 80; y < 160; ++y) {
            for (int x = 80; x < 280; ++x)
                ink += picture.pixelColor(x, y) != white ? 1 : 0;
        }
        QVERIFY2(ink > 0, qPrintable(state));
    }
}

void tst_Capture::touchHoversNothing_data()
{
    animationTime_data();
}

void tst_Capture::touchHoversNothing()
{
    // While a scene is animated, Qt Quick delivers a mouse hover at the place
    // of the last touch, at a frame that depends on the wall clock. The mark
    // records whether the button or a mouse-only HoverHandler was ever
    // hovered during the capture.
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/touch_hover"_s;
    const QStringList states { u"pressed-0200"_s, u"pressed-0300"_s,  u"pressed-0400"_s,
                               u"pressed-0600"_s, u"released-0100"_s, u"released-0300"_s };
    const Run run = this->run({ { id, states } }, arguments);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    for (const QString &state : states) {
        QCOMPARE(run.rect(id, state, u"hoverMark"_s).value(2), 10.0);
        QCOMPARE(run.rect(id, state, u"pressMark"_s).value(2),
                 state.startsWith("pressed"_L1) ? 20.0 : 10.0);
    }
}

void tst_Capture::pressGivenUp_data()
{
    animationTime_data();
}

void tst_Capture::pressGivenUp()
{
    // A press that ends before the program lifts the touch is not the press
    // the state names: the picture would show a release at a time nothing
    // defines. Such a capture is taken again, and fails when the press is
    // lost every time. The scene gives the press up 100 ms after it began.
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/press_given_up"_s;
    const QStringList states { u"pressed-0050"_s, u"pressed-0300"_s, u"released-0050"_s };
    const Run run = this->run({ { id, states }, { u"selftest/rect"_s, { u"enabled"_s } } },
                              arguments);
    QCOMPARE(run.exitCode, 1);
    // Still held at 50 ms.
    QCOMPARE(run.status(id, u"pressed-0050"_s), u"captured"_s);
    QCOMPARE(run.rect(id, u"pressed-0050"_s, u"pressMark"_s).value(2), 20.0);
    // Lost at 100 ms: before the capture at 300 ms, and before the release
    // at 200 ms.
    for (const QString &state : { u"pressed-0300"_s, u"released-0050"_s }) {
        QCOMPARE(run.status(id, state), u"failed"_s);
        QVERIFY2(run.capture(id, state)["message"_L1].toString().contains(
                         "the press was given up"_L1),
                 qPrintable(run.output));
        // No files of a capture that failed.
        QVERIFY(run.file(id, state, u"qt.json"_s).isEmpty());
    }
    // Each was taken three times.
    QCOMPARE(run.output.count("is taken again"_L1), 4);
    QCOMPARE(run.status(u"selftest/rect"_s, u"enabled"_s), u"captured"_s);
}

void tst_Capture::applicationDeactivatedDuringPress_data()
{
    animationTime_data();
}

void tst_Capture::applicationDeactivatedDuringPress()
{
    // When another application becomes the active one on the desktop, the
    // platform plugin reports the program as inactive, and Qt Quick then takes
    // every held pointer away from its item: a press ends in the middle of a
    // capture. The program keeps the desktop's report away from Qt. With the
    // variable set, the program itself reports to Qt what the plugin reports,
    // active and then inactive, while it holds the touch.
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/press_kept"_s;
    const QStringList states { u"pressed-0300"_s, u"released-0050"_s };
    const Run run =
            this->run({ { id, states } }, arguments, QStringLiteral(SELFTEST_SCENES),
                      { u"MATERIAL3_CAPTURE_SELFTEST=deactivate-during-press"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QVERIFY2(!run.output.contains("is taken again"_L1), qPrintable(run.output));
    // Still down at the end of the held press.
    QCOMPARE(run.rect(id, u"pressed-0300"_s, u"pressMark"_s).value(2), 20.0);
    // Held until the program lifted it: the button was clicked.
    QCOMPARE(run.rect(id, u"released-0050"_s, u"pressMark"_s).value(2), 10.0);
    QCOMPARE(run.rect(id, u"released-0050"_s, u"clickMark"_s).value(2), 20.0);
}

void tst_Capture::windowCovered_data()
{
    animationTime_data();
}

// A window that another one covers for a moment is exposed again when the picture is taken,
// but a component may have ended its motion meanwhile, since nobody saw it. Such a capture is
// taken again, and fails when that happens every time. With the variable set, the program
// itself reports to Qt what the platform plugin reports then.
void tst_Capture::windowCovered()
{
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/timeline"_s;
    const Run run = this->run({ { id, { u"pressed-0100"_s } },
                                { u"selftest/rect"_s, { u"enabled"_s } } },
                              arguments, QStringLiteral(SELFTEST_SCENES),
                              { u"MATERIAL3_CAPTURE_SELFTEST=cover-during-capture"_s });
    QCOMPARE(run.exitCode, 1);
    for (const auto &[scene, state] : { std::pair(id, u"pressed-0100"_s),
                                        std::pair(u"selftest/rect"_s, u"enabled"_s) }) {
        QCOMPARE(run.status(scene, state), u"failed"_s);
        QVERIFY2(run.capture(scene, state)["message"_L1].toString().contains(
                         "the capture window was covered"_L1),
                 qPrintable(run.output));
        QVERIFY(run.file(scene, state, u"qt.json"_s).isEmpty());
    }
    // Each was taken three times.
    QCOMPARE(run.output.count("is taken again"_L1), 4);
}

void tst_Capture::focusTakenAway()
{
    // A capture during which another window took the focus is taken again,
    // and fails when that happens every time.
    const QString id = u"selftest/focus_thief"_s;
    const Run run = this->run({ { id, { u"enabled"_s } }, { u"selftest/rect"_s, { u"enabled"_s } } },
                              offscreen);
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(id, u"enabled"_s), u"failed"_s);
    QVERIFY2(run.capture(id, u"enabled"_s)["message"_L1].toString().contains(
                     "another window took the focus"_L1),
             qPrintable(run.output));
    QCOMPARE(run.status(u"selftest/rect"_s, u"enabled"_s), u"captured"_s);
}

void tst_Capture::focusInRunsThatOverlap()
{
    // The focus of a capture is the program's own: it does not depend on the
    // capture window being the active window of the desktop, which only one
    // window is at a time. Three runs at once all show a focused target.
    const QString pointer = u"selftest/pointer"_s;
    const QString control = u"selftest/control"_s;
    const QList<SceneSpec> scenes { { control, { u"focused"_s } }, { pointer, { u"focused"_s } } };
    constexpr int count = 3;
    QProcess processes[count];
    Run runs[count];
    for (int i = 0; i < count; ++i)
        runs[i] = start(&processes[i], scenes, {}, QStringLiteral(SELFTEST_SCENES), {});
    for (int i = 0; i < count; ++i)
        finish(&processes[i], &runs[i]);
    for (const Run &run : runs) {
        QVERIFY2(run.exitCode == 0, qPrintable(run.output));
        QCOMPARE(run.rect(control, u"focused"_s, u"focusMark"_s).value(2), 20.0);
        QVERIFY2(!run.output.contains("took the focus"_L1), qPrintable(run.output));
    }
}

// The file with which runs that overlap take turns; see Capturer::takeTurn().
static QString turnFile()
{
    return QDir::temp().filePath(u"material3_capture.window.lock"_s);
}

// A run that is killed while its window is open leaves its lock file behind. The next one
// takes it over.
void tst_Capture::windowOfARunThatEnded()
{
#ifdef Q_OS_UNIX
    const QString id = u"selftest/rect"_s;
    QList<SceneSpec> scenes;
    for (int i = 0; i < 5; ++i)
        scenes.append({ id, { u"enabled"_s } });
    qint64 holder = 0;
    // The program may be between two windows when it is killed: once more then
    for (int i = 0; i < 20 && holder == 0; ++i) {
        QProcess process;
        Run killed = start(&process, scenes, {}, QStringLiteral(SELFTEST_SCENES), {});
        QString host;
        QString name;
        qint64 pid = 0;
        // The program that has the window is a child of the one started here when it scales
        // itself, so its number is read from the file
        QElapsedTimer time;
        time.start();
        while (process.state() != QProcess::NotRunning && !time.hasExpired(30000)) {
            if (QLockFile(turnFile()).getLockInfo(&pid, &host, &name)
                && name.contains("material3_capture"_L1)) {
                ::kill(pid_t(pid), SIGKILL);
                break;
            }
            process.waitForFinished(1);
        }
        finish(&process, &killed);
        qint64 left = 0;
        if (pid != 0 && QLockFile(turnFile()).getLockInfo(&left, &host, &name) && left == pid)
            holder = pid;
    }
    QVERIFY2(holder != 0, "no run was killed with its window open");
    const Run run = this->run({ { id, { u"enabled"_s } } }, {}, QStringLiteral(SELFTEST_SCENES),
                              { u"MATERIAL3_CAPTURE_SELFTEST=short-turn"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.status(id, u"enabled"_s), u"captured"_s);
    QVERIFY(!QFileInfo::exists(turnFile()));
#else
    QSKIP("ends a program with a signal");
#endif
}

// A window that is never closed is not waited for without end, and only once in a run. A run
// without a window on the desktop does not wait at all.
void tst_Capture::windowThatStaysOpen()
{
    QLockFile other(turnFile());
    QVERIFY(other.tryLock(30000));
    const QString rect = u"selftest/rect"_s;
    const QString control = u"selftest/control"_s;
    const QList<SceneSpec> scenes { { rect, { u"enabled"_s } }, { control, { u"enabled"_s } } };
    const QStringList soon { u"MATERIAL3_CAPTURE_SELFTEST=short-turn"_s };
    const Run run = this->run(scenes, {}, QStringLiteral(SELFTEST_SCENES), soon);
    QCOMPARE(run.exitCode, 1);
    for (const QString &id : { rect, control }) {
        QCOMPARE(run.status(id, u"enabled"_s), u"failed"_s);
        QVERIFY2(run.capture(id, u"enabled"_s)["message"_L1].toString().contains(
                         "another capture program kept its window open"_L1),
                 qPrintable(run.output));
    }
    QVERIFY(!run.output.contains("is taken again"_L1));
    const Run unseen = this->run(scenes, offscreen, QStringLiteral(SELFTEST_SCENES), soon);
    QVERIFY2(unseen.exitCode == 0, qPrintable(unseen.output));
    QVERIFY(other.isLocked());
}

// The turn is for one capture, not for a run: two runs that each take longer than one waits
// both come through.
void tst_Capture::runsLongerThanTheWait()
{
    QList<SceneSpec> scenes;
    for (int i = 0; i < 20; ++i)
        scenes.append({ u"selftest/rect"_s, { u"enabled"_s } });
    QProcess processes[2];
    Run runs[2];
    for (int i = 0; i < 2; ++i) {
        runs[i] = start(&processes[i], scenes, {}, QStringLiteral(SELFTEST_SCENES),
                        { u"MATERIAL3_CAPTURE_SELFTEST=short-turn"_s });
    }
    // From the first to the last window of each program
    QHash<qint64, std::pair<qint64, qint64>> seen;
    QElapsedTimer time;
    time.start();
    while ((processes[0].state() != QProcess::NotRunning
            || processes[1].state() != QProcess::NotRunning)
           && !time.hasExpired(60000)) {
        qint64 pid = 0;
        QString host;
        QString name;
        if (QLockFile(turnFile()).getLockInfo(&pid, &host, &name)) {
            const qint64 now = time.elapsed();
            seen.insert(pid, { seen.value(pid, { now, now }).first, now });
        }
        processes[0].waitForFinished(1);
        processes[1].waitForFinished(1);
    }
    for (int i = 0; i < 2; ++i) {
        finish(&processes[i], &runs[i]);
        QVERIFY2(runs[i].exitCode == 0, qPrintable(runs[i].output));
        QCOMPARE(runs[i].summary["captures"_L1].toArray().size(), 20);
    }
    QCOMPARE(seen.size(), 2);
    qint64 begin = 0;
    qint64 end = time.elapsed();
    for (const auto &[first, last] : std::as_const(seen)) {
        // longer than the wait of short-turn, or this test shows nothing
        QVERIFY2(last - first > 500, qPrintable(QString::number(last - first)));
        begin = std::max(begin, first);
        end = std::min(end, last);
    }
    // and at the same time
    QVERIFY2(end - begin > 500, qPrintable(QString::number(end - begin)));
}

void tst_Capture::popup_data()
{
    animationTime_data();
}

void tst_Capture::popup()
{
    // The popup is in the window's overlay, not below the scene. It moves
    // from x = 20 to 120 in 100 ms while it opens; "open-0050" is a time
    // point of the scene's own state "open", "open" alone is captured settled.
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/popup"_s;
    const Run run = this->run(
            { { id, { u"enabled"_s, u"open-0000"_s, u"open-0050"_s, u"open"_s } } }, arguments);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));

    using Box = QList<double>;
    QCOMPARE(run.rect(id, u"open-0000"_s, u"panel"_s), (Box { 20, 30, 100, 40 }));
    QCOMPARE(run.rect(id, u"open-0050"_s, u"panel"_s), (Box { 70, 30, 100, 40 }));
    QCOMPARE(run.rect(id, u"open"_s, u"panel"_s), (Box { 120, 30, 100, 40 }));

    if (arguments.isEmpty()) {
        QCOMPARE(run.picture(id, u"enabled"_s).pixelColor(300, 100), white);
        // At 50 ms the panel covers the device pixels 140..339 x 60..139.
        const QImage picture = run.picture(id, u"open-0050"_s);
        QCOMPARE(picture.pixelColor(140, 60), blue);
        QCOMPARE(picture.pixelColor(339, 139), blue);
        QCOMPARE(picture.pixelColor(139, 60), white);
        QCOMPARE(picture.pixelColor(340, 139), white);
        // Settled, it covers 240..439.
        QCOMPARE(run.picture(id, u"open"_s).pixelColor(439, 100), blue);
        QCOMPARE(run.picture(id, u"open"_s).pixelColor(440, 100), white);
    }
}

void tst_Capture::notImplemented()
{
    const Run run = this->run({ { u"selftest/rect"_s, { u"enabled"_s } },
                                { u"selftest/missing"_s, { u"enabled"_s, u"hovered"_s } } },
                              offscreen);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.status(u"selftest/rect"_s, u"enabled"_s), u"captured"_s);
    QCOMPARE(run.status(u"selftest/missing"_s, u"enabled"_s), u"not-implemented"_s);
    QCOMPARE(run.status(u"selftest/missing"_s, u"hovered"_s), u"not-implemented"_s);
    QVERIFY(!QFile::exists(run.captureDir(u"selftest/missing"_s, u"enabled"_s)));
}

void tst_Capture::failures()
{
    const Run run = this->run({ { u"selftest/broken"_s, { u"enabled"_s } },
                                { u"selftest/warning"_s, { u"enabled"_s } },
                                { u"selftest/rect"_s, { u"hovered"_s, u"pressed-15"_s } },
                                { u"selftest/no_focus"_s, { u"focused"_s, u"hovered_focused"_s } },
                                { u"selftest/text"_s, { u"enabled"_s } } },
                              offscreen);
    QCOMPARE(run.exitCode, 1);

    // A scene that does not load.
    QJsonObject capture = run.capture(u"selftest/broken"_s, u"enabled"_s);
    QCOMPARE(capture["status"_L1], u"failed"_s);
    QVERIFY2(capture["message"_L1].toString().contains("NoSuchType is not a type"_L1),
             qPrintable(run.output));
    QVERIFY(run.output.contains("NoSuchType is not a type"_L1));

    // A scene with a QML warning; nothing is written for it.
    capture = run.capture(u"selftest/warning"_s, u"enabled"_s);
    QCOMPARE(capture["status"_L1], u"failed"_s);
    QVERIFY2(capture["message"_L1].toString().contains("ReferenceError: nothing is not defined"_L1),
             qPrintable(run.output));
    QVERIFY(!QFile::exists(run.captureDir(u"selftest/warning"_s, u"enabled"_s)));

    // A state that needs a target in a scene without one, and a malformed time.
    capture = run.capture(u"selftest/rect"_s, u"hovered"_s);
    QCOMPARE(capture["status"_L1], u"failed"_s);
    QVERIFY(capture["message"_L1].toString().contains("needs the scene's target"_L1));
    QCOMPARE(run.status(u"selftest/rect"_s, u"pressed-15"_s), u"failed"_s);

    // A target that cannot get active focus.
    for (const QString &state : { u"focused"_s, u"hovered_focused"_s }) {
        capture = run.capture(u"selftest/no_focus"_s, state);
        QCOMPARE(capture["status"_L1], u"failed"_s);
        QVERIFY2(capture["message"_L1].toString().contains(
                         "the target did not get active focus"_L1),
                 qPrintable(run.output));
    }

    // The run goes on after a failure.
    QCOMPARE(run.status(u"selftest/text"_s, u"enabled"_s), u"captured"_s);
}

void tst_Capture::only()
{
    const Run run = this->run({ { u"selftest/rect"_s, { u"enabled"_s } },
                                { u"selftest/text"_s, { u"enabled"_s } } },
                              offscreen + QStringList { u"--only"_s, u"self*/re*"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.summary["captures"_L1].toArray().size(), 1);
    QCOMPARE(run.status(u"selftest/rect"_s, u"enabled"_s), u"captured"_s);

    const Run all = this->run({ { u"selftest/rect"_s, { u"enabled"_s } },
                                { u"selftest/text"_s, { u"enabled"_s } } },
                              offscreen + QStringList { u"--only"_s, u"*"_s });
    QCOMPARE(all.summary["captures"_L1].toArray().size(), 2);
}

void tst_Capture::platformAndThemeFilter()
{
    // The index of run() lists macos and light only.
    QProcess process;
    const Run base = run({ { u"selftest/rect"_s, { u"enabled"_s } } }, offscreen);
    QVERIFY2(base.exitCode == 0, qPrintable(base.output));
    process.start(QStringLiteral(CAPTURE_PROGRAM),
                  { u"--index"_s, base.outDir + "/index.json"_L1, u"--scenes"_s,
                    QStringLiteral(SELFTEST_SCENES), u"--out"_s, base.outDir,
                    u"--target-platform"_s, u"ios"_s, u"--theme"_s, u"dark"_s, u"-platform"_s, u"offscreen"_s,
                    u"--measures-only"_s });
    QVERIFY(process.waitForFinished(60000));
    QCOMPARE(process.exitCode(), 0);
    QFile summary(base.outDir + "/captures.ios.dark.json"_L1);
    QVERIFY(summary.open(QIODevice::ReadOnly));
    const QJsonObject object = QJsonDocument::fromJson(summary.readAll()).object();
    QCOMPARE(object["platform"_L1], u"ios"_s);
    QCOMPARE(object["theme"_L1], u"dark"_s);
    QVERIFY(object["captures"_L1].toArray().isEmpty());
}

void tst_Capture::platforms_data()
{
    QTest::addColumn<bool>("known");
    QTest::newRow("ios") << true;
    QTest::newRow("macos") << true;
    QTest::newRow("android") << true;
    QTest::newRow("linux") << true;
    QTest::newRow("windows") << false;
}

void tst_Capture::platforms()
{
    QFETCH(bool, known);
    m_platform = QString::fromLatin1(QTest::currentDataTag());
    const QString id = u"selftest/rect"_s;
    const Run run = this->run({ { id, { u"enabled"_s } } }, offscreen);
    if (!known) {
        QCOMPARE(run.exitCode, 2);
        QVERIFY2(run.output.contains("--target-platform must be"_L1), qPrintable(run.output));
        return;
    }
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.status(id, u"enabled"_s), u"captured"_s);
    QCOMPARE(run.summary["platform"_L1], m_platform);
    QCOMPARE(run.measures(id, u"enabled"_s)["platform"_L1], m_platform);
}

void tst_Capture::font()
{
    const QString id = u"selftest/rect"_s;
    const QList<SceneSpec> scenes { { id, { u"enabled"_s } } };

    // The default is the font of the reference, and the measure file says so.
    const Run roboto = run(scenes, offscreen);
    QVERIFY2(roboto.exitCode == 0, qPrintable(roboto.output));
    QCOMPARE(roboto.measures(id, u"enabled"_s)["font"_L1], u"roboto"_s);

    // The local mode: any reference, and the measure file says "system".
    const Run system = run(scenes, offscreen + QStringList { u"--font"_s, u"system"_s });
    QVERIFY2(system.exitCode == 0, qPrintable(system.output));
    QCOMPARE(system.measures(id, u"enabled"_s)["font"_L1], u"system"_s);

    // A reference in another font than the captures would be set in.
    m_indexFont = u"system"_s;
    const Run mismatch = run(scenes, offscreen);
    QCOMPARE(mismatch.exitCode, 2);
    QVERIFY2(mismatch.output.contains("the reference is set in the font \"system\""_L1),
             qPrintable(mismatch.output));
    QVERIFY(mismatch.summary.isEmpty());

    const Run unknown = run(scenes, offscreen + QStringList { u"--font"_s, u"helvetica"_s });
    QCOMPARE(unknown.exitCode, 2);
}

void tst_Capture::wrongDevicePixelRatio()
{
    // Five times any display's own ratio is never 2.
    const Run run = this->run({ { u"selftest/rect"_s, { u"enabled"_s } } }, {},
                              QStringLiteral(SELFTEST_SCENES), { u"QT_SCALE_FACTOR=5"_s });
    QCOMPARE(run.exitCode, 2);
    QVERIFY2(run.output.contains("device pixel ratio"_L1), qPrintable(run.output));
    QVERIFY2(run.output.contains("QT_SCALE_FACTOR"_L1), qPrintable(run.output));
    QVERIFY(run.summary.isEmpty());
}

void tst_Capture::scaleFactorForTheDisplay_data()
{
    QTest::addColumn<int>("dpr");
    QTest::newRow("2") << 2;
    QTest::newRow("3") << 3;
}

void tst_Capture::scaleFactorForTheDisplay()
{
    // The ratio pictures need is the "dpr" of the index. The screen of the
    // offscreen platform has the ratio 1 on every machine; the program makes
    // up for it by itself, and Qt's own options survive that: without
    // "-platform offscreen" this run would open a window.
    QFETCH(int, dpr);
    m_indexDpr = dpr;
    const QString id = u"selftest/rect"_s;
    const Run run = this->run({ { id, { u"enabled"_s } } }, { u"-platform"_s, u"offscreen"_s });
    QVERIFY2(!run.output.contains("device pixel ratio"_L1), qPrintable(run.output));
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.status(id, u"enabled"_s), u"captured"_s);
    QCOMPARE(run.measures(id, u"enabled"_s)["dpr"_L1], dpr);
    QCOMPARE(run.picture(id, u"enabled"_s).size(), QSize(240, 120) * dpr);

    // A factor of the caller's is not replaced: the screen then has the
    // ratio 5, which is an error.
    const Run fixed = this->run({ { id, { u"enabled"_s } } }, { u"-platform"_s, u"offscreen"_s },
                                QStringLiteral(SELFTEST_SCENES), { u"QT_SCALE_FACTOR=5"_s });
    QCOMPARE(fixed.exitCode, 2);
    QVERIFY2(fixed.output.contains(
                     u"device pixel ratio of the screen is 5, pictures need exactly %1"_s.arg(dpr)),
             qPrintable(fixed.output));
}


// A scene sets the clipboard (a text, or empty), one without a clipboard of its
// own finds it as the scene before left it, and at the end of the run every
// format that was there at its start is back (tests/shared/clipboardkeeper.h). The
// clipboard of an offscreen run is the process's own; the program starts with
// one of the self-test's (MATERIAL3_CAPTURE_SELFTEST_CLIPBOARD) and prints it at
// the end. The scenes show what they paste as a bar 5 wide per character.
static const QString restoredClipboard =
        u"clipboard at the end: application/x-material3-probe=probe, text/plain=Seed text"_s;

void tst_Capture::clipboard()
{
    const QStringList enabled { u"enabled"_s };
    const Run run = this->run({ { u"selftest/clipboard_keep"_s, enabled },
                                { u"selftest/clipboard_set"_s, enabled },
                                { u"selftest/clipboard_keep_after"_s, enabled },
                                { u"selftest/clipboard_clear"_s, enabled } },
                              offscreen, QStringLiteral(SELFTEST_SCENES),
                              { u"MATERIAL3_CAPTURE_SELFTEST_CLIPBOARD=faithful"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    const auto pasted = [&run](const QString &id) {
        const QList<double> rect = run.rect(id, u"enabled"_s, u"pasted"_s);
        return rect.size() == 4 ? rect.at(2) : -1.0;
    };
    // "Seed text", "Probe clipboard text", the same, nothing
    QCOMPARE(pasted(u"selftest/clipboard_keep"_s), 45.0);
    QCOMPARE(pasted(u"selftest/clipboard_set"_s), 100.0);
    QCOMPARE(pasted(u"selftest/clipboard_keep_after"_s), 100.0);
    QCOMPARE(pasted(u"selftest/clipboard_clear"_s), 0.0);
    QVERIFY2(run.output.contains(restoredClipboard), qPrintable(run.output));
}

// A clipboard with a format whose data comes back empty cannot be put back as
// it was: it is never changed, and the scenes that need it are skipped, with
// the reason
void tst_Capture::clipboardThatCannotBeSaved()
{
    const QStringList enabled { u"enabled"_s };
    const Run run = this->run({ { u"selftest/clipboard_set"_s, enabled },
                                { u"selftest/clipboard_keep"_s, enabled } },
                              offscreen, QStringLiteral(SELFTEST_SCENES),
                              { u"MATERIAL3_CAPTURE_SELFTEST_CLIPBOARD=unfaithful"_s });
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(u"selftest/clipboard_set"_s, u"enabled"_s), u"skipped"_s);
    const QString message =
            run.capture(u"selftest/clipboard_set"_s, u"enabled"_s)["message"_L1].toString();
    QVERIFY2(message.contains("application/x-material3-empty"_L1), qPrintable(message));
    QVERIFY(run.measures(u"selftest/clipboard_set"_s, u"enabled"_s).isEmpty());
    // the clipboard is as it was: the scene after finds the seed's text
    QCOMPARE(run.status(u"selftest/clipboard_keep"_s, u"enabled"_s), u"captured"_s);
    QCOMPARE(run.rect(u"selftest/clipboard_keep"_s, u"enabled"_s, u"pasted"_s).value(2), 45.0);
    QVERIFY2(run.output.contains(u"clipboard at the end: application/x-material3-empty=, "
                                  "application/x-material3-probe=probe, text/plain=Seed text"_s),
             qPrintable(run.output));
}

// A scene that fails after one that set the clipboard: it is put back all the
// same
void tst_Capture::clipboardAfterAFailure()
{
    const QStringList enabled { u"enabled"_s };
    const Run run = this->run({ { u"selftest/clipboard_set"_s, enabled },
                                { u"selftest/broken"_s, enabled } },
                              offscreen, QStringLiteral(SELFTEST_SCENES),
                              { u"MATERIAL3_CAPTURE_SELFTEST_CLIPBOARD=faithful"_s });
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(u"selftest/broken"_s, u"enabled"_s), u"failed"_s);
    QVERIFY2(run.output.contains(restoredClipboard), qPrintable(run.output));
}

SeriesRun tst_Capture::series(const QList<TrackSpec> &tracks, const QStringList &arguments,
                              const QString &outDir, const QString &scenesDir,
                              const QStringList &environment)
{
    SeriesRun run;
    run.outDir = outDir.isEmpty() ? newDir() : outDir;
    const QString tracksDir = newDir();
    for (const TrackSpec &track : tracks) {
        const QDir dir(u"%1/%2"_s.arg(
                tracksDir,
                track.directory.isEmpty() ? track.id + u'.' + track.scheme : track.directory));
        QFile file(dir.filePath(u"track.json"_s));
        if (!dir.mkpath(u"."_s) || !file.open(QIODevice::WriteOnly))
            return run;
        QJsonObject header {
            { "scene"_L1, track.id },
            { "motionScheme"_L1, track.scheme },
            { "stepMs"_L1, track.stepMs },
            { "frames"_L1, track.frames },
            { "size"_L1, track.size },
            { "parts"_L1, track.parts },
        };
        if (track.dpr != 0)
            header.insert("dpr"_L1, track.dpr);
        if (!track.gesture.isUndefined())
            header.insert("gesture"_L1, track.gesture);
        if (!track.still.isUndefined())
            header.insert("still"_L1, track.still);
        file.write(QJsonDocument(header).toJson());
    }
    QProcess process;
    prepare(&process, environment);
    process.start(QStringLiteral(CAPTURE_PROGRAM),
                  QStringList { u"--series"_s, tracksDir, u"--scenes"_s, scenesDir, u"--out"_s,
                                run.outDir }
                          + arguments);
    if (waitFor(&process, &run.output))
        run.exitCode = process.exitCode();
    QFile summary(run.outDir + "/captures.series.json"_L1);
    if (summary.open(QIODevice::ReadOnly))
        run.summary = QJsonDocument::fromJson(summary.readAll()).object();
    return run;
}

void tst_Capture::series_data()
{
    QTest::addColumn<QStringList>("arguments");
    QTest::newRow("windowed") << QStringList();
    QTest::newRow("offscreen") << QStringList { u"-platform"_s, u"offscreen"_s };
}

// A series is the scene before its trigger and then one picture after every
// step of the track's clock. The trigger of selftest/series_slide moves a bar
// 20 wide from 0 to 200 in 300 ms: 10 with every step of 15 ms, to the
// millisecond, and 20 steps in all.
void tst_Capture::series()
{
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/series_slide"_s;
    const QString outDir = newDir();
    // An earlier series, which had more frames
    QVERIFY(writeEarlierSeries(u"%1/%2.standard"_s.arg(outDir, id)));
    const SeriesRun run = series({ { id, u"standard"_s, 15, 25 }, { id, u"expressive"_s } },
                                 arguments, outDir);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    const auto captured = [&id](const QString &scheme) {
        return QJsonObject { { "scene"_L1, id },
                             { "motionScheme"_L1, scheme },
                             { "status"_L1, u"captured"_s } };
    };
    const QJsonObject summary {
        { "schema"_L1, 1 },
        { "captures"_L1, QJsonArray { captured(u"expressive"_s), captured(u"standard"_s) } },
    };
    QCOMPARE(run.summary, summary);

    const QJsonObject header {
        { "scene"_L1, id },
        { "motionScheme"_L1, u"standard"_s },
        { "source"_L1, u"qt"_s },
        { "stepMs"_L1, 15 },
        { "frames"_L1, 25 },
        { "dpr"_L1, 2 },
        { "size"_L1, QJsonArray { 240, 120 } },
        { "parts"_L1, QJsonObject { { "bar"_L1, QJsonObject { { "color"_L1, u"#336699"_s } } } } },
    };
    QCOMPARE(run.header(id, u"standard"_s), header);
    QCOMPARE(run.header(id, u"expressive"_s)["motionScheme"_L1], u"expressive"_s);
    QCOMPARE(run.header(id, u"expressive"_s)["frames"_L1], 3);

    // Exactly the frames of the track, and nothing of the earlier run
    QStringList files { u"series.json"_s };
    for (int frame = 0; frame < 25; ++frame)
        files.prepend(QFileInfo(run.framePath(id, u"standard"_s, 24 - frame)).fileName());
    QCOMPARE(QDir(run.dir(id, u"standard"_s)).entryList(QDir::Files, QDir::Name), files);
    QCOMPARE(QDir(run.dir(id, u"expressive"_s)).entryList(QDir::Files).size(), 4);

    const auto barLeft = [](const QImage &picture) {
        for (int x = 0; x < picture.width(); ++x) {
            if (picture.pixelColor(x, 10) == blue)
                return x;
        }
        return -1;
    };
    QImage before;
    for (int frame = 0; frame < 25; ++frame) {
        const QImage picture = run.frame(id, u"standard"_s, frame);
        QCOMPARE(picture.size(), QSize(480, 240));
        // 10 with every step, in device pixels 20, until it rests at 200
        QCOMPARE(barLeft(picture), qMin(frame, 20) * 20);
        QCOMPARE(picture.pixelColor(barLeft(picture) + 39, 10), blue);
        QCOMPARE(picture.pixelColor(barLeft(picture) + 40, 10), white);
        // It moves with every step and stands still at the end
        if (frame > 0)
            QCOMPARE(picture == before, frame > 20);
        before = picture;
    }
    // The PNG header: bit depth 8, color type 6 (RGBA).
    QFile first(run.framePath(id, u"standard"_s, 0));
    QVERIFY(first.open(QIODevice::ReadOnly));
    QCOMPARE(first.readAll().mid(24, 2), QByteArray("\x08\x06"));
}

// The window of a series has Material 3 Expressive and the motion scheme of
// its track. selftest/series_theme (styled) shows both: 40 wide with the
// level, and at 100 with the standard scheme, at 0 with the expressive one.
void tst_Capture::seriesTheme()
{
#ifndef CAPTURE_STYLED
    QSKIP("needs the style: the plain flavor has no theme");
#else
    const QString id = u"selftest/series_theme"_s;
    const SeriesRun run = series({ { id, u"standard"_s }, { id, u"expressive"_s } },
                                 { u"-platform"_s, u"offscreen"_s }, {},
                                 QStringLiteral(SELFTEST_STYLED_SCENES));
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    const auto bar = [&](const QString &scheme) {
        const QImage picture = run.frame(id, scheme, 0);
        int left = -1;
        int right = -1;
        for (int x = 0; x < picture.width(); ++x) {
            if (picture.pixelColor(x, 10) == blue) {
                left = left < 0 ? x : left;
                right = x;
            }
        }
        return QList<int> { left, right - left + 1 };
    };
    // In device pixels, at the ratio 2: left edge and width
    QCOMPARE(bar(u"standard"_s), (QList<int> { 200, 80 }));
    QCOMPARE(bar(u"expressive"_s), (QList<int> { 0, 80 }));
#endif
}

// The first picture is the scene at rest: the bar of selftest/series_entry
// has come in to 100 by then, and the trigger moves it down by 5 a step.
void tst_Capture::seriesSettledBeforeTheTrigger()
{
    const QString id = u"selftest/series_entry"_s;
    const SeriesRun run = series({ { id, u"standard"_s } }, { u"-platform"_s, u"offscreen"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    for (int frame = 0; frame < 3; ++frame) {
        const QImage picture = run.frame(id, u"standard"_s, frame);
        QCOMPARE(picture.pixelColor(199, 10 * frame), white);
        QCOMPARE(picture.pixelColor(200, 10 * frame), blue);
        if (frame > 0)
            QCOMPARE(picture.pixelColor(200, 10 * frame - 1), white);
    }
}

void tst_Capture::seriesNotImplemented()
{
    const SeriesRun run = series({ { u"selftest/series_slide"_s, u"standard"_s },
                                   { u"selftest/missing"_s, u"expressive"_s } },
                                 { u"-platform"_s, u"offscreen"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.status(u"selftest/series_slide"_s, u"standard"_s), u"captured"_s);
    QCOMPARE(run.status(u"selftest/missing"_s, u"expressive"_s), u"not-implemented"_s);
    QVERIFY(!QFile::exists(run.dir(u"selftest/missing"_s, u"expressive"_s)));
}

void tst_Capture::seriesFailures()
{
    const QString slide = u"selftest/series_slide"_s;
    TrackSpec otherColor { slide, u"expressive"_s };
    otherColor.parts = { { "bar"_L1, QJsonObject { { "color"_L1, u"#FF00FF"_s } } } };
    const QString outDir = newDir();
    // A scene that fails leaves no series, not the one of an earlier run either.
    QVERIFY(writeEarlierSeries(u"%1/%2.expressive"_s.arg(outDir, slide)));
    QVERIFY(writeEarlierSeries(outDir + "/selftest/series_still.standard"_L1));
    const SeriesRun run = series({ { u"selftest/broken"_s, u"standard"_s },
                                   { u"selftest/rect"_s, u"standard"_s },
                                   { u"selftest/series_bad_marker"_s, u"standard"_s },
                                   { u"selftest/series_restless"_s, u"standard"_s },
                                   { u"selftest/series_still"_s, u"standard"_s },
                                   otherColor,
                                   { slide, u"standard"_s } },
                                 { u"-platform"_s, u"offscreen"_s }, outDir);
    QCOMPARE(run.exitCode, 1);
    const auto failedWith = [&run](const QString &id, const QString &reason) {
        const QJsonObject capture = run.capture(id, u"standard"_s);
        if (capture["status"_L1] != u"failed"_s
            || !capture["message"_L1].toString().contains(reason)) {
            qWarning().noquote() << id << "expected to fail with" << reason << "but got"
                                 << capture << run.output;
            return false;
        }
        return true;
    };

    // A marker that is no color of six digits.
    QVERIFY(failedWith(u"selftest/series_bad_marker"_s, u"is no color of the form #RRGGBB"_s));
    // A scene that still moves when its first picture is due.
    QVERIFY(failedWith(u"selftest/series_restless"_s, u"not at rest"_s));
    // A scene that does nothing with its trigger.
    QVERIFY(failedWith(u"selftest/series_still"_s, u"no picture differs from the first"_s));
    QVERIFY(QDir(run.dir(u"selftest/series_still"_s, u"standard"_s)).isEmpty());

    // A scene that does not load.
    QJsonObject capture = run.capture(u"selftest/broken"_s, u"standard"_s);
    QCOMPARE(capture["status"_L1], u"failed"_s);
    QVERIFY2(capture["message"_L1].toString().contains("NoSuchType is not a type"_L1),
             qPrintable(run.output));

    // A scene that marks no part; nothing is written for it.
    capture = run.capture(u"selftest/rect"_s, u"standard"_s);
    QCOMPARE(capture["status"_L1], u"failed"_s);
    QVERIFY2(capture["message"_L1].toString().contains("declares no markers"_L1),
             qPrintable(run.output));
    QVERIFY(!QFile::exists(run.dir(u"selftest/rect"_s, u"standard"_s)));

    // A scene whose marker is not the color the track looks for.
    capture = run.capture(slide, u"expressive"_s);
    QCOMPARE(capture["status"_L1], u"failed"_s);
    QVERIFY2(capture["message"_L1].toString().contains(
                     "the scene marks bar #336699, the track bar #FF00FF"_L1),
             qPrintable(run.output));
    QVERIFY(QDir(run.dir(slide, u"expressive"_s)).isEmpty());

    // The run goes on after a failure.
    QCOMPARE(run.status(slide, u"standard"_s), u"captured"_s);
}

void tst_Capture::seriesGesture_data()
{
    series_data();
}

// A track with a gesture: the finger goes down at its first point and through
// the others before the first picture, each event at the time of its point
// and the animation time moving by the time between them, in steps of the
// track's clock at most; the first picture has the finger down at the last
// point, and the lift there is the trigger. selftest/series_drag draws what it
// saw of that.
void tst_Capture::seriesGesture()
{
    QFETCH(QStringList, arguments);
    const QString id = u"selftest/series_drag"_s;
    const QString scheme = u"standard"_s;
    const QJsonObject gesture { { "points"_L1,
                                  QJsonArray { QJsonArray { 0, 40, 20 }, QJsonArray { 16, 40, 30 },
                                               QJsonArray { 32, 40, 46 },
                                               QJsonArray { 112, 44, 70 } } } };
    TrackSpec track { id, scheme, 15, 4 };
    track.gesture = gesture;
    const SeriesRun run = series({ track }, arguments);
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    // The series says what was played.
    QCOMPARE(run.header(id, scheme)["gesture"_L1].toObject(), gesture);
    QVERIFY(!run.header(id, scheme).contains("still"_L1));

    const QColor orange(0xff, 0x99, 0x00);
    const QColor red(0xcc, 0x00, 0x00);
    const QColor green(0x00, 0xaa, 0x00);
    const QColor purple(0xaa, 0x00, 0xaa);
    const QColor darkBlue(0x00, 0x00, 0xaa);
    // Pictures are at the ratio 2: a place of the scene is twice as far in.
    const auto at = [](const QImage &picture, int x, int y) {
        return picture.pixelColor(2 * x, 2 * y);
    };
    const auto count = [](const QImage &picture, const QColor &color) {
        int pixels = 0;
        for (int y = 0; y < picture.height(); ++y) {
            for (int x = 0; x < picture.width(); ++x)
                pixels += picture.pixelColor(x, y) == color;
        }
        return pixels;
    };
    // The length of a line at the height y of the scene, in device pixels
    const auto line = [](const QImage &picture, int y, const QColor &color) {
        int length = 0;
        while (length < picture.width() && picture.pixelColor(length, 2 * y + 1) == color)
            ++length;
        return length;
    };

    const QImage first = run.frame(id, scheme, 0);
    QCOMPARE(first.size(), QSize(480, 240));
    // Down at the first point, and reported at every other one: a mark of
    // 4 x 4 each, 8 x 8 device pixels, and none anywhere else. The mark of
    // the last point lies under the bar, which is where the finger is: it is
    // still down in the first picture.
    QCOMPARE(at(first, 40, 20), orange);
    QCOMPARE(count(first, orange), 64);
    QCOMPARE(at(first, 40, 30), red);
    QCOMPARE(at(first, 40, 46), red);
    QCOMPARE(count(first, red), 2 * 64);
    QCOMPARE(at(first, 44, 70), blue);
    QCOMPARE(at(first, 34, 60), blue);
    QCOMPARE(at(first, 53, 79), blue);
    QCOMPARE(count(first, blue), 40 * 40);
    // 96 ms of animation time passed between the first move, with which the
    // scene's drag began, and the first picture: 48 long, at the ratio 2.
    QCOMPARE(line(first, 116, green), 96);
    // They passed in steps of the track's 15 ms at most, as frames pass while
    // a finger rests: 15 and 1 up to the second move, five times 15 and 5 up
    // to the third. 2 long each.
    QCOMPARE(line(first, 108, darkBlue), 8 * 4);
    // Not lifted yet
    QCOMPARE(line(first, 112, purple), 0);

    for (int frame = 1; frame < 4; ++frame) {
        const QImage picture = run.frame(id, scheme, frame);
        // The lift set the bar off: 5 to the right with every step of 15 ms
        // (looked at below the mark that the bar leaves behind)
        QCOMPARE(at(picture, 34 + 5 * frame, 76), blue);
        QCOMPARE(at(picture, 33 + 5 * frame, 76), white);
        QCOMPARE(count(picture, blue), 40 * 40);
        // The lift came at the time of the last point: no time passed for
        // the scene between the last move and the lift,
        QCOMPARE(line(picture, 116, green), 96);
        // and the events had the times of their points: Qt's velocity of the
        // touch at the lift is 0.7 of the last move's 24 over the 80 ms
        // before it, 210 a second (Qt 6.11.3: gui/kernel/qeventpoint.cpp,
        // QMutableEventPoint::setTimestamp), drawn 21 long.
        QCOMPARE(line(picture, 112, purple), 42);
    }
}

// A track that says its scene stands still does not fail for showing no
// motion, with a gesture or without one; without that word it does. A
// gesture has to reach the scene all the same: a finger that nothing takes
// would leave every scene at rest.
void tst_Capture::seriesStill()
{
    const QString id = u"selftest/series_still"_s;
    const QString touched = u"selftest/series_touched"_s;
    const QJsonObject gesture { { "points"_L1,
                                  QJsonArray { QJsonArray { 0, 40, 20 },
                                               QJsonArray { 16, 40, 30 } } } };
    TrackSpec still { id, u"standard"_s };
    still.still = true;
    TrackSpec swiped { touched, u"standard"_s };
    swiped.still = true;
    swiped.gesture = gesture;
    // on a scene that takes no touch
    TrackSpec missed { id, u"expressive"_s };
    missed.still = true;
    missed.gesture = gesture;
    SeriesRun run = series({ still, swiped, missed }, { u"-platform"_s, u"offscreen"_s });
    QCOMPARE(run.exitCode, 1);
    for (const QString &scene : { id, touched }) {
        QVERIFY2(run.status(scene, u"standard"_s) == u"captured"_s, qPrintable(run.output));
        QCOMPARE(run.header(scene, u"standard"_s)["still"_L1], true);
        QCOMPARE(run.header(scene, u"standard"_s)["frames"_L1], 3);
        QCOMPARE(run.frame(scene, u"standard"_s, 2), run.frame(scene, u"standard"_s, 0));
    }
    QVERIFY(!run.header(id, u"standard"_s).contains("gesture"_L1));
    QCOMPARE(run.header(touched, u"standard"_s)["gesture"_L1].toObject(), gesture);
    QCOMPARE(run.status(id, u"expressive"_s), u"failed"_s);
    QVERIFY2(run.capture(id, u"expressive"_s)["message"_L1].toString().contains(
                     "nothing in the scene took the touch of the gesture"_L1),
             qPrintable(run.output));
    QVERIFY(QDir(run.dir(id, u"expressive"_s)).isEmpty());

    // "still": false is a scene that has to move, and so is one whose
    // gesture ends in nothing.
    still.still = false;
    swiped.still = QJsonValue(QJsonValue::Undefined);
    run = series({ still, swiped }, { u"-platform"_s, u"offscreen"_s });
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(id, u"standard"_s), u"failed"_s);
    QVERIFY2(run.capture(id, u"standard"_s)["message"_L1].toString().contains(
                     "no picture differs from the first. Its motion has to begin when "
                     "\"triggered\" turns true"_L1),
             qPrintable(run.output));
    QCOMPARE(run.status(touched, u"standard"_s), u"failed"_s);
    QVERIFY2(run.capture(touched, u"standard"_s)["message"_L1].toString().contains(
                     "no picture differs from the first. Its motion has to begin when the "
                     "finger of the gesture is lifted"_L1),
             qPrintable(run.output));
}

// A series during which another window took the focus is taken again, and
// fails when that happens every time.
void tst_Capture::seriesFocusTakenAway()
{
    const QString id = u"selftest/series_focus_thief"_s;
    const SeriesRun run = series({ { id, u"standard"_s }, { u"selftest/series_slide"_s, u"standard"_s } },
                                 { u"-platform"_s, u"offscreen"_s });
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(id, u"standard"_s), u"failed"_s);
    QVERIFY2(run.capture(id, u"standard"_s)["message"_L1].toString().contains(
                     "another window took the focus"_L1),
             qPrintable(run.output));
    QVERIFY2(run.output.contains(id + " standard is taken again"_L1), qPrintable(run.output));
    QCOMPARE(run.status(u"selftest/series_slide"_s, u"standard"_s), u"captured"_s);
}

// A series during which the window was covered for a moment, as in windowCovered().
void tst_Capture::seriesWindowCovered()
{
    const QString id = u"selftest/series_slide"_s;
    const SeriesRun run = series({ { id, u"standard"_s } }, { u"-platform"_s, u"offscreen"_s }, {},
                                 QStringLiteral(SELFTEST_SCENES),
                                 { u"MATERIAL3_CAPTURE_SELFTEST=cover-during-capture"_s });
    QCOMPARE(run.exitCode, 1);
    QCOMPARE(run.status(id, u"standard"_s), u"failed"_s);
    QVERIFY2(run.capture(id, u"standard"_s)["message"_L1].toString().contains(
                     "the capture window was covered"_L1),
             qPrintable(run.output));
    QCOMPARE(run.output.count("is taken again"_L1), 2);
}

void tst_Capture::seriesOnly()
{
    // A track that is left out may have another device pixel ratio.
    TrackSpec other { u"selftest/rect"_s, u"standard"_s };
    other.dpr = 3;
    const QList<TrackSpec> tracks { { u"selftest/series_slide"_s, u"expressive"_s },
                                    { u"selftest/series_slide"_s, u"standard"_s },
                                    other };
    const SeriesRun run = series(
            tracks, { u"-platform"_s, u"offscreen"_s, u"--only"_s, u"self*/series_*"_s });
    QVERIFY2(run.exitCode == 0, qPrintable(run.output));
    QCOMPARE(run.summary["captures"_L1].toArray().size(), 2);
    QCOMPARE(run.status(u"selftest/series_slide"_s, u"expressive"_s), u"captured"_s);
    QCOMPARE(run.status(u"selftest/series_slide"_s, u"standard"_s), u"captured"_s);

    // Nothing chosen is a run of nothing.
    const SeriesRun none =
            series(tracks, { u"-platform"_s, u"offscreen"_s, u"--only"_s, u"nothing/*"_s });
    QVERIFY2(none.exitCode == 0, qPrintable(none.output));
    QCOMPARE(none.summary["schema"_L1], 1);
    QVERIFY(none.summary["captures"_L1].toArray().isEmpty());
}

void tst_Capture::seriesThatCannotStart()
{
    const QStringList offscreenPictures { u"-platform"_s, u"offscreen"_s };
    const QString slide = u"selftest/series_slide"_s;
    const auto refused = [&](const QList<TrackSpec> &tracks, const QStringList &arguments,
                             const QString &reason) {
        const SeriesRun run = series(tracks, offscreenPictures + arguments);
        if (run.exitCode != 2 || !run.output.contains(reason) || !run.summary.isEmpty()) {
            qWarning().noquote() << "expected exit code 2 and" << reason << "but got"
                                 << run.exitCode << run.output;
            return false;
        }
        return true;
    };
    const TrackSpec good { slide, u"standard"_s };

    // One mode at a time, and a series is its pictures.
    QVERIFY(refused({ good }, { u"--index"_s, u"index.json"_s }, u"--series and --index"_s));
    QVERIFY(refused({ good }, { u"--measures-only"_s }, u"--measures-only"_s));
    // No track at all is a wrong directory.
    QVERIFY(refused({}, {}, u"no track.json"_s));

    // Tracks the program does not understand.
    TrackSpec track = good;
    track.frames = 0;
    QVERIFY(refused({ track }, {}, u"\"frames\""_s));
    // The pictures of a series are held until its end: 300 is the most.
    track = good;
    track.frames = 301;
    QVERIFY(refused({ track }, {}, u"\"frames\" must be a whole number from 1 to 300"_s));
    track = good;
    track.dpr = 0;
    QVERIFY(refused({ track }, {}, u"\"dpr\""_s));
    track = good;
    track.dpr = -1;
    QVERIFY(refused({ track }, {}, u"\"dpr\""_s));
    track = good;
    track.size = { 240 };
    QVERIFY(refused({ track }, {}, u"\"size\""_s));
    track = good;
    track.size = { 240, 0 };
    QVERIFY(refused({ track }, {}, u"\"size\""_s));
    track = good;
    track.stepMs = 0;
    QVERIFY(refused({ track }, {}, u"\"stepMs\""_s));
    track = good;
    track.scheme = u"bouncy"_s;
    QVERIFY(refused({ track }, {}, u"\"motionScheme\""_s));
    track = good;
    track.parts = { { "bar"_L1, QJsonObject { { "color"_L1, u"blue-ish"_s } } } };
    QVERIFY(refused({ track }, {}, u"\"parts\""_s));
    // A gesture that is none: no points, a single one, a first one that is
    // not the touch-down at 0, a time that does not go on or is no whole
    // millisecond, a point that is no [ms, x, y] or lies outside the scene,
    // which ends before its width and its height, as on the original's side.
    const auto points = [](const QJsonArray &points) {
        return QJsonObject { { "points"_L1, points } };
    };
    const QJsonArray down { 0, 40, 20 };
    for (const QJsonValue &gesture :
         { QJsonValue(u"swipe"_s), QJsonValue(QJsonObject()), QJsonValue(points({})),
           QJsonValue(points({ down })),
           QJsonValue(points({ QJsonArray { 16, 40, 20 }, QJsonArray { 32, 40, 30 } })),
           QJsonValue(points({ down, QJsonArray { 16, 40, 30 }, QJsonArray { 16, 40, 40 } })),
           QJsonValue(points({ down, QJsonArray { 16.5, 40, 30 } })),
           QJsonValue(points({ down, QJsonArray { 16, 40 } })),
           QJsonValue(points({ down, QJsonArray { 16, u"40"_s, 30 } })),
           QJsonValue(points({ down, QJsonArray { 16, 40, 120 } })),
           QJsonValue(points({ down, QJsonArray { 16, 240, 30 } })),
           QJsonValue(points({ down, QJsonArray { 16, -1, 30 } })) }) {
        track = good;
        track.gesture = gesture;
        QVERIFY(refused({ track }, {}, u"\"gesture\""_s));
    }
    track = good;
    track.still = u"yes"_s;
    QVERIFY(refused({ track }, {}, u"\"still\""_s));
    // A track that lies in the directory of another scene.
    track = good;
    track.directory = u"selftest/rect.standard"_s;
    QVERIFY(refused({ track }, {}, u"selftest/series_slide.standard"_s));
    // One run has one device pixel ratio.
    track = TrackSpec { slide, u"expressive"_s };
    track.dpr = 3;
    QVERIFY(refused({ good, track }, {}, u"device pixel ratio"_s));
}

QTEST_MAIN(tst_Capture)
#include "tst_capture.moc"
