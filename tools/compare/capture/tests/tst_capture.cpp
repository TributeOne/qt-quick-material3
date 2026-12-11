// SPDX-License-Identifier: BSD-3-Clause

// The self-test of material3_capture. It runs the program on the scenes of
// selftest/scenes, which need no style, and reads what the program wrote.
// The windowed runs show small windows for a moment.

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QProcess>
#include <QtCore/QTemporaryDir>
#include <QtCore/QtEndian>
#include <QtGui/QFontMetricsF>
#include <QtGui/QGuiApplication>
#include <QtGui/QImage>
#include <QtTest/QTest>

#include <memory>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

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
    void animationTime_data();
    void animationTime();
    void animationTimeRepeats();
    void animatorTime();
    void timerTime();
    void pointerAndFocus_data();
    void pointerAndFocus();
    void touchHoversNothing_data();
    void touchHoversNothing();
    void focusTakenAway();
    void focusInRunsThatOverlap();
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
    void scaleFactorForTheDisplay_data();
    void scaleFactorForTheDisplay();

private:
    Run run(const QList<SceneSpec> &scenes, const QStringList &arguments = {},
            const QString &scenesDir = QStringLiteral(SELFTEST_SCENES),
            const QStringList &environment = {});
    // run() in two halves, for runs that overlap.
    Run start(QProcess *process, const QList<SceneSpec> &scenes, const QStringList &arguments,
              const QString &scenesDir, const QStringList &environment);
    void finish(QProcess *process, Run *run);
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

    process->setProcessChannelMode(QProcess::MergedChannels);
    QProcessEnvironment processEnvironment = QProcessEnvironment::systemEnvironment();
    processEnvironment.remove(u"QT_QPA_PLATFORM"_s);
    // The display decides, as for a caller who sets nothing.
    processEnvironment.remove(u"QT_SCALE_FACTOR"_s);
    for (const QString &variable : environment)
        processEnvironment.insert(variable.section(u'=', 0, 0), variable.section(u'=', 1));
    process->setProcessEnvironment(processEnvironment);
    QStringList all { u"--index"_s, indexPath, u"--scenes"_s, scenesDir, u"--out"_s, run.outDir,
                      u"--target-platform"_s, m_platform, u"--theme"_s, u"light"_s };
    process->start(QStringLiteral(CAPTURE_PROGRAM), all + arguments);
    return run;
}

void tst_Capture::finish(QProcess *process, Run *run)
{
    if (!process->waitForFinished(120000)) {
        process->kill();
        process->waitForFinished();
        run->output = u"timed out\n"_s;
    }
    run->output += QString::fromUtf8(process->readAll());
    if (process->exitStatus() == QProcess::NormalExit)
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
    const QStringList states { u"enabled"_s, u"hovered"_s, u"focused"_s, u"pressed-0050"_s,
                               u"released-0050"_s, u"other"_s };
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
    QCOMPARE(marks(control, u"pressed-0050"_s, button), (Marks { 10, 10, 20 }));
    QCOMPARE(marks(control, u"released-0050"_s, button), (Marks { 10, 10, 10 }));
    QCOMPARE(marks(control, u"other"_s, button), (Marks { 10, 10, 10 }));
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

QTEST_MAIN(tst_Capture)
#include "tst_capture.moc"
