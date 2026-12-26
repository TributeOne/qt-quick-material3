// SPDX-License-Identifier: BSD-3-Clause
#include "loadingindicator/loadingindicatormotion.h"
#include "polygon/materialshapes.h"
#include "spring/springsimulation.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <cmath>
#include <cstring>

using Material3::CubicBezier;
using Material3::LoadingIndicatorMotion;
using Material3::MaterialShapes;
using Material3::Morph;
using Material3::RoundedPolygon;
using namespace Material3::LoadingMotion;

// The loading indicator as numbers, against the original: every number of the table below is
// what the Material library's LoadingIndicator itself asked of its canvas, run by
// tools/polygon_reference (see its README to make them again). The table between the marker
// lines is its output, unchanged.
class tst_LoadingIndicatorMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void defaultShapes();
    void morphSpringIsTheSource();
    void poses_data();
    void poses();
    void determinatePoseRules();
    void indeterminatePoseRules();
    void scaleFactorRules();

    void objectDefaults();
    void objectAgainstReference_data();
    void objectAgainstReference();
    void objectPathIsTheOutline();
    void objectClockGoesOnAfterAStop();
    void objectKeepsItsTurn();
    void objectPolygons();
    void objectNotifies();
    void objectWaitsForItsProperties();
};

namespace {

struct PoseRow
{
    const char *name;
    // microseconds since the indeterminate animation began; of a determinate indicator its
    // value times a million
    int at;
    double width;
    double height;
    // what the painter asks of the canvas (loading_indicator.dart:594-601): the rotation in
    // radians, the scale, and the center of the path's bounds, which it moves to the middle
    double rotation;
    double scale;
    double centerX;
    double centerY;
    // the bounds of the path
    double bounds[4];
};

const PoseRow poseRows[] = {
        // polygon_reference: poses begin
        { "indeterminate", 0, 48.0, 48.0, 0.0, 32.892200487026166, 0.49999999813735485,
          0.4969322085380554, 0.017054911702871323, 0.0, 0.9829450845718384, 0.9938644170761108 },
        { "indeterminate", 8333, 48.0, 48.0, 0.021620149303173384, 32.892200487026166,
          0.4999018423259258, 0.4968382406295859, 0.01704110950231552, 0.0000761127594159916,
          0.9827625751495361, 0.9936003684997559 },
        { "indeterminate", 16667, 48.0, 48.0, 0.06205938548965414, 32.892200487026166,
          0.4999037943780422, 0.49657421311712824, 0.01700233668088913, 0.0002899567480199039,
          0.9828052520751953, 0.9928584694862366 },
        { "indeterminate", 50000, 48.0, 48.0, 0.35739417514157307, 32.892200487026166,
          0.4999206243082881, 0.4943108808947727, 0.01666996441781521, 0.002123048296198249,
          0.983171284198761, 0.9864987134933472 },
        { "indeterminate", 100000, 48.0, 48.0, 0.96304585325419, 32.892200487026166,
          0.49995675031095743, 0.48948072665371, 0.015955554321408272, 0.006063148844987154,
          0.9839579463005066, 0.9728983044624329 },
        { "indeterminate", 200000, 48.0, 48.0, 1.857535456447679, 32.892200487026166,
          0.5000077802687883, 0.4903078433126211, 0.014947179704904556, 0.011602770537137985,
          0.9850683808326721, 0.9690129160881042 },
        { "indeterminate", 325000, 48.0, 48.0, 2.132267456328154, 32.892200487026166,
          0.5000149267725646, 0.4943447569385171, 0.014805964194238186, 0.012373717501759529,
          0.9852238893508911, 0.9763157963752747 },
        { "indeterminate", 500000, 48.0, 48.0, 2.2357269579111176, 32.892200487026166,
          0.5000060549937189, 0.48954614670947194, 0.014981399290263653, 0.011415951885282993,
          0.9850307106971741, 0.9676763415336609 },
        { "indeterminate", 649999, 48.0, 48.0, 2.438886595930282, 32.892200487026166,
          0.500006141141057, 0.4895773362368345, 0.01497984305024147, 0.01142444834113121,
          0.9850324392318726, 0.9677302241325378 },
        { "indeterminate", 650000, 48.0, 48.0, 2.4460793207226144, 32.892200487026166, 0.5,
          0.48508170404238626, 0.0, 0.0010416539153084159, 1.0, 0.9691217541694641 },
        { "indeterminate", 650001, 48.0, 48.0, 2.4460806674689146, 32.892200487026166,
          0.5000000000000822, 0.48508170404238626, 1.6421579536723269e-13, 0.0010416539153084159,
          1.0, 0.9691217541694641 },
        { "indeterminate", 666667, 48.0, 48.0, 2.5081387062122684, 32.892200487026166,
          0.49999999526698957, 0.48534022603416815, 0.00004141576209804043, 0.001860416610725224,
          0.9999585747718811, 0.9688200354576111 },
        { "indeterminate", 800000, 48.0, 48.0, 3.9469600479592377, 32.892200487026166,
          0.5000002362648956, 0.4935585828498006, 0.0013579087099060416, 0.02788662351667881,
          0.9986425638198853, 0.9592305421829224 },
        { "indeterminate", 1000000, 48.0, 48.0, 4.587397350549987, 32.892200487026166,
          0.5000003033783287, 0.49685813672840595, 0.0017458903603255749, 0.035556767135858536,
          0.9982547163963318, 0.9581595063209534 },
        { "indeterminate", 1299999, 48.0, 48.0, 4.884965916652897, 32.892200487026166,
          0.500000293715857, 0.4952861834317446, 0.0016346487682312727, 0.03335759416222572,
          0.9983659386634827, 0.9572147727012634 },
        { "indeterminate", 1300000, 48.0, 48.0, 4.892158641445229, 32.892200487026166,
          0.49442824721336365, 0.4949014484882355, 0.0, 0.032642900943756104, 0.9888564944267273,
          0.9571599960327148 },
        { "indeterminate", 1500000, 48.0, 48.0, 6.749694097892907, 32.892200487026166,
          0.4998264778405428, 0.49976594882900827, -0.0005911849439144135, -0.0009432705701328814,
          1.000244140625, 1.0004751682281494 },
        { "indeterminate", 1950000, 48.0, 48.0, 7.338237962167843, 32.892200487026166,
          0.49999999999999994, 0.5, -5.5400352042567574e-17, 1.1080070408513515e-16, 1.0, 1.0 },
        { "indeterminate", 2600000, 48.0, 48.0, 3.501131975710871, 32.892200487026166,
          0.5030948128551245, 0.4999506927561015, 0.008290451020002365, 0.0051956488750875,
          0.9978991746902466, 0.9947057366371155 },
        { "indeterminate", 3250000, 48.0, 48.0, 5.947211296433485, 32.892200487026166,
          0.5001629665493965, 0.4999999897554517, 0.025095179677009583, 0.02512679435312748,
          0.9752307534217834, 0.9748731851577759 },
        { "indeterminate", 3900000, 48.0, 48.0, 8.393290617156099, 32.892200487026166,
          0.49999999068677425, 0.5000000046566129, 0.014115910977125168, 0.014121362939476967,
          0.9858840703964233, 0.9858786463737488 },
        { "indeterminate", 4549999, 48.0, 48.0, 10.832177213086382, 32.892200487026166,
          0.5000000121071935, 0.5000000041472958, 0.017308557406067848, 0.00011415118933655322,
          0.9826914668083191, 0.9998858571052551 },
        { "indeterminate", 4550000, 48.0, 48.0, 10.839369937878715, 32.892200487026166,
          0.49999999813735485, 0.4969322085380554, 0.017054911702871323, 0.0, 0.9829450845718384,
          0.9938644170761108 },
        { "indeterminate", 4666000, 48.0, 48.0, 5.70753850947127, 32.892200487026166,
          0.4999679569154978, 0.4884366861078888, 0.015734244138002396, 0.007283721584826708,
          0.9842016696929932, 0.9695896506309509 },
        { "indeterminate", 4700000, 48.0, 48.0, 6.057065357935751, 32.892200487026166,
          0.49998834496364, 0.48653488187119365, 0.015331144444644451, 0.009506559930741787,
          0.9846455454826355, 0.9635632038116455 },
        { "indeterminate", 5200000, 48.0, 48.0, 0.7190786442421557, 32.892200487026166, 0.5,
          0.48508170404238626, 0.0, 0.0010416539153084159, 1.0, 0.9691217541694641 },
        { "indeterminate", 9332000, 48.0, 48.0, 4.821813303136451, 32.892200487026166,
          0.5000139656476676, 0.49379824148491025, 0.014825082384049892, 0.012269348837435246,
          0.9852028489112854, 0.9753271341323853 },
        { "indeterminate", 18200000, 48.0, 48.0, 5.658367908437339, 32.892200487026166,
          0.49999999813735485, 0.4969322085380554, 0.017054911702871323, 0.0, 0.9829450845718384,
          0.9938644170761108 },
        { "indeterminate", 20000000, 48.0, 48.0, 6.5030682006140985, 32.892200487026166,
          0.500083293125499, 0.5001123791589634, 0.00028382858727127314, 0.0004528652934823185,
          0.9998827576637268, 0.9997718930244446 },
        { "indeterminate", 61234567, 48.0, 48.0, 5.088908791524996, 32.892200487026166,
          0.5023069663438946, 0.49999998952262104, 0.0069208708591759205, 0.004613914992660284,
          0.9976930618286133, 0.9953860640525818 },
        { "indeterminate 96 by 64", 0, 96.0, 64.0, 0.0, 43.85626731603489, 0.49999999813735485,
          0.4969322085380554, 0.017054911702871323, 0.0, 0.9829450845718384, 0.9938644170761108 },
        { "indeterminate 96 by 64", 100000, 96.0, 64.0, 0.96304585325419, 43.85626731603489,
          0.49995675031095743, 0.48948072665371, 0.015955554321408272, 0.006063148844987154,
          0.9839579463005066, 0.9728983044624329 },
        { "indeterminate 96 by 64", 650000, 96.0, 64.0, 2.4460793207226144, 43.85626731603489, 0.5,
          0.48508170404238626, 0.0, 0.0010416539153084159, 1.0, 0.9691217541694641 },
        { "indeterminate 96 by 64", 1000000, 96.0, 64.0, 4.587397350549987, 43.85626731603489,
          0.5000003033783287, 0.49685813672840595, 0.0017458903603255749, 0.035556767135858536,
          0.9982547163963318, 0.9581595063209534 },
        { "indeterminate custom", 0, 48.0, 48.0, 0.0, 32.598846298223876, 0.4984458386898041,
          0.4892010670155287, 0.0, 0.056214746087789536, 0.9968916773796082, 0.9221873879432678 },
        { "indeterminate custom", 100000, 48.0, 48.0, 0.96304585325419, 32.598846298223876,
          0.5126438094303012, 0.49489606730639935, 0.02675669454038143, 0.02656891569495201,
          0.998530924320221, 0.9632232189178467 },
        { "indeterminate custom", 650000, 48.0, 48.0, 2.4460793207226144, 32.598846298223876, 0.5,
          0.5, 0.0, 0.0, 1.0, 1.0 },
        { "indeterminate custom", 1000000, 48.0, 48.0, 4.587397350549987, 32.598846298223876,
          0.5000000018626451, 0.5014298930764198, 0.014717821031808853, 0.05647559463977814,
          0.9852821826934814, 0.9463841915130615 },
        { "indeterminate custom", 1300000, 48.0, 48.0, 4.892158641445229, 32.598846298223876, 0.5,
          0.5000000111758709, 0.0, 0.05493893474340439, 1.0, 0.9450610876083374 },
        { "indeterminate custom", 1950000, 48.0, 48.0, 7.338237962167843, 32.598846298223876,
          0.4984458386898041, 0.4892010670155287, 0.0, 0.056214746087789536, 0.9968916773796082,
          0.9221873879432678 },
        { "indeterminate custom", 2000000, 48.0, 48.0, 7.695632137309416, 32.598846298223876,
          0.503417344763875, 0.4911952093243599, 0.00936901941895485, 0.04583407938480377,
          0.9974656701087952, 0.936556339263916 },
        { "determinate", 0, 48.0, 48.0, -0.0, 32.892200487026166, 0.5, 0.5000000058207661,
          0.008026301860809326, 0.007342946249991655, 0.9919736981391907, 0.9926570653915405 },
        { "determinate", 1000, 48.0, 48.0, -0.0031415926535897933, 32.892200487026166,
          0.4999999930150807, 0.4999999883584678, 0.008130953647196293, 0.007335699163377285,
          0.9918690323829651, 0.9926642775535583 },
        { "determinate", 100000, 48.0, 48.0, -0.3141592653589793, 32.892200487026166,
          0.500000013038516, 0.4999999983701855, 0.01770409569144249, 0.006613430101424456,
          0.9822959303855896, 0.9933865666389465 },
        { "determinate", 250000, 48.0, 48.0, -0.7853981633974483, 32.892200487026166,
          0.5000000093132257, 0.500000013737008, 0.02440132573246956, 0.005511192139238119,
          0.9755986928939819, 0.9944888353347778 },
        { "determinate", 500000, 48.0, 48.0, -1.5707963267948966, 32.892200487026166,
          0.5000000055879354, 0.49999998917337507, 0.021952521055936813, 0.003674127859994769,
          0.9780474901199341, 0.9963258504867554 },
        { "determinate", 750000, 48.0, 48.0, -2.356194490192345, 32.892200487026166,
          0.5000000018626451, 0.49999999458668754, 0.019503716379404068, 0.0018370639299973845,
          0.9804962873458862, 0.9981629252433777 },
        { "determinate", 999000, 48.0, 48.0, -3.1384510609362035, 32.892200487026166,
          0.5000000074505806, 0.5000000084423846, 0.01706470549106598, 0.000007348256076511461,
          0.9829353094100952, 0.9999926686286926 },
        { "determinate", 1000000, 48.0, 48.0, -3.141592653589793, 32.892200487026166,
          0.49999999813735485, 0.5, 0.017054911702871323, 0.0, 0.9829450845718384, 1.0 },
        { "determinate", 1500000, 48.0, 48.0, -3.141592653589793, 32.892200487026166,
          0.49999999813735485, 0.5, 0.017054911702871323, 0.0, 0.9829450845718384, 1.0 },
        { "determinate", -1000000, 48.0, 48.0, -0.0, 32.892200487026166, 0.5, 0.5000000058207661,
          0.008026301860809326, 0.007342946249991655, 0.9919736981391907, 0.9926570653915405 },
        { "determinate custom", 0, 48.0, 48.0, -0.0, 32.598846298223876, 0.4984458386898041,
          0.4892010670155287, 0.0, 0.056214746087789536, 0.9968916773796082, 0.9221873879432678 },
        { "determinate custom", 250000, 48.0, 48.0, -0.7853981633974483, 32.598846298223876,
          0.5119070187211037, 0.49460051860660315, 0.02536816895008087, 0.028107373043894768,
          0.9984458684921265, 0.9610936641693115 },
        { "determinate custom", 500000, 48.0, 48.0, -1.5707963267948966, 32.598846298223876, 0.5,
          0.5, 0.0, 0.0, 1.0, 1.0 },
        { "determinate custom", 600000, 48.0, 48.0, -1.8849555921538759, 32.598846298223876,
          0.4999999958090484, 0.5032642837613821, 0.0027686869725584984, 0.017516326159238815,
          0.9972313046455383, 0.9890122413635254 },
        { "determinate custom", 1000000, 48.0, 48.0, -3.141592653589793, 32.598846298223876,
          0.5000000088475645, 0.5000000111758709, 0.013843434862792492, 0.05493893474340439,
          0.9861565828323364, 0.9450610876083374 },
        { "after 0.7", 0, 48.0, 48.0, -2.199114857512855, 32.892200487026166, 0.49999999813735485,
          0.4969322085380554, 0.017054911702871323, 0.0, 0.9829450845718384, 0.9938644170761108 },
        { "after 0.7", 100000, 48.0, 48.0, -1.236069004258665, 32.892200487026166,
          0.49995675031095743, 0.48948072665371, 0.015955554321408272, 0.006063148844987154,
          0.9839579463005066, 0.9728983044624329 },
        { "after 0.7", 650000, 48.0, 48.0, 0.24696446320975918, 32.892200487026166, 0.5,
          0.48508170404238626, 0.0, 0.0010416539153084159, 1.0, 0.9691217541694641 },
        { "after 0.7", 700000, 48.0, 48.0, 0.6043586383513326, 32.892200487026166,
          0.5000000474246917, 0.48697472852654755, 0.0003032440727110952, 0.007036591414362192,
          0.9996968507766724, 0.9669128656387329 },
        { "after 0.7 and 700 ms", 0, 48.0, 48.0, 0.6043586383513326, 32.598846298223876,
          0.4984458386898041, 0.4892010670155287, 0.0, 0.056214746087789536, 0.9968916773796082,
          0.9221873879432678 },
        { "after 0.7 and 700 ms", 100000, 48.0, 48.0, 1.5674044916055228, 32.598846298223876,
          0.5126438094303012, 0.49489606730639935, 0.02675669454038143, 0.02656891569495201,
          0.998530924320221, 0.9632232189178467 },
        { "after 0.7 and 700 ms", 650000, 48.0, 48.0, 3.050437959073947, 32.598846298223876, 0.5,
          0.5, 0.0, 0.0, 1.0, 1.0 },
        { "after 0.7 and 700 ms", 700000, 48.0, 48.0, 3.4078321342155204, 32.598846298223876,
          0.5000000087311491, 0.5033268621191382, 0.002556341467425227, 0.01679879240691662,
          0.997443675994873, 0.9898549318313599 },
        // polygon_reference: poses end
};

// The shapes the reference gives its indicators of other shapes
// (tools/polygon_reference/test/polygon_reference_test.dart, custom)
QList<RoundedPolygon> customPolygons()
{
    return { MaterialShapes::polygon(MaterialShapes::Triangle),
             MaterialShapes::polygon(MaterialShapes::Square),
             MaterialShapes::polygon(MaterialShapes::Heart) };
}

const QList<int> customShapes { MaterialShapes::Triangle, MaterialShapes::Square,
                                MaterialShapes::Heart };

bool isCase(const PoseRow &row, const char *name)
{
    return std::strcmp(row.name, name) == 0;
}

// What a row is a pose of: its morphs, the scale of its shapes, and the pose
struct Expected
{
    QList<Morph> morphs;
    double scaleFactor = 1.0;
    Pose pose;
};

Expected expected(const PoseRow &row)
{
    Expected e;
    const bool custom = std::strstr(row.name, "custom") || isCase(row, "after 0.7 and 700 ms");
    const bool determinate = std::strncmp(row.name, "determinate", 11) == 0;
    if (custom) {
        e.morphs = buildMorphs(customPolygons(), !determinate);
        e.scaleFactor = calculateScaleFactor(customPolygons());
    } else {
        e.morphs = determinate ? defaultDeterminateMorphs() : defaultIndeterminateMorphs();
        e.scaleFactor = defaultScaleFactor();
    }
    if (determinate) {
        // the value is clamped (loading_indicator.dart:285)
        const double value = std::clamp(row.at / 1e6, 0.0, 1.0);
        e.pose = determinatePose(value, int(e.morphs.size()));
    } else {
        double startRotation = 0.0;
        // from the value 0.7, and from there 700 ms on (loading_indicator.dart:412-414)
        if (isCase(row, "after 0.7") || isCase(row, "after 0.7 and 700 ms"))
            startRotation = determinateRotation(0.7);
        if (isCase(row, "after 0.7 and 700 ms"))
            startRotation = indeterminatePose(700000, 7, startRotation).rotation;
        e.pose = indeterminatePose(row.at, int(e.morphs.size()), startRotation);
    }
    return e;
}

// How far a number may lie from the original's.
//
// The rotation and the scale are doubles of a few operations after a sine, a cosine and a
// power of the C library (the spring), which can differ from the Dart VM's by an ulp or so:
// 1e-12 of a turn or of a pixel leaves three digits of room, as for the spring
// (tests/auto/spring/tst_springsimulation.cpp). Where the table was written, on macOS on
// arm64, nothing is allowed, as for the shapes (tests/auto/polygon/polygoncases.h).
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
constexpr double bound = 0.0;
#else
constexpr double bound = 1e-12;
#endif
// The bounds of the path and their center are of single precision numbers, as the source's
// Path keeps its points (flutter 3.47.9: engine/src/flutter/lib/ui/painting/path.cc:315-323).
// A double that differs in its last digit can round to the next single, 6e-8 of a shape of
// the size 1; where the doubles are the same, as on macOS on arm64, these are too, and
// nothing is allowed there.
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
constexpr double singleBound = 0.0;
#else
constexpr double singleBound = 1.2e-7;
#endif

double largestDifference = 0.0;

bool near(double actual, double expectedValue, double allowed)
{
    const double difference = std::abs(actual - expectedValue);
    largestDifference = std::max(largestDifference, difference);
    return difference <= allowed;
}

// The numbers of an SVG path of moves, curves and a close: "M x y C x y x y x y ... Z"
QList<double> pathNumbers(const QString &path)
{
    QList<double> numbers;
    const QStringList words = path.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString &word : words) {
        bool ok = false;
        const double number = word.toDouble(&ok);
        if (ok)
            numbers.append(number);
    }
    return numbers;
}

} // namespace

#define COMPARE_WITHIN(actual, expected, allowed)                                             \
    QVERIFY2(near((actual), (expected), (allowed)),                                           \
             qPrintable(QStringLiteral("%1 here, %2 in the original, %3 apart, %4 allowed")   \
                                .arg(actual, 0, 'g', 17)                                      \
                                .arg(expected, 0, 'g', 17)                                    \
                                .arg(std::abs((actual) - (expected)), 0, 'g', 3)              \
                                .arg(allowed, 0, 'g', 3)))

void tst_LoadingIndicatorMotion::constants()
{
    QCOMPARE(morphInterval, 650); // loading_indicator.dart:33
    QCOMPARE(globalRotationDuration, 4666); // loading_indicator.dart:37
    QCOMPARE(morphSpringMass, 1.0); // loading_indicator.dart:47
    QCOMPARE(morphSpringStiffness, 200.0);
    QCOMPARE(morphSpringDampingRatio, 0.6);
    // generated/loading_indicator_defaults_m3e.g.dart:24
    QCOMPARE(activeIndicatorScale, 38.0 / 48.0);
}

// loading_indicator.dart:244-254, 262-270
void tst_LoadingIndicatorMotion::defaultShapes()
{
    const QList<RoundedPolygon> indeterminate = indeterminatePolygons();
    QCOMPARE(indeterminate.size(), 7);
    const MaterialShapes::Shape shapes[] = {
        MaterialShapes::SoftBurst, MaterialShapes::Cookie9Sided, MaterialShapes::Pentagon,
        MaterialShapes::Pill,      MaterialShapes::Sunny,        MaterialShapes::Cookie4Sided,
        MaterialShapes::Oval,
    };
    for (int i = 0; i < 7; ++i)
        QVERIFY(indeterminate[i] == MaterialShapes::polygon(shapes[i]));

    const QList<RoundedPolygon> determinate = determinatePolygons();
    QCOMPARE(determinate.size(), 2);
    QVERIFY(determinate[1] == MaterialShapes::polygon(MaterialShapes::SoftBurst));
    // the circle, turned: the same bounds, to what rounding leaves, and other curves
    const RoundedPolygon circle = MaterialShapes::polygon(MaterialShapes::Circle);
    QVERIFY(!(determinate[0] == circle));
    QCOMPARE(determinate[0].cubics().size(), circle.cubics().size());
    QVERIFY(std::abs(determinate[0].calculateBounds().right - 1.0) < 1e-5);
    QVERIFY(determinate[0] == rotated(circle, 2 * M_PI / 20));

    // an indeterminate indicator goes round, a determinate one does not
    // (loading_indicator.dart:461-469)
    QCOMPARE(defaultIndeterminateMorphs().size(), 7);
    QCOMPARE(defaultDeterminateMorphs().size(), 1);
    QVERIFY(defaultIndeterminateMorphs().last().end() == indeterminate[0].normalized());
    QVERIFY(defaultIndeterminateMorphs().first().start() == indeterminate[0].normalized());
    // it ends on the first shape of the indeterminate one (loading_indicator.dart:259-261)
    QVERIFY(defaultDeterminateMorphs().first().end()
            == defaultIndeterminateMorphs().first().start());
}

// loading_indicator.dart:46-52: the framework's simulation of that spring, at its end once it
// is done, and beyond 1 on its way
void tst_LoadingIndicatorMotion::morphSpringIsTheSource()
{
    const Material3::SpringSimulation spring(
            Material3::SpringDescription::withDampingRatio(1.0, 200.0, 0.6), 0.0, 1.0, 0.0, true);
    double highest = 0.0;
    for (int ms = 0; ms <= 650; ++ms) {
        QCOMPARE(morphSpring(ms / 1000.0), spring.x(ms / 1000.0));
        highest = std::max(highest, morphSpring(ms / 1000.0));
    }
    QCOMPARE(morphSpring(0.0), 0.0);
    QVERIFY(highest > 1.05 && highest < 1.15);
    // not yet at rest when the next morph begins, so never snapped to its end: the source
    // lets it run the whole interval (loading_indicator.dart:44-45)
    QVERIFY(std::abs(morphSpring(0.649999) - 1.0) > 1e-3);
    QVERIFY(std::abs(morphSpring(0.649999) - 1.0) < 1e-2);
    for (int ms = 1; ms < 650; ++ms)
        QVERIFY(morphSpring(ms / 1000.0) != 1.0);
}

void tst_LoadingIndicatorMotion::poses_data()
{
    QTest::addColumn<int>("index");
    for (int i = 0; i < int(std::size(poseRows)); ++i) {
        QTest::newRow(qPrintable(QStringLiteral("%1 at %2")
                                         .arg(QLatin1StringView(poseRows[i].name))
                                         .arg(poseRows[i].at)))
                << i;
    }
}

// What the original paints at a moment or for a value: how far it is turned, how large the
// shape is, and the bounds of its outline with their center
void tst_LoadingIndicatorMotion::poses()
{
    QFETCH(int, index);
    const PoseRow &row = poseRows[index];
    const Expected e = expected(row);

    COMPARE_WITHIN(e.pose.rotation, row.rotation, bound);
    // loading_indicator.dart:524, 587
    const double side = std::min(row.width, row.height) * (e.scaleFactor * activeIndicatorScale);
    COMPARE_WITHIN(side, row.scale, bound * 100);

    const Outline shape = outline(e.morphs[e.pose.morphIndex], e.pose.morphProgress);
    COMPARE_WITHIN(shape.center.x(), row.centerX, singleBound);
    COMPARE_WITHIN(shape.center.y(), row.centerY, singleBound);
    COMPARE_WITHIN(shape.bounds.left, row.bounds[0], singleBound);
    COMPARE_WITHIN(shape.bounds.top, row.bounds[1], singleBound);
    COMPARE_WITHIN(shape.bounds.right, row.bounds[2], singleBound);
    COMPARE_WITHIN(shape.bounds.bottom, row.bounds[3], singleBound);

    if (index == int(std::size(poseRows)) - 1)
        qInfo("the largest difference from the original: %g", largestDifference);
}

// loading_indicator.dart:313-326
void tst_LoadingIndicatorMotion::determinatePoseRules()
{
    // one morph: the value is its progress
    QCOMPARE(determinatePose(0.0, 1).morphIndex, 0);
    QCOMPARE(determinatePose(0.0, 1).morphProgress, 0.0);
    QCOMPARE(determinatePose(0.25, 1).morphProgress, 0.25);
    // 1 is the end of the last morph, not the start of one after it
    QCOMPARE(determinatePose(1.0, 1).morphIndex, 0);
    QCOMPARE(determinatePose(1.0, 1).morphProgress, 1.0);
    // several: each has the same share
    QCOMPARE(determinatePose(0.25, 2).morphIndex, 0);
    QCOMPARE(determinatePose(0.25, 2).morphProgress, 0.5);
    QCOMPARE(determinatePose(0.5, 2).morphIndex, 1);
    QCOMPARE(determinatePose(0.5, 2).morphProgress, 0.0);
    QCOMPARE(determinatePose(0.75, 2).morphIndex, 1);
    QCOMPARE(determinatePose(0.75, 2).morphProgress, 0.5);
    QCOMPARE(determinatePose(1.0, 2).morphIndex, 1);
    QCOMPARE(determinatePose(1.0, 2).morphProgress, 1.0);
    // half a turn against the clock over the range
    QCOMPARE(determinateRotation(0.0), 0.0);
    QCOMPARE(determinateRotation(0.5), -M_PI / 2);
    QCOMPARE(determinatePose(1.0, 3).rotation, -M_PI);
}

// loading_indicator.dart:330-347
void tst_LoadingIndicatorMotion::indeterminatePoseRules()
{
    QCOMPARE(indeterminatePose(0, 7, 0.0).morphIndex, 0);
    QCOMPARE(indeterminatePose(0, 7, 0.0).morphProgress, 0.0);
    QCOMPARE(indeterminatePose(0, 7, 0.0).rotation, 0.0);
    QCOMPARE(indeterminatePose(0, 7, 1.5).rotation, 1.5);
    // the next morph with the microsecond its interval ends at
    QCOMPARE(indeterminatePose(649999, 7, 0.0).morphIndex, 0);
    QCOMPARE(indeterminatePose(650000, 7, 0.0).morphIndex, 1);
    QCOMPARE(indeterminatePose(650000, 7, 0.0).morphProgress, 0.0);
    // round after the last
    QCOMPARE(indeterminatePose(6 * 650000, 7, 0.0).morphIndex, 6);
    QCOMPARE(indeterminatePose(7 * 650000, 7, 0.0).morphIndex, 0);
    QCOMPARE(indeterminatePose(7 * 650000 + 1, 3, 0.0).morphIndex, 1);
    // at the start of a morph: a quarter turn for each morph before it, of four, and the
    // steady turn of 4666 ms
    for (int morphs = 0; morphs < 9; ++morphs) {
        const qint64 us = morphs * 650000ll;
        const double steady = double(us % 4666000) / 4666000;
        const double rotation = 2 * M_PI * (steady + (morphs % 4) / 4.0);
        QVERIFY(std::abs(indeterminatePose(us, 7, 0.0).rotation - rotation) < 1e-12);
    }
    // far on, where a count of milliseconds in 32 bits would have ended
    QCOMPARE(indeterminatePose(5000000000000ll, 7, 0.0).morphIndex,
             int((5000000000000ll / 650000) % 7));
}

// loading_indicator.dart:477-498
void tst_LoadingIndicatorMotion::scaleFactorRules()
{
    // a circle fills its bounds however it is turned; a square needs its diagonal
    const RoundedPolygon circle = RoundedPolygon::circle(16);
    QVERIFY(std::abs(calculateScaleFactor({ circle }) - 1.0) < 1e-3);
    const RoundedPolygon square = RoundedPolygon::rectangle(2, 2);
    QVERIFY(std::abs(calculateScaleFactor({ square }) - std::sqrt(0.5)) < 1e-12);
    // the smallest of the shapes counts, and a shape of no size none
    QCOMPARE(calculateScaleFactor({ circle, square, RoundedPolygon() }),
             calculateScaleFactor({ square }));
    QCOMPARE(calculateScaleFactor({}), 1.0);
    // a long shape by its longer side: a pill of 4 by 1 turns in a circle of 4 across
    const RoundedPolygon pill = RoundedPolygon::pill(4, 1);
    QVERIFY(std::abs(calculateScaleFactor({ pill }) - 1.0) < 1e-3);
    // both rows of the default shapes have one scale (loading_indicator.dart:374-377)
    QCOMPARE(defaultScaleFactor(),
             calculateScaleFactor(determinatePolygons() + indeterminatePolygons()));
    QVERIFY(defaultScaleFactor() > 0.8 && defaultScaleFactor() < 0.9);
}

void tst_LoadingIndicatorMotion::objectDefaults()
{
    LoadingIndicatorMotion motion;
    QVERIFY(!motion.isIndeterminate());
    QCOMPARE(motion.position(), 0.0);
    QCOMPARE(motion.clock(), 0.0);
    QCOMPARE(motion.extent(), 0.0);
    QVERIFY(motion.polygons().isEmpty());
    QCOMPARE(motion.rotation(), 0.0);
    QCOMPARE(motion.elapsed(), 0);
    QVERIFY(motion.cycle() > 0);
    // nothing to draw without a size
    QVERIFY(motion.path().isEmpty());
    QCOMPARE(motion.indicatorExtent(), 0.0);

    motion.setExtent(48);
    QCOMPARE(motion.indicatorExtent(), 38.0);
    QVERIFY(motion.path().startsWith(QLatin1String("M ")));
    QVERIFY(motion.path().endsWith(QLatin1String(" Z")));
}

void tst_LoadingIndicatorMotion::objectAgainstReference_data()
{
    poses_data();
}

// The same rows through the object the QML file reads: its rotation, in degrees, and its
// path, whose bounds are the original's scaled into the box of the active indicator
void tst_LoadingIndicatorMotion::objectAgainstReference()
{
    QFETCH(int, index);
    const PoseRow &row = poseRows[index];
    const bool determinate = std::strncmp(row.name, "determinate", 11) == 0;

    LoadingIndicatorMotion motion;
    motion.setExtent(std::min(row.width, row.height));
    if (isCase(row, "after 0.7") || isCase(row, "after 0.7 and 700 ms"))
        motion.setPosition(0.7);
    if (std::strstr(row.name, "custom"))
        motion.setPolygons(customShapes);
    if (determinate) {
        motion.setPosition(row.at / 1e6);
    } else {
        motion.setIndeterminate(true);
        if (isCase(row, "after 0.7 and 700 ms")) {
            motion.setClock(700);
            motion.setPolygons(customShapes);
            // the clock goes on, the animation of the indicator begins again
            // (loading_indicator.dart:415-417)
            QCOMPARE(motion.elapsed(), 0);
            motion.setClock(700 + row.at / 1000.0);
        } else {
            motion.setClock(row.at / 1000.0);
        }
        QCOMPARE(motion.elapsed(), row.at);
    }

    COMPARE_WITHIN(motion.rotation(), row.rotation * 180 / M_PI, 1e-10);

    // the box of the active indicator, 38 of 48, and in its middle the center of the
    // bounds (loading_indicator.dart:587-599)
    const double box = motion.indicatorExtent();
    QCOMPARE(box, std::min(row.width, row.height) * 38.0 / 48.0);
    const QList<double> numbers = pathNumbers(motion.path());
    QVERIFY(numbers.size() >= 8 && numbers.size() % 6 == 2);
    double left = numbers[0];
    double right = numbers[0];
    double top = numbers[1];
    double bottom = numbers[1];
    for (qsizetype i = 0; i + 1 < numbers.size(); i += 2) {
        left = std::min(left, numbers[i]);
        right = std::max(right, numbers[i]);
        top = std::min(top, numbers[i + 1]);
        bottom = std::max(bottom, numbers[i + 1]);
    }
    // the path is written with six digits behind the point
    const double written = 1e-5;
    const auto place = [&](double original, double center) {
        return box / 2 + (original - center) * row.scale;
    };
    COMPARE_WITHIN(left, place(row.bounds[0], row.centerX), written);
    COMPARE_WITHIN(right, place(row.bounds[2], row.centerX), written);
    COMPARE_WITHIN(top, place(row.bounds[1], row.centerY), written);
    COMPARE_WITHIN(bottom, place(row.bounds[3], row.centerY), written);
    COMPARE_WITHIN((left + right) / 2, box / 2, written);
    COMPARE_WITHIN((top + bottom) / 2, box / 2, written);
}

// Every curve of the outline, in the place the painter gives it (loading_indicator.dart:
// 594-600, without the rotation, which the item has)
void tst_LoadingIndicatorMotion::objectPathIsTheOutline()
{
    LoadingIndicatorMotion motion;
    motion.setExtent(96);
    motion.setPosition(0.4);

    const Outline shape = outline(defaultDeterminateMorphs().first(), 0.4);
    const double box = 96 * 38.0 / 48.0;
    const double side = 96 * (defaultScaleFactor() * activeIndicatorScale);
    QList<double> expectedNumbers;
    const auto add = [&](double x, double y) {
        expectedNumbers.append(box / 2 + (x - shape.center.x()) * side);
        expectedNumbers.append(box / 2 + (y - shape.center.y()) * side);
    };
    add(shape.cubics.first().anchor0X, shape.cubics.first().anchor0Y);
    for (const CubicBezier &cubic : shape.cubics) {
        add(cubic.control0X, cubic.control0Y);
        add(cubic.control1X, cubic.control1Y);
        add(cubic.anchor1X, cubic.anchor1Y);
    }
    const QList<double> numbers = pathNumbers(motion.path());
    QCOMPARE(numbers.size(), expectedNumbers.size());
    for (qsizetype i = 0; i < numbers.size(); ++i)
        QVERIFY2(std::abs(numbers[i] - expectedNumbers[i]) < 1e-6, qPrintable(QString::number(i)));
    QCOMPARE(motion.path().count(QLatin1Char('M')), 1);
    QCOMPARE(motion.path().count(QLatin1Char('C')), shape.cubics.size());
    QCOMPARE(motion.path().count(QLatin1Char('Z')), 1);
}

// The clock is an animation that begins at 0 whenever it starts. The indicator's own time
// goes on from where it was: an indicator that was hidden does not jump.
void tst_LoadingIndicatorMotion::objectClockGoesOnAfterAStop()
{
    LoadingIndicatorMotion motion;
    motion.setExtent(48);
    motion.setIndeterminate(true);
    motion.setClock(16);
    motion.setClock(300);
    QCOMPARE(motion.elapsed(), 300000);
    const qreal rotation = motion.rotation();
    const QString path = motion.path();

    // stopped, and started again: the animation writes its start
    motion.setClock(0);
    QCOMPARE(motion.elapsed(), 300000);
    QCOMPARE(motion.rotation(), rotation);
    QCOMPARE(motion.path(), path);
    motion.setClock(100);
    QCOMPARE(motion.elapsed(), 400000);
    QVERIFY(motion.rotation() > rotation);

    // to the microsecond, also of a time between two milliseconds
    motion.setClock(100.0005);
    QCOMPARE(motion.elapsed(), 400001);
    motion.setClock(250.0);
    QCOMPARE(motion.elapsed(), 550000);

    // a value has no time: the animation's last number changes nothing
    motion.setIndeterminate(false);
    QCOMPARE(motion.elapsed(), 0);
    motion.setClock(900);
    QCOMPARE(motion.elapsed(), 0);
    // and when it is indeterminate again its time begins, with the animation at its start
    motion.setIndeterminate(true);
    motion.setClock(0);
    motion.setClock(50);
    QCOMPARE(motion.elapsed(), 50000);
    // not a number is no time
    motion.setClock(std::nan(""));
    QCOMPARE(motion.elapsed(), 50000);
}

// loading_indicator.dart:407-418: what comes next begins at the turn that was drawn last
void tst_LoadingIndicatorMotion::objectKeepsItsTurn()
{
    LoadingIndicatorMotion motion;
    motion.setExtent(48);
    motion.setPosition(0.5);
    QCOMPARE(motion.rotation(), -90.0);
    // from a value: its turn
    motion.setIndeterminate(true);
    QCOMPARE(motion.rotation(), -90.0);
    motion.setClock(1000);
    const qreal turned = motion.rotation();
    QVERIFY(std::abs(turned - (-90.0 + indeterminatePose(1000000, 7, 0.0).rotation * 180 / M_PI))
            < 1e-9);
    // to a value: the value's turn, at once (loading_indicator.dart:583-586)
    motion.setPosition(0.25);
    QCOMPARE(motion.rotation(), turned);
    motion.setIndeterminate(false);
    QCOMPARE(motion.rotation(), -45.0);
    // and back: from the value's
    motion.setIndeterminate(true);
    QCOMPARE(motion.rotation(), -45.0);
    QCOMPARE(motion.elapsed(), 0);

    // other shapes while it turns: from the turn it has, and the first of them
    motion.setClock(1000);
    motion.setClock(1400);
    const qreal before = motion.rotation();
    motion.setPolygons(customShapes);
    QCOMPARE(motion.rotation(), before);
    QCOMPARE(motion.elapsed(), 0);
    // the same shapes again are no change
    motion.setClock(1500);
    motion.setPolygons(customShapes);
    QCOMPARE(motion.elapsed(), 100000);

    // a value that changes does not begin anything
    LoadingIndicatorMotion determinate;
    determinate.setExtent(48);
    determinate.setPosition(0.2);
    determinate.setPosition(0.6);
    QVERIFY(std::abs(determinate.rotation() - (-0.6 * 180)) < 1e-12);
    // beyond its range: clamped (loading_indicator.dart:285)
    determinate.setPosition(3.0);
    QCOMPARE(determinate.rotation(), -180.0);
    determinate.setPosition(-1.0);
    QCOMPARE(determinate.rotation(), 0.0);
}

void tst_LoadingIndicatorMotion::objectPolygons()
{
    LoadingIndicatorMotion motion;
    motion.setExtent(48);
    const QString defaults = motion.path();

    motion.setPolygons(customShapes);
    QCOMPARE(motion.polygons(), customShapes);
    QVERIFY(motion.path() != defaults);

    // none are the defaults again (loading_indicator.dart:431-434)
    motion.setPolygons({});
    QCOMPARE(motion.path(), defaults);

    // the source asserts at least two (loading_indicator.dart:441-445); here a warning and
    // the defaults
    QTest::ignoreMessage(QtWarningMsg,
                         "Material3: LoadingIndicator: polygons needs at least two shapes to "
                         "morph between, 1 given");
    motion.setPolygons({ MaterialShapes::Heart });
    QCOMPARE(motion.path(), defaults);

    // a number that is no shape: a warning, and the defaults
    QTest::ignoreMessage(QtWarningMsg,
                         "Material3: LoadingIndicator: 99 in polygons is no shape of "
                         "MaterialShapes");
    motion.setPolygons({ MaterialShapes::Heart, 99 });
    QCOMPARE(motion.path(), defaults);
}

void tst_LoadingIndicatorMotion::objectNotifies()
{
    LoadingIndicatorMotion motion;
    QSignalSpy indeterminate(&motion, &LoadingIndicatorMotion::indeterminateChanged);
    QSignalSpy position(&motion, &LoadingIndicatorMotion::positionChanged);
    QSignalSpy clock(&motion, &LoadingIndicatorMotion::clockChanged);
    QSignalSpy extent(&motion, &LoadingIndicatorMotion::extentChanged);
    QSignalSpy polygons(&motion, &LoadingIndicatorMotion::polygonsChanged);
    QSignalSpy rotation(&motion, &LoadingIndicatorMotion::rotationChanged);
    QSignalSpy path(&motion, &LoadingIndicatorMotion::pathChanged);

    motion.setExtent(48);
    QCOMPARE(extent.size(), 1);
    QCOMPARE(path.size(), 1);
    motion.setExtent(48);
    QCOMPARE(extent.size(), 1);

    motion.setPosition(0.5);
    QCOMPARE(position.size(), 1);
    QCOMPARE(rotation.size(), 1);
    QCOMPARE(path.size(), 2);
    motion.setPosition(0.5);
    QCOMPARE(position.size(), 1);

    motion.setIndeterminate(true);
    QCOMPARE(indeterminate.size(), 1);
    // the same turn, another shape
    QCOMPARE(rotation.size(), 1);
    QCOMPARE(path.size(), 3);

    motion.setClock(100);
    QCOMPARE(clock.size(), 1);
    QCOMPARE(rotation.size(), 2);
    QCOMPARE(path.size(), 4);
    motion.setClock(100);
    QCOMPARE(clock.size(), 1);

    // a value while indeterminate is noted and draws nothing
    motion.setPosition(0.75);
    QCOMPARE(position.size(), 2);
    QCOMPARE(rotation.size(), 2);
    QCOMPARE(path.size(), 4);

    motion.setPolygons(customShapes);
    QCOMPARE(polygons.size(), 1);
    QCOMPARE(path.size(), 5);
    motion.setPolygons(customShapes);
    QCOMPARE(polygons.size(), 1);
}

// Declared in QML, the object gets its properties one after the other; it writes its path
// once, when it has all of them
void tst_LoadingIndicatorMotion::objectWaitsForItsProperties()
{
    LoadingIndicatorMotion motion;
    QSignalSpy rotation(&motion, &LoadingIndicatorMotion::rotationChanged);
    QSignalSpy path(&motion, &LoadingIndicatorMotion::pathChanged);
    motion.classBegin();
    motion.setPosition(0.5);
    motion.setPolygons(customShapes);
    motion.setExtent(48);
    QVERIFY(motion.path().isEmpty());
    QCOMPARE(motion.rotation(), 0.0);
    QCOMPARE(path.size(), 0);
    QCOMPARE(rotation.size(), 0);

    motion.componentComplete();
    QCOMPARE(path.size(), 1);
    QCOMPARE(rotation.size(), 1);
    QCOMPARE(motion.rotation(), -90.0);

    LoadingIndicatorMotion same;
    same.setExtent(48);
    same.setPolygons(customShapes);
    same.setPosition(0.5);
    QCOMPARE(motion.path(), same.path());

    // and from then on with every change
    motion.setPosition(0.75);
    QCOMPARE(path.size(), 2);
}

QTEST_APPLESS_MAIN(tst_LoadingIndicatorMotion)
#include "tst_loadingindicatormotion.moc"
