// SPDX-License-Identifier: BSD-3-Clause

// material3_pipelines: which ways of drawing the style needs, as Metal tells them apart.
//
//   material3_pipelines [--only <glob over scene ids and page titles>] [--index <file>]
//                       [--samples <n>] [--out <file>] [--pictures <dir>]
//
// Draws every scene of tools/compare in each of its states and walks through the pages of the
// gallery, without showing a window, and writes a list of the kinds in Markdown (README.md).
// Each kind has to be one that the style's ShaderWarmup draws, or one of exceptions.txt.
//
// Exit codes: 0 done, 1 a scene or a page failed or printed a warning or draws something that
// ShaderWarmup does not, or a scene has no file or no entry in the index, 2 the run could not
// start: --only that matches nothing is such a case.

#include "walk.h"

#include <QtCore/QCommandLineParser>
#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QLoggingCategory>
#include <QtCore/QRegularExpression>
#include <QtCore/QTextStream>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QTest>

#include <optional>

using namespace Qt::StringLiterals;

namespace {

QtMessageHandler previousHandler = nullptr;
int warningCount = 0;

void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (type != QtDebugMsg && type != QtInfoMsg)
        ++warningCount;
    previousHandler(type, context, message);
}

int cannotStart(const QString &message)
{
    QTextStream(stderr) << "material3_pipelines: " << message << Qt::endl;
    return 2;
}

QString million(quint64 instructions)
{
    return QString::number(double(instructions) / 1e6, 'f', 2);
}

void writeCosts(QTextStream &out, const QString &name, const QList<Costs> &all)
{
    Cost first;
    Cost least;
    for (const Costs &costs : all) {
        first.milliseconds += costs.first.milliseconds;
        first.instructions += costs.first.instructions;
        least.milliseconds += costs.least.milliseconds;
        least.instructions += costs.least.instructions;
    }
    out << "| " << name << " | " << all.size() << " | "
        << QString::number(first.milliseconds, 'f', 1) << " | " << million(first.instructions)
        << " | " << QString::number(least.milliseconds, 'f', 1) << " | "
        << million(least.instructions) << " |\n";
}

QString described(const PipelineKind &kind)
{
    return u"%1 + %2, %3, %4"_s.arg(kind.vertex, kind.fragment, kind.blending, kind.format);
}

// The kinds that ShaderWarmup need not draw: a line each, "<kind>: <reason>", the kind as the
// list names it. Empty with a message when the file cannot be read or a line has no reason.
std::optional<QStringList> readExceptions(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QStringList kinds;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        if (line.startsWith(u'#'))
            continue;
        const qsizetype colon = line.indexOf(": "_L1);
        if (colon < 0 || line.mid(colon + 2).trimmed().isEmpty())
            return {};
        kinds.append(line.left(colon));
    }
    return kinds;
}

// The scenes of a directory, <component>/<scene>, by their files. A name with a capital letter
// at its start is a helper of its folder's scenes (tools/compare/README.md, "Write a scene").
QStringList sceneFiles(const QString &directory)
{
    QStringList scenes;
    const QStringList components =
            QDir(directory).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &component : components) {
        const QStringList files = QDir(directory + u'/' + component)
                                          .entryList({ u"*.qml"_s }, QDir::Files, QDir::Name);
        for (const QString &file : files) {
            if (!file.at(0).isUpper())
                scenes.append(component + u'/' + file.chopped(4));
        }
    }
    return scenes;
}

// What the scenes and the pages draw and neither ShaderWarmup nor an exception has, each with
// the first that draws it
QStringList missingKinds(const QList<Drawing> &drawings, const QStringList &exceptions)
{
    const QSet<PipelineLog::Id> warm = drawings.at(1).atOnce;
    QSet<PipelineLog::Id> seen;
    QStringList missing;
    for (const Drawing &drawing : drawings) {
        const QSet<PipelineLog::Id> drawn = drawing.atOnce + drawing.later;
        for (const PipelineLog::Id &id : drawn) {
            if (warm.contains(id) || seen.contains(id))
                continue;
            seen.insert(id);
            const QString kind = described(PipelineLog::kinds()[id]);
            if (!exceptions.contains(kind))
                missing.append(u"%1: %2"_s.arg(kind, drawing.where));
        }
    }
    return missing;
}

void writeReport(QTextStream &out, const QList<Drawing> &all)
{
    // the second and the third are ShaderWarmup
    const QSet<PipelineLog::Id> warm = all.at(1).atOnce;
    const QList<Drawing> drawings = all.first(1) + all.sliced(3);
    const QMap<PipelineLog::Id, PipelineKind> &kinds = PipelineLog::kinds();
    const QSet<PipelineLog::Id> basics = drawings.constFirst().atOnce;

    // the style's own first, then by the shaders
    QList<PipelineLog::Id> order = kinds.keys();
    std::stable_sort(order.begin(), order.end(), [&](const auto &a, const auto &b) {
        const PipelineKind &left = kinds[a];
        const PipelineKind &right = kinds[b];
        return std::tuple(!left.ofTheStyle, left.fragment, left.vertex, left.format,
                          left.blending)
                < std::tuple(!right.ofTheStyle, right.fragment, right.vertex, right.format,
                             right.blending);
    });

    out << "# The kinds of pipelines\n\n"
        << kinds.size() << " kinds in " << drawings.size() - 1
        << " scenes and pages and in what is drawn before them.\n";
    for (const bool basic : { true, false }) {
        out << (basic ? "\n## What every app draws from its start\n\n"
                      : "\n## What the style's parts add\n\n")
            << "| kind | vertex shader | fragment shader | blending | format | samples | vertex "
               "data | drawn by | in the first picture of | in ShaderWarmup | least ms |\n"
            << "|---|---|---|---|---|---|---|---|---|---|---|\n";
        for (const PipelineLog::Id &id : std::as_const(order)) {
            if (basics.contains(id) != basic)
                continue;
            const PipelineKind &kind = kinds[id];
            int all = 0;
            int atOnce = 0;
            for (const Drawing &drawing : drawings) {
                atOnce += drawing.atOnce.contains(id);
                all += drawing.atOnce.contains(id) || drawing.later.contains(id);
            }
            out << "| " << id << " | " << kind.vertex << " | " << kind.fragment << " | "
                << kind.blending << " | " << kind.format << " | " << kind.samples << " | "
                << kind.vertexData << " | " << all << " | " << atOnce << " | "
                << (warm.contains(id) ? "yes" : "no") << " | "
                << QString::number(PipelineLog::pipelineCosts()[id].least.milliseconds, 'f', 2)
                << " |\n";
        }
    }

    out << "\n## Who draws them\n\n"
           "The parts in whose scenes a kind appears, with \"later\" when none of them has it in "
           "its first picture; and one scene to look at. The gallery's pages only where no scene "
           "has the kind.\n\n";
    for (const PipelineLog::Id &id : std::as_const(order)) {
        if (basics.contains(id))
            continue;
        QMap<QString, bool> parts; // whether in a first picture
        QMap<QString, bool> pages;
        QString example;
        for (const Drawing &drawing : drawings) {
            const bool atOnce = drawing.atOnce.contains(id);
            if (!atOnce && !drawing.later.contains(id))
                continue;
            if (example.isEmpty())
                example = drawing.where;
            QMap<QString, bool> &names = drawing.part.startsWith("gallery"_L1) ? pages : parts;
            names[drawing.part] = names.value(drawing.part) || atOnce;
        }
        if (parts.isEmpty())
            parts = pages;
        if (parts.isEmpty()) // of ShaderWarmup alone: an app's own may need it
            continue;
        QStringList names;
        for (auto part = parts.cbegin(); part != parts.cend(); ++part)
            names.append(*part ? part.key() : part.key() + " (later)"_L1);
        out << "- `" << id << "` " << described(kinds[id]) << ": " << names.join(u", "_s)
            << ". See " << example << ".\n";
    }

    out << "\n## What all of them cost\n\n"
           "Added up over the kinds, in this process. \"First\" is the first request of the run, "
           "\"least\" the cheapest, which is what a kind costs that the system has built "
           "before.\n\n"
           "| | number | first, ms | first, million instructions | least, ms | least, million "
           "instructions |\n|---|---|---|---|---|---|\n";
    QSet<QByteArray> shaders;
    QSet<QByteArray> ownShaders;
    QList<Costs> pipelines;
    QList<Costs> ownPipelines;
    for (auto kind = kinds.cbegin(); kind != kinds.cend(); ++kind) {
        shaders << kind->vertexSource << kind->fragmentSource;
        pipelines.append(PipelineLog::pipelineCosts()[kind.key()]);
        if (basics.contains(kind.key()))
            ownShaders << kind->vertexSource << kind->fragmentSource;
        else
            ownPipelines.append(PipelineLog::pipelineCosts()[kind.key()]);
    }
    QList<Costs> shaderCosts;
    QList<Costs> addedShaderCosts;
    for (const QByteArray &shader : std::as_const(shaders)) {
        shaderCosts.append(PipelineLog::shaderCosts()[shader]);
        if (!ownShaders.contains(shader))
            addedShaderCosts.append(PipelineLog::shaderCosts()[shader]);
    }
    writeCosts(out, u"shaders"_s, shaderCosts);
    writeCosts(out, u"pipelines"_s, pipelines);
    writeCosts(out, u"shaders without the basics"_s, addedShaderCosts);
    writeCosts(out, u"pipelines without the basics"_s, ownPipelines);
}

} // namespace

int main(int argc, char *argv[])
{
    // No window is shown, so none of the desktop's is needed
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    // the offscreen platform would get the software renderer
    QQuickWindow::setSceneGraphBackend(u"rhi"_s);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Metal);
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(u"material3_pipelines"_s);

    const QString root = QStringLiteral(MATERIAL3_PIPELINES_ROOT);
    QCommandLineParser parser;
    parser.setApplicationDescription(u"Lists the kinds of pipelines that the style needs."_s);
    parser.addHelpOption();
    const QCommandLineOption onlyOption(
            u"only"_s, u"Only the scenes and \"gallery: <page>\" that match the glob."_s,
            u"glob"_s);
    const QCommandLineOption indexOption(
            u"index"_s, u"The list of the scenes; tools/golden/reference/index.json by default."_s,
            u"file"_s, root + "/tools/golden/reference/index.json"_L1);
    const QCommandLineOption samplesOption(
            u"samples"_s, u"The samples of the window (1, the default, as Qt's)."_s, u"n"_s,
            u"1"_s);
    const QCommandLineOption outOption(
            u"out"_s, u"Where the list is written; on the terminal by default."_s, u"file"_s);
    const QCommandLineOption picturesOption(
            u"pictures"_s, u"A directory for pictures of what was drawn."_s, u"dir"_s);
    parser.addOptions({ onlyOption, indexOption, samplesOption, outOption, picturesOption });
    parser.process(app);

    Index index;
    QString error;
    if (!readIndex(parser.value(indexOption), &index, &error))
        return cannotStart(error);
    const std::optional<QStringList> exceptions =
            readExceptions(root + "/tools/pipelines/exceptions.txt"_L1);
    if (!exceptions)
        return cannotStart(u"exceptions.txt cannot be read, or a line of it has no reason"_s);
    void *device = Stage::device();
    if (!device || !PipelineLog::install(device))
        return cannotStart(u"no Metal device, or its methods have other names"_s);

    previousHandler = qInstallMessageHandler(messageHandler);
    QGuiApplication::styleHints()->setCursorFlashTime(0);
    // The offscreen platform names "Sans Serif" as the system's font, which a Mac does not
    // have. Another one takes its place, and what it cost to find is of no interest here.
    QLoggingCategory::setFilterRules(u"qt.qpa.fonts=false"_s);
    QQuickStyle::setStyle(u"Material3"_s);
    StepDriver driver;
    if (!QTest::qWaitFor([&driver] { return driver.isRunning(); }, 5000))
        return cannotStart(u"the animation driver did not start"_s);

    QElapsedTimer clock;
    clock.start();
    const QRegularExpression only = QRegularExpression::fromWildcard(
            parser.value(onlyOption), Qt::CaseSensitive,
            QRegularExpression::NonPathWildcardConversion);
    const auto wanted = [&](const QString &name) {
        return !parser.isSet(onlyOption) || only.match(name).hasMatch();
    };
    bool complete = true;
    const QString pictures = parser.value(picturesOption);
    if (!pictures.isEmpty() && !QDir().mkpath(pictures))
        return cannotStart(u"cannot create %1"_s.arg(pictures));
    Walk walk(qMax(1, parser.value(samplesOption).toInt()), pictures, &driver);

    // What is to be drawn, and what is left out though it is a scene
    QList<SceneEntry> scenes;
    QStringList leftOut;
    QSet<QString> listed;
    const QString sceneDir = root + "/tools/compare/scenes"_L1;
    const auto fileOf = [&](const QString &id) { return sceneDir + u'/' + id + ".qml"_L1; };
    for (const SceneEntry &scene : std::as_const(index.scenes)) {
        listed.insert(scene.id);
        if (!wanted(scene.id))
            continue;
        if (QFileInfo::exists(fileOf(scene.id)))
            scenes.append(scene);
        else
            leftOut.append(u"%1 is in the index and has no file %2"_s.arg(scene.id,
                                                                          fileOf(scene.id)));
    }
    const QStringList files = sceneFiles(sceneDir);
    for (const QString &id : files) {
        if (wanted(id) && !listed.contains(id))
            leftOut.append(u"%1 is not in the index: %2"_s.arg(id, parser.value(indexOption)));
    }
    QList<int> pages;
#ifdef MATERIAL3_PIPELINES_GALLERY
    const QStringList titles = walk.pageTitles();
    complete &= !titles.isEmpty();
    for (int page = 0; page < titles.size(); ++page) {
        if (wanted(u"gallery: "_s + titles.at(page)))
            pages.append(page);
    }
#endif
    if (parser.isSet(onlyOption) && scenes.isEmpty() && leftOut.isEmpty() && pages.isEmpty())
        return cannotStart(u"--only matches no scene and no page: %1"_s.arg(
                parser.value(onlyOption)));

    if (!walk.basics())
        return cannotStart(u"nothing can be drawn"_s);
    if (!walk.warmup())
        return 1;
    const qsizetype before = walk.drawings().size();
    for (const SceneEntry &scene : std::as_const(scenes)) {
        for (const QString &platform : scene.platforms) {
            for (const QString &theme : scene.themes) {
                for (const QString &state : scene.states)
                    complete &= walk.scene(scene, fileOf(scene.id), state, platform, theme);
            }
        }
    }
    for (const QString &platform : { u"macos"_s, u"ios"_s }) {
        for (const int page : std::as_const(pages))
            complete &= walk.page(page, platform, u"light"_s);
    }

    const QStringList missing = missingKinds(walk.drawings(), *exceptions);
    for (const QString &kind : missing)
        QTextStream(stderr) << "ShaderWarmup does not draw " << kind << Qt::endl;
    for (const QString &scene : std::as_const(leftOut))
        QTextStream(stderr) << "Not drawn: " << scene << Qt::endl;

    QString report;
    QTextStream text(&report);
    writeReport(text, walk.drawings());
    if (parser.isSet(outOption)) {
        QFile file(parser.value(outOption));
        if (!file.open(QIODevice::WriteOnly) || file.write(report.toUtf8()) < 0)
            return cannotStart(u"cannot write %1"_s.arg(file.fileName()));
    } else {
        QTextStream(stdout) << report;
    }
    QTextStream(stderr) << walk.drawings().size() - before << " scenes and pages, " << before
                        << " basic pictures before them, "
                        << PipelineLog::kinds().size() << " kinds, " << warningCount
                        << " warnings, " << clock.elapsed() / 1000 << " s" << Qt::endl;
    return complete && warningCount == 0 && missing.isEmpty() && leftOut.isEmpty() ? 0 : 1;
}
