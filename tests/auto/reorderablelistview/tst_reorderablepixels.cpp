// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include "reorderablelistview/reorderarea.h"

#include <QtCore/QProcess>

using Material3::ReorderArea;

// The dragged row of a ReorderableListView as the graphics card draws it, without a window
// (checkbox/markpixels.h): the picture that stands for it while the list hides it cannot be told
// from the row itself.
class tst_ReorderablePixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void pictureIsTheRow_data();
    void pictureIsTheRow();
    void coloredTextDiffersAtItsEdges();
};

constexpr char textMode[] = "QSG_DISTANCEFIELD_ANTIALIASING";

// Nothing of the list is drawn but the row, which reaches beyond itself by a shadow
static QByteArray sceneOf(const QSizeF &size, const QByteArray &row, const QByteArray &decorator,
                          bool hasText = true)
{
    const QByteArray text = hasText ? "visible: true; " : "visible: false; ";
    return "Item { width: 300; height: 300; Theme.platform: Theme.IOS\n"
           "ReorderableListView { objectName: \"list\"; width: 300; height: 300; model: 40\n"
           "cacheBuffer: 0; " + decorator + "\n"
           "delegate: Item { id: row; required property int index\n"
           "width: " + QByteArray::number(size.width()) + "; height: "
           + QByteArray::number(size.height()) + "; " + row + "\n"
           "Item { anchors.fill: parent; visible: row.index === 1\n"
           "ElevationShadow { anchors.fill: box; elevation: 3; radius: 12; color: \"black\" }\n"
           "Rectangle { id: box; anchors.fill: parent; anchors.margins: 6; radius: 12\n"
           "color: \"#c06750a4\" }\n"
           "Label { " + text + "x: 20; y: 14; text: \"Row and text\"; color: \"white\" }\n"
           "Icon { " + text + "x: 200; y: 13; name: \"drag_handle\"; color: \"black\" }\n"
           "Rectangle { x: 290; y: 20; width: 25; height: 10; color: \"red\" } } } } }";
}

static ReorderArea *areaOf(const MarkScene &scene)
{
    return scene.find(QStringLiteral("list"))->property("reorderArea").value<ReorderArea *>();
}

// Until the row's own place is far out of the view. Not at once: a ListView that jumps by more than
// a page lets all its rows go.
static void scrollAway(MarkScene &scene)
{
    auto *list = scene.find(QStringLiteral("list"));
    for (int at = 20; at <= 400; at += 20) {
        list->setProperty("contentY", at);
        QMetaObject::invokeMethod(list, "forceLayout");
    }
    scene.step(0);
}

static int difference(QRgb a, QRgb b)
{
    return std::max({ std::abs(qRed(a) - qRed(b)), std::abs(qGreen(a) - qGreen(b)),
                      std::abs(qBlue(a) - qBlue(b)) });
}

void tst_ReorderablePixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

void tst_ReorderablePixels::pictureIsTheRow_data()
{
    QTest::addColumn<QByteArray>("row");
    QTest::addColumn<QSizeF>("size");
    QTest::addColumn<double>("way");
    QTest::addColumn<QByteArray>("decorator");
    // Against a row that is a texture already: what is done to a texture is done to all of it at
    // once, and one that is drawn larger or smaller is softer than what is drawn anew
    QTest::addColumn<bool>("layered");
    QTest::newRow("whole") << QByteArray() << QSizeF(300, 50) << 60.0 << QByteArray() << false;
    QTest::newRow("beside whole pixels")
            << QByteArray() << QSizeF(300, 50) << 60.2 << QByteArray() << false;
    QTest::newRow("another size")
            << QByteArray() << QSizeF(283.4, 51.3) << 60.0 << QByteArray() << false;
    QTest::newRow("turned")
            << QByteArray("rotation: 180") << QSizeF(300, 50) << 60.0 << QByteArray() << false;
    QTest::newRow("translucent, turned") << QByteArray("opacity: 0.5; rotation: 180; scale: 0.9")
                                         << QSizeF(300, 50) << 60.0 << QByteArray() << true;
    QTest::newRow("clipped")
            << QByteArray("clip: true") << QSizeF(300, 50) << 60.0 << QByteArray() << false;
    QTest::newRow("own decorator") << QByteArray() << QSizeF(300, 50) << 60.0
                                   << QByteArray("proxyDecorator: Item { scale: 1.1 }") << true;
}

void tst_ReorderablePixels::pictureIsTheRow()
{
    QFETCH(QByteArray, row);
    QFETCH(QSizeF, size);
    QFETCH(double, way);
    QFETCH(QByteArray, decorator);
    QFETCH(bool, layered);
    MarkScene drawn(sceneOf(
            size, row + (layered ? "\nlayer.enabled: true; layer.smooth: true" : ""), decorator));
    MarkScene pictured(sceneOf(size, row, decorator));
    QVERIFY(drawn.isValid() && pictured.isValid());
    drawn.grab();
    pictured.grab();
    // The picture lies on whole pixels of the screen: against the row that lies there too. Where
    // the row or the decorator is larger or smaller it lies where the row does.
    const double target = std::round((size.height() + way) * 3.0) / 3.0 - size.height();
    QVERIFY(areaOf(drawn)->dragBy(1, { 0, layered ? way : target }));
    drawn.step(0);
    const QImage itself = drawn.grab();
    const auto *proxy = areaOf(drawn)->proxyItem();
    QVERIFY(proxy);
    // the texture of a layer ends where the row does, that of the picture does not
    const QRectF inside = proxy->mapRectToScene(QRectF(QPointF(), size))
                                  .marginsRemoved(QMarginsF(16, 4, 16, 4));

    QVERIFY(areaOf(pictured)->dragBy(1, { 0, way }));
    scrollAway(pictured);
    QCOMPARE(areaOf(pictured)->isReordering(), true);
    const QImage picture = pictured.grab();
    QCOMPARE(picture.size(), itself.size());
    int inked = 0;
    int most = 0;
    for (int y = 0; y < itself.height(); ++y) {
        for (int x = 0; x < itself.width(); ++x) {
            if (layered && !inside.contains(x / 3.0, y / 3.0))
                continue;
            most = std::max(most, difference(itself.pixel(x, y), picture.pixel(x, y)));
            inked += itself.pixel(x, y) != qRgb(255, 255, 255);
        }
    }
    QVERIFY(inked > 50000);
    QVERIFY2(most <= 3, qPrintable(QString::number(most)));
}

// Text drawn with the parts of a pixel, Qt's default, has a coverage of its own for red, green and
// blue, and a translucent texture has one alpha for the three. So the picture differs in the pixels
// that the letters and the icon cover in part, and in no other: not beside them and not within
// them. Qt reads once in a program how it draws text, so this one is a program of its own.
void tst_ReorderablePixels::coloredTextDiffersAtItsEdges()
{
    if (qgetenv(textMode) != "subpixel") {
        QProcess program;
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QString::fromLatin1(textMode), QStringLiteral("subpixel"));
        program.setProcessEnvironment(environment);
        program.setProcessChannelMode(QProcess::MergedChannels);
        program.start(QCoreApplication::applicationFilePath(),
                      { QStringLiteral("coloredTextDiffersAtItsEdges") });
        QVERIFY(program.waitForFinished(60000));
        QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0,
                 program.readAll().constData());
        return;
    }
    const auto grab = [](MarkScene &scene, bool pictured) {
        scene.grab();
        if (!areaOf(scene)->dragBy(1, { 0, 60 }))
            return QImage();
        if (pictured)
            scrollAway(scene);
        scene.step(0);
        return scene.grab();
    };
    MarkScene drawn(sceneOf({ 300, 50 }, {}, {}));
    MarkScene pictured(sceneOf({ 300, 50 }, {}, {}));
    MarkScene plain(sceneOf({ 300, 50 }, {}, {}, false));
    QVERIFY(drawn.isValid() && pictured.isValid() && plain.isValid());
    const QImage itself = grab(drawn, false);
    const QImage picture = grab(pictured, true);
    const QImage bare = grab(plain, false);
    QVERIFY(!itself.isNull() && itself.size() == picture.size() && itself.size() == bare.size());
    int edges = 0;
    int elsewhere = 0;
    for (int y = 0; y < itself.height(); ++y) {
        for (int x = 0; x < itself.width(); ++x) {
            const QRgb seen = itself.pixel(x, y);
            if (difference(seen, picture.pixel(x, y)) <= 3)
                continue;
            // the text is white and the icon black: neither what is behind them nor all of them
            const QRgb full = x < 150 * 3 ? qRgb(255, 255, 255) : qRgb(0, 0, 0);
            if (seen != bare.pixel(x, y) && seen != full)
                ++edges;
            else
                ++elsewhere;
        }
    }
    QCOMPARE(elsewhere, 0);
    // and it is this that is looked at
    QVERIFY(edges > 0);
}

int main(int argc, char *argv[])
{
    // coloredTextDiffersAtItsEdges() has the other way
    if (!qEnvironmentVariableIsSet(textMode))
        qputenv(textMode, "gray");
    return markPixelsMain<tst_ReorderablePixels>(argc, argv);
}

#include "tst_reorderablepixels.moc"
