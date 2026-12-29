// SPDX-License-Identifier: BSD-3-Clause

// material3_capture: the Qt side of the comparison tool.
//
//   material3_capture --index <index.json> --scenes <dir> --out <dir>
//                     --target-platform <ios|macos|android|linux> --theme <light|dark>
//                     [--font <roboto|system>] [--font-dir <dir>]
//                     [--only <glob over scene ids>] [--measures-only]
//
// Qt's own options keep working, "-platform offscreen" among them; that one is
// why the platform to capture for is not called --platform.
//
// For every scene of the index that lists the platform and the theme, and for
// each of its states, it writes <out>/<id>.<state>.<platform>.<theme>/qt.png
// and qt.json, and at the end <out>/captures.<platform>.<theme>.json.
//
// The series mode writes the motion of a scene as stop motion, for the
// comparison with the original's (tools/compose_reference):
//
//   material3_capture --series <tracks dir> --scenes <dir> --out <dir>
//                     [--only <glob over scene ids>]
//                     [--target-platform <platform>] [--theme <light|dark>]
//                     [--font <roboto|system>] [--font-dir <dir>]
//
// For every <component>/<scene>.<scheme>/track.json below the tracks directory
// it writes <out>/<component>/<scene>.<scheme>/frame_0000.png and so on, one
// picture per step of the track's clock, and series.json, and at the end
// <out>/captures.series.json. The platform is android and the theme light
// unless given: the original of a series is Material's library for Android.
// A track with a "gesture" has a finger put down and moved through its points
// before the first picture and lifted as the trigger; one with "still": true
// may show no motion (README.md of tools/compare, "Series").
//
// Exit codes: 0 everything captured or not implemented, 1 a capture failed or
// was skipped (a scene that needs the clipboard while it cannot be put back),
// or the run was stopped (SIGINT, SIGTERM) after the capture under way,
// 2 the run could not start (arguments, index, tracks, fonts, device pixel
// ratio).
//
// Pictures are taken at the device pixel ratio the index names ("dpr"), or
// the tracks. On a
// display with another ratio the program starts itself again with the
// QT_SCALE_FACTOR that makes up for it, unless the caller has set one.

#include "animationdriver.h"
#include "capturer.h"
#include "index.h"

#include <QtCore/QCommandLineParser>
#include <QtCore/QDir>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QMimeData>
#include <QtCore/QProcess>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QTextStream>
#include <QtGui/QClipboard>
#include <QtGui/QFontDatabase>
#include <QtGui/QGuiApplication>
#include <QtGui/QScreen>
#include <QtGui/QStyleHints>
#include <QtTest/QTest>

#include <csignal>

#ifdef MATERIAL3_CAPTURE_STYLED
#  include <QtQuickControls2/QQuickStyle>
#endif

using namespace Qt::StringLiterals;

namespace {

constexpr int exitFailed = 1;
constexpr int exitCannotStart = 2;

int cannotStart(const QString &message)
{
    QTextStream(stderr) << "material3_capture: " << message << Qt::endl;
    return exitCannotStart;
}

// Loads every font file of the directory, in the order of their names.
bool loadFonts(const QString &directory, QString *error)
{
    // Absolute: a font file is not found by a relative path.
    const QDir dir(QDir(directory).absolutePath());
    if (!dir.exists()) {
        *error = u"the font directory %1 does not exist"_s.arg(directory);
        return false;
    }
    const QStringList files =
            dir.entryList({ u"*.ttf"_s, u"*.otf"_s, u"*.ttc"_s }, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const int id = QFontDatabase::addApplicationFont(dir.filePath(file));
        if (id < 0) {
            *error = u"the font file %1 could not be loaded"_s.arg(dir.filePath(file));
            return false;
        }
        QTextStream(stdout) << "font  " << file << "  "
                            << QFontDatabase::applicationFontFamilies(id).join(u", "_s) << Qt::endl;
    }
    return true;
}

QString statusName(CaptureOutcome::Status status)
{
    switch (status) {
    case CaptureOutcome::Captured:
        return u"captured"_s;
    case CaptureOutcome::NotImplemented:
        return u"not-implemented"_s;
    case CaptureOutcome::Skipped:
        return u"skipped"_s;
    case CaptureOutcome::Failed:
        break;
    }
    return u"failed"_s;
}

volatile std::sig_atomic_t stopping = 0;

void stopRequested(int)
{
    stopping = 1;
}

// The self-test's clipboard at the start: "faithful" holds a text and a format of its own,
// "unfaithful" also a format whose data is empty, which cannot be saved
void seedClipboard(const QByteArray &kind)
{
    auto *data = new QMimeData;
    data->setText(u"Seed text"_s);
    data->setData(u"application/x-material3-probe"_s, "probe");
    if (kind == "unfaithful")
        data->setData(u"application/x-material3-empty"_s, QByteArray());
    QGuiApplication::clipboard()->setMimeData(data);
}

// Writes what is on the clipboard when it goes, after the capturer put it back
struct ClipboardReport
{
    bool wanted = false;

    ~ClipboardReport()
    {
        if (!wanted)
            return;
        QStringList entries;
        if (const QMimeData *data = QGuiApplication::clipboard()->mimeData()) {
            const QStringList formats = data->formats();
            for (const QString &format : formats)
                entries.append(format + u'=' + QString::fromUtf8(data->data(format)));
        }
        entries.sort();
        QTextStream(stdout) << "clipboard at the end: " << entries.join(u", "_s) << Qt::endl;
    }
};

} // namespace

int main(int argc, char *argv[])
{
    // The basic render loop renders on this thread, on request. With it the
    // one animation driver installed below also drives the Animator types,
    // and a grab renders exactly one frame of the state the scene is in.
    qputenv("QSG_RENDER_LOOP", "basic");
    // Qt Quick keeps the moves of a touch back until the next frame and hands
    // on only the last one of them. A gesture's points are one event each:
    // every move reaches the scene when the program sends it.
    qputenv("QML_NO_TOUCH_COMPRESSION", "1");

    // As given: the application takes Qt's own options out of its list.
    QStringList givenArguments;
    for (int i = 1; i < argc; ++i)
        givenArguments.append(QString::fromLocal8Bit(argv[i]));

    // A factor with a fraction (1.5 on a display with the ratio 2, for
    // pictures at 3) is taken as it is, whatever the environment says.
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
            Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    // A MenuBar is drawn by the style and is not Qt's bar of the system on macOS
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(u"material3_capture"_s);

    QCommandLineParser parser;
    parser.setApplicationDescription(
            u"Captures the scenes of the comparison tool: a picture and a measure file each."_s);
    parser.addHelpOption();
    const QCommandLineOption indexOption(u"index"_s, u"The index.json of the reference."_s,
                                         u"file"_s);
    const QCommandLineOption seriesOption(
            u"series"_s,
            u"In the place of --index: the directory with <component>/<scene>.<scheme>/"
             "track.json. Writes the motion of each as a series of pictures."_s,
            u"dir"_s);
    const QCommandLineOption scenesOption(
            u"scenes"_s, u"The directory with <component>/<scene>.qml."_s, u"dir"_s);
    const QCommandLineOption outOption(u"out"_s, u"The directory the captures go to."_s, u"dir"_s);
    const QCommandLineOption platformOption(
            u"target-platform"_s, u"The platform to capture for: ios, macos, android or linux."_s,
            u"platform"_s);
    const QCommandLineOption fontOption(
            u"font"_s,
            u"roboto (the default): text is set in Roboto. system: in the platform's family."_s,
            u"font"_s, u"roboto"_s);
    const QCommandLineOption themeOption(u"theme"_s, u"light or dark."_s, u"theme"_s);
    const QCommandLineOption onlyOption(u"only"_s, u"Only the scenes whose id matches the glob."_s,
                                        u"glob"_s);
    const QCommandLineOption measuresOnlyOption(
            u"measures-only"_s,
            u"Write no pictures, only measure files. Works with -platform offscreen."_s);
    const QCommandLineOption fontDirOption(
            u"font-dir"_s, u"Load every font file of this directory before any scene."_s,
            u"dir"_s);
    parser.addOptions({ indexOption, seriesOption, scenesOption, outOption, platformOption,
                        themeOption, fontOption, fontDirOption, onlyOption, measuresOnlyOption });
    parser.process(app);

    const bool series = parser.isSet(seriesOption);
    if (series && parser.isSet(indexOption))
        return cannotStart(u"--series and --index are two modes: give one of them"_s);
    if (series && parser.isSet(measuresOnlyOption))
        return cannotStart(u"--measures-only is not for --series: a series is its pictures"_s);
    const QList<QCommandLineOption> requiredOptions = series
            ? QList { scenesOption, outOption }
            : QList { indexOption, scenesOption, outOption, platformOption, themeOption };
    for (const QCommandLineOption &required : requiredOptions) {
        if (!parser.isSet(required))
            return cannotStart(u"--%1 is missing"_s.arg(required.names().constFirst()));
    }
    CaptureOptions options;
    options.scenesDir = parser.value(scenesOption);
    options.outDir = parser.value(outOption);
    // A series needs neither: its original is Material's library for Android,
    // and its scenes are drawn on white.
    options.platform = series && !parser.isSet(platformOption) ? u"android"_s
                                                               : parser.value(platformOption);
    options.theme = series && !parser.isSet(themeOption) ? u"light"_s
                                                         : parser.value(themeOption);
    options.font = parser.value(fontOption);
    options.measuresOnly = parser.isSet(measuresOnlyOption);
    if (!QStringList { u"ios"_s, u"macos"_s, u"android"_s, u"linux"_s }.contains(options.platform))
        return cannotStart(u"--target-platform must be ios, macos, android or linux"_s);
    if (!QStringList { u"roboto"_s, u"system"_s }.contains(options.font))
        return cannotStart(u"--font must be roboto or system"_s);
    if (!QStringList { u"light"_s, u"dark"_s }.contains(options.theme))
        return cannotStart(u"--theme must be light or dark"_s);
    if (!QDir(options.scenesDir).exists())
        return cannotStart(u"the scenes directory %1 does not exist"_s.arg(options.scenesDir));

    Index index;
    Tracks tracks;
    QString error;
    const QRegularExpression only = QRegularExpression::fromWildcard(
            parser.value(onlyOption), Qt::CaseSensitive,
            QRegularExpression::NonPathWildcardConversion);
    if (series) {
        // The tracks that --only leaves out are not captured, so their ratio
        // does not count either.
        if (!readTracks(parser.value(seriesOption), parser.isSet(onlyOption) ? &only : nullptr,
                        &tracks, &error)) {
            return cannotStart(error);
        }
        // The ratio of the pictures, which the capturer takes from the index
        index.dpr = tracks.dpr;
    } else {
        if (!readIndex(parser.value(indexOption), &index, &error))
            return cannotStart(error);
        // "system" is the local mode, compared against a reference made locally;
        // otherwise the captures have to be set in the font of the reference.
        if (options.font != "system"_L1 && options.font != index.font) {
            return cannotStart(u"the reference is set in the font \"%1\", --font is \"%2\""_s
                                       .arg(index.font, options.font));
        }
    }

    if (parser.isSet(fontDirOption) && !loadFonts(parser.value(fontDirOption), &error))
        return cannotStart(error);

    const QScreen *screen = QGuiApplication::primaryScreen();
    const qreal screenDpr = screen ? screen->devicePixelRatio() : 0;
    // A series run in which --only chose no track takes no picture and has no ratio.
    const bool pictures = !options.measuresOnly && !(series && tracks.tracks.isEmpty());
    if (pictures && screenDpr != index.dpr) {
        // Qt reads QT_SCALE_FACTOR when the application object is created, so
        // the factor that makes up for the display takes a second start. A
        // factor the caller has set is the caller's: no second start then, and
        // none after the one made here.
        if (screenDpr > 0 && !qEnvironmentVariableIsSet("QT_SCALE_FACTOR")) {
            qputenv("QT_SCALE_FACTOR", QByteArray::number(index.dpr / screenDpr, 'g', 17));
            const int code = QProcess::execute(QCoreApplication::applicationFilePath(),
                                               givenArguments);
            if (code == -2)
                return cannotStart(u"the program could not start itself again"_s);
            return code == -1 ? exitFailed : code;
        }
        return cannotStart(
                u"the device pixel ratio of the screen is %1, pictures need exactly %2. "
                 "QT_SCALE_FACTOR is %3: leave it unset and the program scales by itself, or "
                 "set it so that factor times the display's own ratio is %2, or pass "
                 "--measures-only."_s.arg(screenDpr)
                        .arg(index.dpr)
                        .arg(qEnvironmentVariable("QT_SCALE_FACTOR")));
    }
    if (!QDir().mkpath(options.outDir))
        return cannotStart(u"cannot create %1"_s.arg(options.outDir));

    // A blinking text cursor follows a wall-clock timer; keep it steady.
    QGuiApplication::styleHints()->setCursorFlashTime(0);
    // The application reports the opposite of the run's theme as its color
    // scheme, whatever the desktop's appearance is. The references do not
    // depend on the desktop. Content that took its brightness from the
    // application's color scheme instead of from the theme in effect (a popup
    // that gets its theme only when it opens) then shows the wrong brightness
    // in every run and deviates, instead of matching by chance on a desktop
    // whose appearance is the run's theme.
    QGuiApplication::styleHints()->setColorScheme(options.theme == "dark"_L1
                                                          ? Qt::ColorScheme::Light
                                                          : Qt::ColorScheme::Dark);

#ifdef MATERIAL3_CAPTURE_STYLED
    QQuickStyle::setStyle(u"Material3"_s);
#endif

    StepDriver driver;
    // The driver starts with the first turn of the event loop.
    if (!QTest::qWaitFor([&driver] { return driver.isRunning(); }, 5000))
        return cannotStart(u"the animation driver did not start"_s);
    // For the self-test: a clipboard to start the run with, and what is on it at the end
    const QByteArray clipboardTest = qgetenv("MATERIAL3_CAPTURE_SELFTEST_CLIPBOARD");
    if (!clipboardTest.isEmpty())
        seedClipboard(clipboardTest);
    const ClipboardReport clipboardReport { !clipboardTest.isEmpty() };
    // Puts the clipboard back when it goes, at every return below
    // (tests/shared/clipboardkeeper.h)
    Capturer capturer(options, index, &driver);
    // A stop asked for from outside ends the run after the capture under way, through the
    // returns below, so that the clipboard is put back
    std::signal(SIGINT, stopRequested);
    std::signal(SIGTERM, stopRequested);
#ifdef SIGHUP
    std::signal(SIGHUP, stopRequested);
#endif

    QTextStream out(stdout);
    QJsonArray captures;
    bool failed = false;
    // One line and one entry of the summary per capture: the scene, then what
    // it was captured in (a state, or the motion scheme of a series).
    const auto record = [&](const QString &id, QLatin1StringView kind, const QString &variant,
                            const CaptureOutcome &outcome) {
        QJsonObject entry {
            { "scene"_L1, id },
            { kind, variant },
            { "status"_L1, statusName(outcome.status) },
        };
        out << statusName(outcome.status) << "  " << id << "  " << variant << Qt::endl;
        if (outcome.status == CaptureOutcome::Failed || outcome.status == CaptureOutcome::Skipped) {
            failed = true;
            entry.insert("message"_L1, outcome.error);
            QTextStream(stderr) << outcome.error << Qt::endl;
        }
        captures.append(entry);
    };
    for (const TrackEntry &track : std::as_const(tracks.tracks)) {
        if (stopping)
            break;
        record(track.id, "motionScheme"_L1, track.motionScheme, capturer.captureSeries(track));
    }
    for (const SceneEntry &scene : std::as_const(index.scenes)) {
        if (!scene.platforms.contains(options.platform) || !scene.themes.contains(options.theme))
            continue;
        if (parser.isSet(onlyOption) && !only.match(scene.id).hasMatch())
            continue;
        for (const QString &state : scene.states) {
            if (stopping)
                break;
            record(scene.id, "state"_L1, state, capturer.capture(scene, state));
        }
    }

    QJsonObject summary { { "schema"_L1, 1 }, { "captures"_L1, captures } };
    if (!series) {
        summary.insert("platform"_L1, options.platform);
        summary.insert("theme"_L1, options.theme);
    }
    const QString summaryPath = QDir(options.outDir)
                                        .filePath(series ? u"captures.series.json"_s
                                                         : u"captures.%1.%2.json"_s.arg(
                                                                   options.platform,
                                                                   options.theme));
    QSaveFile summaryFile(summaryPath);
    const QByteArray summaryText = QJsonDocument(summary).toJson();
    if (!summaryFile.open(QIODevice::WriteOnly)
        || summaryFile.write(summaryText) != summaryText.size() || !summaryFile.commit()) {
        return cannotStart(u"cannot write %1: %2"_s.arg(summaryPath, summaryFile.errorString()));
    }
    if (stopping) {
        QTextStream(stderr) << "material3_capture: stopped before the end of the run" << Qt::endl;
        return exitFailed;
    }
    return failed ? exitFailed : 0;
}
