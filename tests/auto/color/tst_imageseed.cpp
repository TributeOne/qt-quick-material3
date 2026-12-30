// SPDX-License-Identifier: BSD-3-Clause
#include "color/imageseed.h"
#include "color/imageseedcolor.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#include <QtCore/QSemaphore>
#include <QtCore/QTemporaryDir>
#include <QtCore/QThreadPool>
#include <QtGui/QColor>
#include <QtGui/QImage>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <memory>

using Material3::ImageSeed;
using Material3::imageSeedColor;

// The QML type ImageSeed: what it says while it loads, that the result of an older source never
// arrives, errors and the fallback color. Which color an image has is tst_imageseedcolor.cpp's.
class tst_ImageSeed : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void withoutASource();
    void loadsAFile();
    void loadsAResource();
    void resolvesARelativeUrl();
    void sourceChangesWhileLoading();
    void sourceChangesBeforeTheResultArrives();
    void sourceIsTakenAwayWhileLoading();
    void sourceIsSetInASignalHandler();
    void keepsTheColorWhileLoading();
    void errors_data();
    void errors();
    void fallbackColor();
    void destroyedWhileLoading();
    void seedOfATheme();

private:
    QUrl save(const QString &name, const QColor &color, const QSize &size = QSize(40, 30));

    QTemporaryDir m_directory;
    QUrl m_red;
    QUrl m_green;
    QUrl m_grey;
};

static const QColor red(0xB3, 0x26, 0x1E);
static const QColor green(0x14, 0x6C, 0x2E);
static const QColor blue(0x42, 0x85, 0xF4);

// Keeps the one thread of the pool busy, so that work that is started waits
class BusyPool
{
public:
    BusyPool()
        : m_threadCount(QThreadPool::globalInstance()->maxThreadCount())
    {
        QThreadPool::globalInstance()->setMaxThreadCount(1);
        QThreadPool::globalInstance()->start([this] { m_semaphore.acquire(); });
    }
    ~BusyPool()
    {
        release();
        QThreadPool::globalInstance()->waitForDone();
        QThreadPool::globalInstance()->setMaxThreadCount(m_threadCount);
    }
    void release()
    {
        if (!std::exchange(m_released, true))
            m_semaphore.release();
    }

private:
    QSemaphore m_semaphore;
    int m_threadCount;
    bool m_released = false;
};

QUrl tst_ImageSeed::save(const QString &name, const QColor &color, const QSize &size)
{
    QImage image(size, QImage::Format_RGB32);
    image.fill(color);
    const QString path = m_directory.filePath(name);
    return image.save(path) ? QUrl::fromLocalFile(path) : QUrl();
}

void tst_ImageSeed::initTestCase()
{
    QVERIFY(m_directory.isValid());
    m_red = save("red.png", red, QSize(1500, 1500));
    m_green = save("green.png", green);
    m_grey = save("grey.png", QColor(0x80, 0x80, 0x80));
    QVERIFY(!m_red.isEmpty() && !m_green.isEmpty() && !m_grey.isEmpty());
}

void tst_ImageSeed::cleanup()
{
    QVERIFY(QThreadPool::globalInstance()->waitForDone());
}

void tst_ImageSeed::withoutASource()
{
    ImageSeed seed;
    QSignalSpy statusSpy(&seed, &ImageSeed::statusChanged);
    QCOMPARE(seed.status(), ImageSeed::Null);
    QVERIFY(seed.source().isEmpty());
    QVERIFY(!seed.seedColor().isValid());
    QCOMPARE(seed.fallbackColor(), blue);
    QCoreApplication::processEvents();
    QCOMPARE(statusSpy.count(), 0);
}

void tst_ImageSeed::loadsAFile()
{
    ImageSeed seed;
    QSignalSpy sourceSpy(&seed, &ImageSeed::sourceChanged);
    QSignalSpy statusSpy(&seed, &ImageSeed::statusChanged);
    QSignalSpy seedSpy(&seed, &ImageSeed::seedColorChanged);
    // the color and the status are there together, whichever signal comes first
    connect(&seed, &ImageSeed::statusChanged, &seed, [&seed] {
        QCOMPARE(seed.seedColor().isValid(), seed.status() == ImageSeed::Ready);
    });
    seed.setSource(m_red);
    QCOMPARE(seed.status(), ImageSeed::Loading);
    QVERIFY(!seed.seedColor().isValid());
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), red);
    QCOMPARE(sourceSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 2);
    QCOMPARE(seedSpy.count(), 1);

    seed.setSource(m_red);
    QCOMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(sourceSpy.count(), 1);

    seed.setSource(QUrl());
    QCOMPARE(seed.status(), ImageSeed::Null);
    QVERIFY(!seed.seedColor().isValid());
    QCOMPARE(seedSpy.count(), 2);
}

void tst_ImageSeed::sourceChangesWhileLoading()
{
    ImageSeed seed;
    QSignalSpy seedSpy(&seed, &ImageSeed::seedColorChanged);
    BusyPool pool;
    seed.setSource(m_red);
    seed.setSource(m_green);
    QCOMPARE(seed.status(), ImageSeed::Loading);
    pool.release();
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), green);
    QVERIFY(QThreadPool::globalInstance()->waitForDone());
    QCoreApplication::processEvents();
    QCOMPARE(seed.seedColor(), green);
    QCOMPARE(seedSpy.count(), 1);
}

// The older result is there, and its event waits for this thread
void tst_ImageSeed::sourceChangesBeforeTheResultArrives()
{
    ImageSeed seed;
    QList<QColor> seen;
    connect(&seed, &ImageSeed::seedColorChanged, &seed,
            [&seed, &seen] { seen.append(seed.seedColor()); });
    for (int i = 0; i < 10; ++i) {
        seed.setSource(m_red);
        QVERIFY(QThreadPool::globalInstance()->waitForDone());
        seed.setSource(m_green);
        QCOMPARE(seed.status(), ImageSeed::Loading);
        QTRY_COMPARE(seed.status(), ImageSeed::Ready);
        QCOMPARE(seed.seedColor(), green);
    }
    QCOMPARE(seen, QList<QColor> { green });
}

void tst_ImageSeed::sourceIsTakenAwayWhileLoading()
{
    ImageSeed seed;
    QSignalSpy seedSpy(&seed, &ImageSeed::seedColorChanged);
    seed.setSource(m_red);
    QVERIFY(QThreadPool::globalInstance()->waitForDone());
    seed.setSource(QUrl());
    QCOMPARE(seed.status(), ImageSeed::Null);
    QTest::qWait(20);
    QCOMPARE(seed.status(), ImageSeed::Null);
    QCOMPARE(seedSpy.count(), 0);
}

void tst_ImageSeed::sourceIsSetInASignalHandler()
{
    ImageSeed seed;
    connect(&seed, &ImageSeed::statusChanged, &seed, [this, &seed] { seed.setSource(m_green); });
    seed.setSource(m_red);
    QCOMPARE(seed.source(), m_green);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QVERIFY(QThreadPool::globalInstance()->waitForDone());
    QCoreApplication::processEvents();
    QCOMPARE(seed.seedColor(), green);
}

// From one cover to the next without the baseline scheme in between
void tst_ImageSeed::keepsTheColorWhileLoading()
{
    ImageSeed seed;
    seed.setSource(m_red);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QSignalSpy seedSpy(&seed, &ImageSeed::seedColorChanged);
    seed.setSource(m_green);
    QCOMPARE(seed.status(), ImageSeed::Loading);
    QCOMPARE(seed.seedColor(), red);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), green);
    QCOMPARE(seedSpy.count(), 1);
}

void tst_ImageSeed::errors_data()
{
    QTest::addColumn<QUrl>("source");
    QTest::addColumn<QString>("warning");
    QTest::newRow("missing file") << QUrl::fromLocalFile(m_directory.filePath("missing.png"))
                                  << "Cannot read .*missing\\.png: ";
    const QString text = m_directory.filePath("text.png");
    QFile file(text);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("no image");
    file.close();
    QTest::newRow("no image") << QUrl::fromLocalFile(text) << "Cannot read .*text\\.png: ";
    QTest::newRow("missing resource") << QUrl("qrc:/missing.png") << "Cannot read qrc:/missing";
    QTest::newRow("network") << QUrl("https://example.com/cover.png")
                             << "Not a local file or a resource: https://example\\.com/cover\\.png";
}

void tst_ImageSeed::errors()
{
    QFETCH(const QUrl, source);
    QFETCH(const QString, warning);
    ImageSeed seed;
    seed.setSource(m_red);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(warning));
    seed.setSource(source);
    QTRY_COMPARE(seed.status(), ImageSeed::Error);
    QVERIFY(!seed.seedColor().isValid());

    seed.setSource(m_green);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), green);
}

void tst_ImageSeed::fallbackColor()
{
    ImageSeed seed;
    seed.setSource(m_grey);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), blue);

    // without reading the image again
    QSignalSpy seedSpy(&seed, &ImageSeed::seedColorChanged);
    QSignalSpy fallbackSpy(&seed, &ImageSeed::fallbackColorChanged);
    seed.setFallbackColor(Qt::transparent);
    QCOMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), QColor(Qt::transparent));
    QCOMPARE(seedSpy.count(), 1);
    seed.setFallbackColor(Qt::transparent);
    QCOMPARE(fallbackSpy.count(), 1);
    seed.resetFallbackColor();
    QCOMPARE(seed.seedColor(), blue);
    QCOMPARE(seedSpy.count(), 2);

    // an image with a color does not ask for it
    seed.setSource(m_green);
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    seedSpy.clear();
    seed.setFallbackColor(Qt::transparent);
    QCOMPARE(seed.seedColor(), green);
    QCOMPARE(seedSpy.count(), 0);
}

void tst_ImageSeed::destroyedWhileLoading()
{
    for (int i = 0; i < 20; ++i) {
        auto seed = std::make_unique<ImageSeed>();
        seed->setSource(m_red);
        // before the work begins, in the midst of it and at its end
        QTest::qSleep(i);
        seed.reset();
        QCoreApplication::processEvents();
    }
    {
        BusyPool pool;
        auto seed = std::make_unique<ImageSeed>();
        seed->setSource(m_red);
    }
    QVERIFY(QThreadPool::globalInstance()->waitForDone());
    QCoreApplication::processEvents();
}

void tst_ImageSeed::resolvesARelativeUrl()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import Material3\nImageSeed { source: \"green.png\" }",
                      QUrl::fromLocalFile(m_directory.filePath("Test.qml")));
    const std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *seed = qobject_cast<ImageSeed *>(object.get());
    QVERIFY(seed);
    QTRY_COMPARE(seed->status(), ImageSeed::Ready);
    QCOMPARE(seed->seedColor(), green);
}

void tst_ImageSeed::loadsAResource()
{
    // an image that Qt's Basic style brings with it when it is imported
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick.Controls.Basic\nCheckBox {}", QUrl());
    const std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    const QString path = ":/qt-project.org/imports/QtQuick/Controls/Basic/images/check.png";
    QVERIFY(QFile::exists(path));

    ImageSeed seed;
    seed.setSource(QUrl("qrc" + path));
    QTRY_COMPARE(seed.status(), ImageSeed::Ready);
    QCOMPARE(seed.seedColor(), imageSeedColor(QImage(path)));
}

// As an app uses it: a color that is not valid is no seed, and an image without a color can be
// told by a transparent fallback
void tst_ImageSeed::seedOfATheme()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import Material3

        Item {
            id: root

            property alias source: cover.source
            readonly property int status: cover.status
            readonly property bool ready: cover.status === ImageSeed.Ready
            readonly property color plainPrimary: plain.Theme.colorScheme.primary
            readonly property color choosyPrimary: choosy.Theme.colorScheme.primary

            Theme.brightness: Theme.Light
            Theme.colorSchemeSeed: "#4285f4"

            ImageSeed {
                id: cover

                fallbackColor: "transparent"
            }
            Item {
                id: plain

                Theme.colorSchemeSeed: cover.seedColor
            }
            Item {
                id: choosy

                Theme.colorSchemeSeed: cover.status === ImageSeed.Ready && cover.seedColor.a > 0
                                       ? cover.seedColor : undefined
            }
        })", QUrl());
    const std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    const auto color = [&object](const char *name) {
        return object->property(name).value<QColor>();
    };
    const QColor baseline(0x67, 0x50, 0xA4);
    const QColor ofTheParent(0x44, 0x5E, 0x91); // data/seed_schemes.csv, FF4285F4, tonalSpot
    QCOMPARE(color("plainPrimary"), baseline);
    QCOMPARE(color("choosyPrimary"), ofTheParent);

    object->setProperty("source", m_red);
    QTRY_VERIFY(object->property("ready").toBool());
    QCOMPARE(color("plainPrimary"), color("choosyPrimary"));
    QVERIFY(color("plainPrimary") != baseline);
    QVERIFY(color("choosyPrimary") != ofTheParent);

    object->setProperty("source", m_grey);
    QTRY_VERIFY(object->property("ready").toBool());
    QTRY_COMPARE(color("choosyPrimary"), ofTheParent);
}

QTEST_MAIN(tst_ImageSeed)
#include "tst_imageseed.moc"
