// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "buttons/buttonshapemotion.h"
#include "buttons/buttonshapevariant.h"
#include "buttons/buttonsizevariant.h"
#include "buttons/expressiveiconbutton.h"
#include "buttons/iconbuttonwidthvariant.h"
#include "buttons/expressivelabelbutton.h"
#include "motion/easings.h"
#include "shape/shapes.h"

#include <QtQuick/QQuickWindow>

#include <algorithm>
#include <cmath>
#include <cstring>

using Material3::ButtonShape;
using Material3::ButtonShapeMotion;
using Material3::ButtonShapeVariant;
using Material3::ButtonSizeVariant;
using Material3::ExpressiveIconButton;
using Material3::IconButtonWidthVariant;
using Material3::ExpressiveLabelButton;
using Material3::Shapes;

// The shape of a label button of Material 3 Expressive on its way, against the original:
// every number of the two tables below was read from the original's buttons, pressed, released
// and selected by tools/shape_reference (see its README to make them again). The tables
// between the marker lines are its output, unchanged. The buttons of the port are given the
// same events at the same times, by the stepped clock.
class tst_ButtonShapeMotion : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void shapes();
    void interpolation();
    void original_data();
    void original();
    void nothingAtRest_data();
    void nothingAtRest();
    void materialThreeDoesNotMove_data();
    void materialThreeDoesNotMove();
    void outlineAndShadowFollow();
    void anotherShapeVariantMoves();
    void aButtonThatIsMadePressedOrSelectedDoesNotMove();
    void theBoxChangesOnTheWay();
    void iconButton_data();
    void iconButton();
};

namespace {

enum Kind { Filled, Tonal, Text, Outlined, Elevated };
enum Op { Press, Release, Select, Deselect, Wait };

struct Case
{
    const char *name;
    Kind kind;
    int size;
    int shape;
    // -1: no toggle button, 0: one that is not selected, 1: one that is
    int selected;
    // of the container
    double shortestSide;
    // the corner radius at rest
    double radius;
};

struct Step
{
    const char *name;
    Op op;
    int milliseconds;
    // the corner radius the container is drawn with after the step
    double radius;
    // and the one the ink is clipped to
    double ink;
};

const Case caseRows[] = {
        // shape_reference: cases begin
        { "press", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1, 40.0, 20.0 },
        { "release at 100 ms", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1,
          40.0, 20.0 },
        { "press again 50 ms after the release", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, -1, 40.0, 20.0 },
        { "release in the frame of the press", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, -1, 40.0, 20.0 },
        { "press and release after the end", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, -1, 40.0, 20.0 },
        { "xSmall round", Filled, ButtonSizeVariant::XSmall, ButtonShapeVariant::Round, -1, 32.0,
          16.0 },
        { "small round", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1, 40.0,
          20.0 },
        { "medium round", Filled, ButtonSizeVariant::Medium, ButtonShapeVariant::Round, -1, 56.0,
          28.0 },
        { "large round", Filled, ButtonSizeVariant::Large, ButtonShapeVariant::Round, -1, 96.0,
          48.0 },
        { "xLarge round", Filled, ButtonSizeVariant::XLarge, ButtonShapeVariant::Round, -1, 136.0,
          68.0 },
        { "xSmall square", Filled, ButtonSizeVariant::XSmall, ButtonShapeVariant::Square, -1, 32.0,
          12.0 },
        { "small square", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Square, -1, 40.0,
          12.0 },
        { "medium square", Filled, ButtonSizeVariant::Medium, ButtonShapeVariant::Square, -1, 56.0,
          16.0 },
        { "large square", Filled, ButtonSizeVariant::Large, ButtonShapeVariant::Square, -1, 96.0,
          28.0 },
        { "xLarge square", Filled, ButtonSizeVariant::XLarge, ButtonShapeVariant::Square, -1, 136.0,
          28.0 },
        { "select and deselect, round", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Round,
          0, 40.0, 20.0 },
        { "select and deselect, square", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Square, 0, 40.0, 12.0 },
        { "deselect on the way, round", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Round,
          0, 40.0, 20.0 },
        { "press while selected, round", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, 1, 40.0, 12.0 },
        { "press while selected, square", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Square, 1, 40.0, 20.0 },
        { "press on the way to selected, round", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, 0, 40.0, 20.0 },
        { "press on the way to selected, medium square", Filled, ButtonSizeVariant::Medium,
          ButtonShapeVariant::Square, 0, 56.0, 16.0 },
        { "select while pressed, round", Filled, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, 0, 40.0, 20.0 },
        { "tap that selects, round", Filled, ButtonSizeVariant::Small, ButtonShapeVariant::Round, 0,
          40.0, 20.0 },
        { "text button", Text, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1, 40.0,
          20.0 },
        { "outlined button", Outlined, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1,
          40.0, 20.0 },
        { "tonal button", Tonal, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1, 40.0,
          20.0 },
        { "outlined button, selected", Outlined, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, 0, 40.0, 20.0 },
        { "elevated button", Elevated, ButtonSizeVariant::Small, ButtonShapeVariant::Round, -1,
          40.0, 20.0 },
        { "elevated button, selected", Elevated, ButtonSizeVariant::Small,
          ButtonShapeVariant::Round, 0, 40.0, 20.0 },
        // shape_reference: cases end
};

const Step stepRows[] = {
        // shape_reference: steps begin
        { "press", Press, 0, 20.0, 8.0 },
        { "press", Wait, 50, 17.15616750717163, 8.0 },
        { "press", Wait, 50, 10.69303423166275, 8.0 },
        { "press", Wait, 50, 8.485276699066162, 8.0 },
        { "press", Wait, 50, 8.0, 8.0 },
        { "press", Wait, 50, 8.0, 8.0 },
        { "release at 100 ms", Press, 0, 20.0, 8.0 },
        { "release at 100 ms", Wait, 50, 17.15616750717163, 8.0 },
        { "release at 100 ms", Wait, 50, 10.69303423166275, 8.0 },
        { "release at 100 ms", Release, 0, 10.69303423166275, 20.0 },
        { "release at 100 ms", Wait, 50, 12.898655203465985, 20.0 },
        { "release at 100 ms", Wait, 50, 17.911335216079532, 20.0 },
        { "release at 100 ms", Wait, 50, 19.623628864468294, 20.0 },
        { "release at 100 ms", Wait, 50, 20.0, 20.0 },
        { "release at 100 ms", Wait, 50, 20.0, 20.0 },
        { "press again 50 ms after the release", Press, 0, 20.0, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 17.15616750717163, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 10.69303423166275, 8.0 },
        { "press again 50 ms after the release", Release, 0, 10.69303423166275, 20.0 },
        { "press again 50 ms after the release", Wait, 50, 12.898655203465985, 20.0 },
        { "press again 50 ms after the release", Press, 0, 12.898655203465985, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 11.737742300234373, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 9.099353846003895, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 8.198100268916772, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 8.0, 8.0 },
        { "press again 50 ms after the release", Wait, 50, 8.0, 8.0 },
        { "release in the frame of the press", Press, 0, 20.0, 8.0 },
        { "release in the frame of the press", Release, 0, 20.0, 20.0 },
        { "release in the frame of the press", Wait, 50, 20.0, 20.0 },
        { "release in the frame of the press", Wait, 150, 20.0, 20.0 },
        { "press and release after the end", Press, 0, 20.0, 8.0 },
        { "press and release after the end", Wait, 250, 8.0, 8.0 },
        { "press and release after the end", Release, 0, 8.0, 20.0 },
        { "press and release after the end", Wait, 50, 10.84383249282837, 20.0 },
        { "press and release after the end", Wait, 50, 17.30696576833725, 20.0 },
        { "press and release after the end", Wait, 50, 19.514723300933838, 20.0 },
        { "press and release after the end", Wait, 50, 20.0, 20.0 },
        { "press and release after the end", Wait, 50, 20.0, 20.0 },
        { "xSmall round", Press, 0, 16.0, 8.0 },
        { "xSmall round", Wait, 50, 14.104111671447754, 8.0 },
        { "xSmall round", Wait, 100, 8.323517799377441, 8.0 },
        { "xSmall round", Wait, 50, 8.0, 8.0 },
        { "xSmall round", Release, 0, 8.0, 16.0 },
        { "xSmall round", Wait, 50, 9.895888328552246, 16.0 },
        { "xSmall round", Wait, 100, 15.676482200622559, 16.0 },
        { "xSmall round", Wait, 50, 16.0, 16.0 },
        { "small round", Press, 0, 20.0, 8.0 },
        { "small round", Wait, 50, 17.15616750717163, 8.0 },
        { "small round", Wait, 100, 8.485276699066162, 8.0 },
        { "small round", Wait, 50, 8.0, 8.0 },
        { "small round", Release, 0, 8.0, 20.0 },
        { "small round", Wait, 50, 10.84383249282837, 20.0 },
        { "small round", Wait, 100, 19.514723300933838, 20.0 },
        { "small round", Wait, 50, 20.0, 20.0 },
        { "medium round", Press, 0, 28.0, 12.0 },
        { "medium round", Wait, 50, 24.208223342895508, 12.0 },
        { "medium round", Wait, 100, 12.647035598754883, 12.0 },
        { "medium round", Wait, 50, 12.0, 12.0 },
        { "medium round", Release, 0, 12.0, 28.0 },
        { "medium round", Wait, 50, 15.791776657104492, 28.0 },
        { "medium round", Wait, 100, 27.352964401245117, 28.0 },
        { "medium round", Wait, 50, 28.0, 28.0 },
        { "large round", Press, 0, 48.0, 16.0 },
        { "large round", Wait, 50, 40.416446685791016, 16.0 },
        { "large round", Wait, 100, 17.294071197509766, 16.0 },
        { "large round", Wait, 50, 16.0, 16.0 },
        { "large round", Release, 0, 16.0, 48.0 },
        { "large round", Wait, 50, 23.583553314208984, 48.0 },
        { "large round", Wait, 100, 46.705928802490234, 48.0 },
        { "large round", Wait, 50, 48.0, 48.0 },
        { "xLarge round", Press, 0, 68.0, 16.0 },
        { "xLarge round", Wait, 50, 55.6767258644104, 16.0 },
        { "xLarge round", Wait, 100, 18.10286569595337, 16.0 },
        { "xLarge round", Wait, 50, 16.0, 16.0 },
        { "xLarge round", Release, 0, 16.0, 68.0 },
        { "xLarge round", Wait, 50, 28.3232741355896, 68.0 },
        { "xLarge round", Wait, 100, 65.89713430404663, 68.0 },
        { "xLarge round", Wait, 50, 68.0, 68.0 },
        { "xSmall square", Press, 0, 12.0, 8.0 },
        { "xSmall square", Wait, 50, 11.052055835723877, 8.0 },
        { "xSmall square", Wait, 100, 8.16175889968872, 8.0 },
        { "xSmall square", Wait, 50, 8.0, 8.0 },
        { "xSmall square", Release, 0, 8.0, 12.0 },
        { "xSmall square", Wait, 50, 8.947944164276123, 12.0 },
        { "xSmall square", Wait, 100, 11.83824110031128, 12.0 },
        { "xSmall square", Wait, 50, 12.0, 12.0 },
        { "small square", Press, 0, 12.0, 8.0 },
        { "small square", Wait, 50, 11.052055835723877, 8.0 },
        { "small square", Wait, 100, 8.16175889968872, 8.0 },
        { "small square", Wait, 50, 8.0, 8.0 },
        { "small square", Release, 0, 8.0, 12.0 },
        { "small square", Wait, 50, 8.947944164276123, 12.0 },
        { "small square", Wait, 100, 11.83824110031128, 12.0 },
        { "small square", Wait, 50, 12.0, 12.0 },
        { "medium square", Press, 0, 16.0, 12.0 },
        { "medium square", Wait, 50, 15.052055835723877, 12.0 },
        { "medium square", Wait, 100, 12.16175889968872, 12.0 },
        { "medium square", Wait, 50, 12.0, 12.0 },
        { "medium square", Release, 0, 12.0, 16.0 },
        { "medium square", Wait, 50, 12.947944164276123, 16.0 },
        { "medium square", Wait, 100, 15.83824110031128, 16.0 },
        { "medium square", Wait, 50, 16.0, 16.0 },
        { "large square", Press, 0, 28.0, 16.0 },
        { "large square", Wait, 50, 25.15616750717163, 16.0 },
        { "large square", Wait, 100, 16.485276699066162, 16.0 },
        { "large square", Wait, 50, 16.0, 16.0 },
        { "large square", Release, 0, 16.0, 28.0 },
        { "large square", Wait, 50, 18.84383249282837, 28.0 },
        { "large square", Wait, 100, 27.514723300933838, 28.0 },
        { "large square", Wait, 50, 28.0, 28.0 },
        { "xLarge square", Press, 0, 28.0, 16.0 },
        { "xLarge square", Wait, 50, 25.15616750717163, 16.0 },
        { "xLarge square", Wait, 100, 16.485276699066162, 16.0 },
        { "xLarge square", Wait, 50, 16.0, 16.0 },
        { "xLarge square", Release, 0, 16.0, 28.0 },
        { "xLarge square", Wait, 50, 18.84383249282837, 28.0 },
        { "xLarge square", Wait, 100, 27.514723300933838, 28.0 },
        { "xLarge square", Wait, 50, 28.0, 28.0 },
        { "select and deselect, round", Select, 0, 20.0, 12.0 },
        { "select and deselect, round", Wait, 50, 18.104111671447754, 12.0 },
        { "select and deselect, round", Wait, 50, 13.795356154441833, 12.0 },
        { "select and deselect, round", Wait, 50, 12.323517799377441, 12.0 },
        { "select and deselect, round", Wait, 50, 12.0, 12.0 },
        { "select and deselect, round", Wait, 50, 12.0, 12.0 },
        { "select and deselect, round", Deselect, 0, 12.0, 20.0 },
        { "select and deselect, round", Wait, 50, 13.895888328552246, 20.0 },
        { "select and deselect, round", Wait, 50, 18.204643845558167, 20.0 },
        { "select and deselect, round", Wait, 50, 19.67648220062256, 20.0 },
        { "select and deselect, round", Wait, 50, 20.0, 20.0 },
        { "select and deselect, round", Wait, 50, 20.0, 20.0 },
        { "select and deselect, square", Select, 0, 12.0, 20.0 },
        { "select and deselect, square", Wait, 50, 13.895888328552246, 20.0 },
        { "select and deselect, square", Wait, 50, 18.204643845558167, 20.0 },
        { "select and deselect, square", Wait, 50, 19.67648220062256, 20.0 },
        { "select and deselect, square", Wait, 50, 20.0, 20.0 },
        { "select and deselect, square", Wait, 50, 20.0, 20.0 },
        { "select and deselect, square", Deselect, 0, 20.0, 12.0 },
        { "select and deselect, square", Wait, 50, 18.104111671447754, 12.0 },
        { "select and deselect, square", Wait, 50, 13.795356154441833, 12.0 },
        { "select and deselect, square", Wait, 50, 12.323517799377441, 12.0 },
        { "select and deselect, square", Wait, 50, 12.0, 12.0 },
        { "select and deselect, square", Wait, 50, 12.0, 12.0 },
        { "deselect on the way, round", Select, 0, 20.0, 12.0 },
        { "deselect on the way, round", Wait, 50, 18.104111671447754, 12.0 },
        { "deselect on the way, round", Wait, 50, 13.795356154441833, 12.0 },
        { "deselect on the way, round", Deselect, 0, 13.795356154441833, 20.0 },
        { "deselect on the way, round", Wait, 50, 15.26577013564399, 20.0 },
        { "deselect on the way, round", Wait, 50, 18.607556810719686, 20.0 },
        { "deselect on the way, round", Wait, 50, 19.74908590964553, 20.0 },
        { "deselect on the way, round", Wait, 50, 20.0, 20.0 },
        { "deselect on the way, round", Wait, 50, 20.0, 20.0 },
        { "press while selected, round", Press, 0, 12.0, 8.0 },
        { "press while selected, round", Wait, 50, 11.052055835723877, 8.0 },
        { "press while selected, round", Wait, 50, 8.897678077220917, 8.0 },
        { "press while selected, round", Wait, 50, 8.16175889968872, 8.0 },
        { "press while selected, round", Wait, 50, 8.0, 8.0 },
        { "press while selected, round", Wait, 50, 8.0, 8.0 },
        { "press while selected, round", Release, 0, 8.0, 12.0 },
        { "press while selected, round", Wait, 50, 8.947944164276123, 12.0 },
        { "press while selected, round", Wait, 50, 11.102321922779083, 12.0 },
        { "press while selected, round", Wait, 50, 11.83824110031128, 12.0 },
        { "press while selected, round", Wait, 50, 12.0, 12.0 },
        { "press while selected, round", Wait, 50, 12.0, 12.0 },
        { "press while selected, square", Press, 0, 20.0, 8.0 },
        { "press while selected, square", Wait, 50, 17.15616750717163, 8.0 },
        { "press while selected, square", Wait, 50, 10.69303423166275, 8.0 },
        { "press while selected, square", Wait, 50, 8.485276699066162, 8.0 },
        { "press while selected, square", Wait, 50, 8.0, 8.0 },
        { "press while selected, square", Wait, 50, 8.0, 8.0 },
        { "press while selected, square", Release, 0, 8.0, 20.0 },
        { "press while selected, square", Wait, 50, 10.84383249282837, 20.0 },
        { "press while selected, square", Wait, 50, 17.30696576833725, 20.0 },
        { "press while selected, square", Wait, 50, 19.514723300933838, 20.0 },
        { "press while selected, square", Wait, 50, 20.0, 20.0 },
        { "press while selected, square", Wait, 50, 20.0, 20.0 },
        { "press on the way to selected, round", Select, 0, 20.0, 12.0 },
        { "press on the way to selected, round", Wait, 50, 18.104111671447754, 12.0 },
        { "press on the way to selected, round", Wait, 50, 13.795356154441833, 12.0 },
        { "press on the way to selected, round", Press, 0, 13.795356154441833, 8.0 },
        { "press on the way to selected, round", Wait, 50, 13.369881807091744, 8.0 },
        { "press on the way to selected, round", Wait, 50, 12.402912965161521, 8.0 },
        { "press on the way to selected, round", Wait, 50, 12.072603709022971, 8.0 },
        { "press on the way to selected, round", Wait, 50, 8.0, 8.0 },
        { "press on the way to selected, round", Wait, 50, 8.0, 8.0 },
        { "press on the way to selected, round", Release, 0, 8.0, 12.0 },
        { "press on the way to selected, round", Wait, 50, 8.947944164276123, 12.0 },
        { "press on the way to selected, round", Wait, 50, 11.102321922779083, 12.0 },
        { "press on the way to selected, round", Wait, 50, 11.83824110031128, 12.0 },
        { "press on the way to selected, round", Wait, 50, 12.0, 12.0 },
        { "press on the way to selected, round", Wait, 50, 12.0, 12.0 },
        { "press on the way to selected, medium square", Select, 0, 16.0, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 18.84383249282837, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 25.30696576833725, 28.0 },
        { "press on the way to selected, medium square", Press, 0, 25.30696576833725, 12.0 },
        { "press on the way to selected, medium square", Wait, 50, 23.101344796534015, 12.0 },
        { "press on the way to selected, medium square", Wait, 50, 18.088664783920468, 12.0 },
        { "press on the way to selected, medium square", Wait, 50, 16.376371135531706, 12.0 },
        { "press on the way to selected, medium square", Wait, 50, 12.0, 12.0 },
        { "press on the way to selected, medium square", Wait, 50, 12.0, 12.0 },
        { "press on the way to selected, medium square", Release, 0, 12.0, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 15.791776657104492, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 24.409287691116333, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 27.352964401245117, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 28.0, 28.0 },
        { "press on the way to selected, medium square", Wait, 50, 28.0, 28.0 },
        { "select while pressed, round", Press, 0, 20.0, 8.0 },
        { "select while pressed, round", Wait, 100, 10.69303423166275, 8.0 },
        { "select while pressed, round", Select, 0, 10.69303423166275, 8.0 },
        { "select while pressed, round", Wait, 100, 8.0, 8.0 },
        { "select while pressed, round", Wait, 100, 8.0, 8.0 },
        { "select while pressed, round", Release, 0, 8.0, 12.0 },
        { "select while pressed, round", Wait, 50, 8.947944164276123, 12.0 },
        { "select while pressed, round", Wait, 50, 11.102321922779083, 12.0 },
        { "select while pressed, round", Wait, 50, 11.83824110031128, 12.0 },
        { "select while pressed, round", Wait, 50, 12.0, 12.0 },
        { "select while pressed, round", Wait, 50, 12.0, 12.0 },
        { "tap that selects, round", Press, 0, 20.0, 8.0 },
        { "tap that selects, round", Wait, 50, 17.15616750717163, 8.0 },
        { "tap that selects, round", Wait, 50, 10.69303423166275, 8.0 },
        { "tap that selects, round", Release, 0, 10.69303423166275, 20.0 },
        { "tap that selects, round", Select, 0, 10.69303423166275, 12.0 },
        { "tap that selects, round", Wait, 50, 10.054822710637616, 12.0 },
        { "tap that selects, round", Wait, 50, 8.604369447742283, 12.0 },
        { "tap that selects, round", Wait, 50, 8.108905563534456, 12.0 },
        { "tap that selects, round", Wait, 50, 12.0, 12.0 },
        { "tap that selects, round", Wait, 50, 12.0, 12.0 },
        { "text button", Press, 0, 20.0, 8.0 },
        { "text button", Wait, 50, 17.15616750717163, 8.0 },
        { "text button", Wait, 50, 10.69303423166275, 8.0 },
        { "text button", Release, 0, 10.69303423166275, 20.0 },
        { "text button", Wait, 50, 12.898655203465985, 20.0 },
        { "text button", Wait, 50, 17.911335216079532, 20.0 },
        { "text button", Wait, 50, 19.623628864468294, 20.0 },
        { "text button", Wait, 50, 20.0, 20.0 },
        { "text button", Wait, 50, 20.0, 20.0 },
        { "outlined button", Press, 0, 20.0, 8.0 },
        { "outlined button", Wait, 50, 17.15616750717163, 8.0 },
        { "outlined button", Wait, 50, 10.69303423166275, 8.0 },
        { "outlined button", Release, 0, 10.69303423166275, 20.0 },
        { "outlined button", Wait, 50, 12.898655203465985, 20.0 },
        { "outlined button", Wait, 50, 17.911335216079532, 20.0 },
        { "outlined button", Wait, 50, 19.623628864468294, 20.0 },
        { "outlined button", Wait, 50, 20.0, 20.0 },
        { "outlined button", Wait, 50, 20.0, 20.0 },
        { "tonal button", Press, 0, 20.0, 8.0 },
        { "tonal button", Wait, 50, 17.15616750717163, 8.0 },
        { "tonal button", Wait, 50, 10.69303423166275, 8.0 },
        { "tonal button", Release, 0, 10.69303423166275, 20.0 },
        { "tonal button", Wait, 50, 12.898655203465985, 20.0 },
        { "tonal button", Wait, 50, 17.911335216079532, 20.0 },
        { "tonal button", Wait, 50, 19.623628864468294, 20.0 },
        { "tonal button", Wait, 50, 20.0, 20.0 },
        { "tonal button", Wait, 50, 20.0, 20.0 },
        { "outlined button, selected", Select, 0, 20.0, 12.0 },
        { "outlined button, selected", Wait, 50, 18.104111671447754, 12.0 },
        { "outlined button, selected", Wait, 50, 13.795356154441833, 12.0 },
        { "outlined button, selected", Wait, 50, 12.323517799377441, 12.0 },
        { "outlined button, selected", Wait, 50, 12.0, 12.0 },
        { "outlined button, selected", Wait, 50, 12.0, 12.0 },
        { "outlined button, selected", Press, 0, 12.0, 8.0 },
        { "outlined button, selected", Wait, 50, 11.052055835723877, 8.0 },
        { "outlined button, selected", Wait, 50, 8.897678077220917, 8.0 },
        { "outlined button, selected", Wait, 50, 8.16175889968872, 8.0 },
        { "outlined button, selected", Wait, 50, 8.0, 8.0 },
        { "outlined button, selected", Wait, 50, 8.0, 8.0 },
        { "elevated button", Press, 0, 20.0, 8.0 },
        { "elevated button", Wait, 50, 17.15616750717163, 8.0 },
        { "elevated button", Wait, 50, 10.69303423166275, 8.0 },
        { "elevated button", Release, 0, 10.69303423166275, 20.0 },
        { "elevated button", Wait, 50, 12.898655203465985, 20.0 },
        { "elevated button", Wait, 50, 17.911335216079532, 20.0 },
        { "elevated button", Wait, 50, 19.623628864468294, 20.0 },
        { "elevated button", Wait, 50, 20.0, 20.0 },
        { "elevated button", Wait, 50, 20.0, 20.0 },
        { "elevated button, selected", Select, 0, 20.0, 12.0 },
        { "elevated button, selected", Wait, 50, 18.104111671447754, 12.0 },
        { "elevated button, selected", Wait, 50, 13.795356154441833, 12.0 },
        { "elevated button, selected", Wait, 50, 12.323517799377441, 12.0 },
        { "elevated button, selected", Wait, 50, 12.0, 12.0 },
        { "elevated button, selected", Wait, 50, 12.0, 12.0 },
        { "elevated button, selected", Press, 0, 12.0, 8.0 },
        { "elevated button, selected", Wait, 50, 11.052055835723877, 8.0 },
        { "elevated button, selected", Wait, 50, 8.897678077220917, 8.0 },
        { "elevated button, selected", Wait, 50, 8.16175889968872, 8.0 },
        { "elevated button, selected", Wait, 50, 8.0, 8.0 },
        { "elevated button, selected", Wait, 50, 8.0, 8.0 },
        // shape_reference: steps end
};

// The one place where the port leaves the tables on purpose (docs/decisions/0034): a way that
// begins between a stadium and a rounded rectangle and goes to a rounded rectangle of another
// radius. The original keeps the radius it began with until 199 ms and then steps to the new
// one; here the corner goes straight from what is drawn at the turn to the new one. The tables
// stay the original's, and only these cases, from the named event on, are compared with that.
struct SmoothWay
{
    const char *name;
    Op turn;
};

const SmoothWay smoothWays[] = {
    { "press on the way to selected, round", Press },
    { "press on the way to selected, medium square", Press },
    { "tap that selects, round", Select },
};

// What the container is drawn with after each step of a case: the original's number, or on a
// smooth way the port's own
class Expected
{
public:
    double after(const Step &step)
    {
        const auto turns = [&step](const SmoothWay &way) {
            return std::strcmp(way.name, step.name) == 0 && way.turn == step.op;
        };
        if (step.op != Wait) {
            m_onWay = std::any_of(std::begin(smoothWays), std::end(smoothWays), turns);
            m_begin = step.radius;
            // the ink has the shape the container goes to
            m_end = step.ink;
            m_elapsed = 0;
        }
        m_elapsed += step.milliseconds;
        if (!m_onWay || m_elapsed == 0 || m_elapsed >= 200)
            return step.radius;
        return m_begin
                + (m_end - m_begin) * Material3::Easings::legacy.transform(m_elapsed / 200.0);
    }

private:
    bool m_onWay = false;
    double m_begin = 0;
    double m_end = 0;
    int m_elapsed = 0;
};

const char *typeOf(Kind kind)
{
    switch (kind) {
    case Filled:
        return "FilledButton { ";
    case Tonal:
        return "FilledButton { tonal: true; ";
    case Text:
        return "TextButton { ";
    case Elevated:
        return "ElevatedButton { ";
    case Outlined:
        break;
    }
    return "OutlinedButton { ";
}

QByteArray scene(const QByteArray &button, bool expressive = true)
{
    return QByteArray("Item { width: 400; height: 240; Theme.platform: Theme.IOS\n")
            + (expressive ? "Theme.styleVariant: Theme.Material3Expressive\n" : "") + button
            + " objectName: \"button\"; x: 30; y: 30; text: \"Label\" } }";
}

QByteArray scene(const Case &row)
{
    QByteArray button = typeOf(row.kind);
    button += "sizeVariant: " + QByteArray::number(row.size) + "; shapeVariant: "
            + QByteArray::number(row.shape) + ";";
    if (row.selected >= 0)
        button += " checkable: true; checked: " + QByteArray(row.selected ? "true;" : "false;");
    return scene(button);
}

QQuickItem *containerOf(const QQuickItem *button)
{
    return button->property("background").value<QQuickItem *>();
}

QObject *partOf(const QQuickItem *button, const char *name)
{
    return containerOf(button)->property(name).value<QObject *>();
}

// The corner radius an item is drawn with: none beyond half of its shorter side
double drawnRadius(const QQuickItem *item, const QQuickItem *container)
{
    return std::min(item->property("topLeftRadius").toDouble(),
                    std::min(container->width(), container->height()) / 2);
}

// The first of the two state layers of a container's ink
QQuickItem *inkLayerOf(const QQuickItem *button)
{
    const auto *ink = qobject_cast<QQuickItem *>(partOf(button, "ink"));
    return ink ? ink->childItems().value(0) : nullptr;
}

bool near(double value, double expected, const char *what)
{
    if (std::abs(value - expected) <= 1e-9)
        return true;
    qWarning().noquote() << what << QString::number(value, 'g', 17) << "instead of"
                         << QString::number(expected, 'g', 17);
    return false;
}

} // namespace

void tst_ButtonShapeMotion::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene first("Item { width: 100; height: 100 }");
    QVERIFY(first.isValid());
    QTest::qWait(50);
}

// ButtonStyle.shape of the Expressive defaults for a state, the same in all five files
// (generated/text_button_defaults_m3e.g.dart:167-215,
// generated/elevated_button_defaults_m3e.g.dart:247-322,
// generated/filled_button_defaults_m3e.g.dart:247-323): pressed first, then selected, then rest
void tst_ButtonShapeMotion::shapes()
{
    const int sizes[] = { ButtonSizeVariant::XSmall, ButtonSizeVariant::Small,
                          ButtonSizeVariant::Medium, ButtonSizeVariant::Large,
                          ButtonSizeVariant::XLarge };
    const double pressed[] = { 8, 8, 12, 16, 16 };
    const double square[] = { 12, 12, 16, 28, 28 };
    for (int i = 0; i < 5; ++i) {
        const int size = sizes[i];
        for (const int shape : { ButtonShapeVariant::Round, ButtonShapeVariant::Square }) {
            const bool round = shape == ButtonShapeVariant::Round;
            QCOMPARE(ExpressiveLabelButton::shape(shape, size, false, false),
                     round ? Shapes::full : square[i]);
            QCOMPARE(ExpressiveLabelButton::shape(shape, size, false, true),
                     round ? square[i] : Shapes::full);
            QCOMPARE(ExpressiveLabelButton::shape(shape, size, true, false), pressed[i]);
            QCOMPARE(ExpressiveLabelButton::shape(shape, size, true, true), pressed[i]);
        }
    }
    QCOMPARE(int(ButtonSizeVariant::XSmall), 0);
    QCOMPARE(int(ButtonSizeVariant::XLarge), 4);
    QCOMPARE(int(ButtonShapeVariant::Round), 0);
    QCOMPARE(int(ButtonShapeVariant::Square), 1);
}

// ShapeBorder.lerp for a stadium, a rounded rectangle and what lies between them (flutter:
// painting/borders.dart:514-521, painting/stadium_border.dart:36-78, 322-372,
// painting/rounded_rectangle_border.dart:52-87), and the corner it is drawn with
// (painting/stadium_border.dart:374-380)
void tst_ButtonShapeMotion::interpolation()
{
    const ButtonShape stadium = ButtonShape::fromRadius(Shapes::full);
    const ButtonShape eight = ButtonShape::fromRadius(8);
    const ButtonShape twelve = ButtonShape::fromRadius(12);
    QCOMPARE(stadium.kind, ButtonShape::Stadium);
    QCOMPARE(eight.kind, ButtonShape::RoundedRectangle);
    QCOMPARE(eight.radius, 8.0);
    QCOMPARE(stadium.radiusIn(40), 20.0);
    QCOMPARE(stadium.radiusIn(56), 28.0);
    QCOMPARE(eight.radiusIn(40), 8.0);

    // a stadium to a rounded rectangle: the rectangle's radius, straight by t
    const ButtonShape toEight = ButtonShape::lerp(stadium, eight, 0.25);
    QCOMPARE(toEight.kind, ButtonShape::Between);
    QCOMPARE(toEight.radius, 8.0);
    QCOMPARE(toEight.rectilinearity, 0.25);
    QCOMPARE(toEight.radiusIn(40), 17.0);
    // it follows the box
    QCOMPARE(toEight.radiusIn(56), 23.0);
    // and back
    const ButtonShape fromEight = ButtonShape::lerp(eight, stadium, 0.25);
    QCOMPARE(fromEight.kind, ButtonShape::Between);
    QCOMPARE(fromEight.rectilinearity, 0.75);
    QCOMPARE(fromEight.radiusIn(40), 11.0);
    // two rounded rectangles: their radii
    const ButtonShape rectangles = ButtonShape::lerp(twelve, eight, 0.25);
    QCOMPARE(rectangles.kind, ButtonShape::RoundedRectangle);
    QCOMPARE(rectangles.radius, 11.0);
    // from between to the stadium: what is left of the rectangle goes
    const ButtonShape back = ButtonShape::lerp(toEight, stadium, 0.5);
    QCOMPARE(back.kind, ButtonShape::Between);
    QCOMPARE(back.radius, 8.0);
    QCOMPARE(back.rectilinearity, 0.125);
    // from between to the rounded rectangle it was on the way to: its radius stays, the rest
    // of the stadium goes
    const ButtonShape on = ButtonShape::lerp(toEight, eight, 0.5);
    QCOMPARE(on.kind, ButtonShape::Between);
    QCOMPARE(on.radius, 8.0);
    QCOMPARE(on.rectilinearity, 0.625);
    // from between to one of another radius: the rest of the stadium goes in the same way, but
    // the radius does not stay at 8 until the last moment, as the original's does (SB:357-362):
    // the corner that is drawn is in every box on the straight line between the two ends
    // (docs/decisions/0034)
    for (const double t : { 0.001, 0.25, 0.5, 0.75, 0.999 }) {
        const ButtonShape other = ButtonShape::lerp(toEight, twelve, t);
        QCOMPARE(other.kind, ButtonShape::Between);
        QCOMPARE(other.rectilinearity, 0.25 + 0.75 * t);
        for (const double side : { 40.0, 56.0, 136.0 }) {
            const double begin = toEight.radiusIn(side);
            QCOMPARE(other.radiusIn(side), begin + (12.0 - begin) * t);
        }
    }
    // the same shape stays
    QCOMPARE(ButtonShape::lerp(stadium, stadium, 0.3).kind, ButtonShape::Stadium);

    // the ends are themselves, and the way is 200 ms along fastOutSlowIn, which is at 0.7756
    // after half of it (constants.dart:39, material.dart:544, flutter: animation/tween.dart:362-368)
    QCOMPARE(ButtonShapeMotion::shapeAt(toEight, twelve, 0.0), toEight);
    QCOMPARE(ButtonShapeMotion::shapeAt(toEight, twelve, 200.0), twelve);
    QCOMPARE(ButtonShapeMotion::shapeAt(toEight, twelve, 250.0), twelve);
    const ButtonShape half = ButtonShapeMotion::shapeAt(stadium, eight, 100.0);
    QVERIFY(std::abs(half.rectilinearity - 0.7756) < 0.0001);
}

void tst_ButtonShapeMotion::original_data()
{
    QTest::addColumn<int>("index");
    int index = 0;
    for (const Case &row : caseRows)
        QTest::newRow(row.name) << index++;
    QVERIFY(index > 0);
}

void tst_ButtonShapeMotion::original()
{
    QFETCH(int, index);
    const Case &row = caseRows[index];
    SteppedScene stage(scene(row));
    QVERIFY(stage.isValid());
    QQuickWindow *window = stage.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    auto *button = stage.find(QStringLiteral("button"));
    QQuickItem *container = containerOf(button);
    const QPoint at = button->mapToScene({ button->width() / 2, button->height() / 2 }).toPoint();
    QTest::mouseMove(window, QPoint(2, 2));
    stage.step(0);

    QCOMPARE(std::min(container->width(), container->height()), row.shortestSide);
    QVERIFY(near(drawnRadius(container, container), row.radius, "at rest"));
    QVERIFY(!partOf(button, "shapeMotion"));

    int count = 0;
    Expected expected;
    for (const Step &step : stepRows) {
        if (std::strcmp(step.name, row.name) != 0)
            continue;
        ++count;
        switch (step.op) {
        case Press:
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            break;
        case Release: {
            // the template selects a checkable button with the release; the original's
            // button is selected by its app, which the steps Select and Deselect are
            const bool checked = button->property("checked").toBool();
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
            button->setProperty("checked", checked);
            break;
        }
        case Select:
            button->setProperty("checked", true);
            break;
        case Deselect:
            button->setProperty("checked", false);
            break;
        case Wait:
            break;
        }
        stage.step(0);
        if (step.milliseconds > 0)
            stage.step(step.milliseconds);
        SKIP_IF_ACTIVATION_LOST(stage);
        const QByteArray what = QByteArray::number(count) + " " + QByteArray(step.name);
        QVERIFY2(near(drawnRadius(container, container), expected.after(step), what.constData()),
                 what.constData());
        // the ink is made with the first press; it has the shape the button is going to
        if (const QQuickItem *layer = inkLayerOf(button))
            QVERIFY2(near(drawnRadius(layer, container), step.ink, what.constData()),
                     what.constData());
        else
            QVERIFY(step.op != Press);
    }
    QVERIFY(count > 0);
    // at rest again, a stadium is the radius that means one
    stage.step(300);
    const bool pressed = button->property("down").toBool();
    const bool selected = button->property("checkable").toBool()
            && button->property("checked").toBool();
    QCOMPARE(container->property("radius").toDouble(),
             ExpressiveLabelButton::shape(row.shape, row.size, pressed, selected));
}

void tst_ButtonShapeMotion::nothingAtRest_data()
{
    QTest::addColumn<QByteArray>("button");
    QTest::addColumn<bool>("expressive");
    for (const bool expressive : { false, true }) {
        const char *level = expressive ? "Expressive" : "Material 3";
        QTest::addRow("TextButton, %s", level) << QByteArray("TextButton {") << expressive;
        QTest::addRow("FilledButton, %s", level) << QByteArray("FilledButton {") << expressive;
        QTest::addRow("FilledButton, square, %s", level)
                << QByteArray("FilledButton { shapeVariant: ButtonShapeVariant.Square;")
                << expressive;
        QTest::addRow("FilledButton, selected, %s", level)
                << QByteArray("FilledButton { checkable: true; checked: true;") << expressive;
        QTest::addRow("OutlinedButton, %s", level) << QByteArray("OutlinedButton {") << expressive;
        QTest::addRow("ElevatedButton, %s", level) << QByteArray("ElevatedButton {") << expressive;
    }
}

// What moves the shape is made with the first change of the shape, and stays
void tst_ButtonShapeMotion::nothingAtRest()
{
    QFETCH(QByteArray, button);
    QFETCH(bool, expressive);
    SteppedScene stage(scene(button, expressive));
    QVERIFY(stage.isValid());
    QQuickWindow *window = stage.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    auto *item = stage.find(QStringLiteral("button"));
    stage.step(300);
    QVERIFY(!partOf(item, "shapeMotion"));
    QVERIFY(!partOf(item, "ink"));

    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    stage.step(0);
    stage.step(300);
    SKIP_IF_ACTIVATION_LOST(stage);
    QCOMPARE(partOf(item, "shapeMotion") != nullptr, expressive);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    stage.step(0);
    stage.step(300);
    QCOMPARE(partOf(item, "shapeMotion") != nullptr, expressive);
}

void tst_ButtonShapeMotion::materialThreeDoesNotMove_data()
{
    QTest::addColumn<QByteArray>("button");
    QTest::newRow("TextButton") << QByteArray("TextButton {");
    QTest::newRow("FilledButton") << QByteArray("FilledButton { checkable: true;");
    QTest::newRow("FilledButton, variants")
            << QByteArray("FilledButton { sizeVariant: ButtonSizeVariant.Large;"
                          " shapeVariant: ButtonShapeVariant.Square;");
    QTest::newRow("OutlinedButton") << QByteArray("OutlinedButton { checkable: true;");
    QTest::newRow("ElevatedButton") << QByteArray("ElevatedButton { checkable: true;");
}

// With Theme.Material3 a button is a stadium in every state, pressed and selected too
void tst_ButtonShapeMotion::materialThreeDoesNotMove()
{
    QFETCH(QByteArray, button);
    SteppedScene stage(scene(button, false));
    QVERIFY(stage.isValid());
    QQuickWindow *window = stage.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    auto *item = stage.find(QStringLiteral("button"));
    const QQuickItem *container = containerOf(item);
    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QCOMPARE(container->height(), 40.0);
    QCOMPARE(container->property("radius").toDouble(), Shapes::full);
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    stage.step(0);
    for (int time = 0; time < 250; time += 50) {
        QCOMPARE(container->property("radius").toDouble(), Shapes::full);
        stage.step(50);
    }
    SKIP_IF_ACTIVATION_LOST(stage);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    stage.step(0);
    for (int time = 0; time < 250; time += 50) {
        QCOMPARE(container->property("radius").toDouble(), Shapes::full);
        stage.step(50);
    }
    QCOMPARE(drawnRadius(inkLayerOf(item), container), 20.0);
    QVERIFY(!partOf(item, "shapeMotion"));
}

// The outline and the shadow have the shape on its way, as the source paints the border and
// casts the shadow of the animated shape (material.dart:904, 915-926); the ink has the shape
// the button is going to (button_style_button.dart:596)
void tst_ButtonShapeMotion::outlineAndShadowFollow()
{
    SteppedScene stage(scene("OutlinedButton { sizeVariant: ButtonSizeVariant.XLarge;"));
    QVERIFY(stage.isValid());
    QQuickWindow *window = stage.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    auto *item = stage.find(QStringLiteral("button"));
    const QQuickItem *container = containerOf(item);
    const auto *outline = qobject_cast<QQuickItem *>(partOf(item, "outline"));
    QVERIFY(outline);
    // side: 3 wide for the largest size (generated/outlined_button_defaults_m3e.g.dart:204-210)
    QCOMPARE(outline->property("strokeWidth").toDouble(), 3.0);
    QCOMPARE(drawnRadius(outline, container), 68.0);

    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    stage.step(0);
    stage.step(100);
    SKIP_IF_ACTIVATION_LOST(stage);
    // 68 + (16 - 68) * 0.7756
    const double shown = drawnRadius(container, container);
    QVERIFY(std::abs(shown - 27.67) < 0.01);
    QCOMPARE(drawnRadius(outline, container), shown);
    QCOMPARE(outline->property("bottomRightRadius").toDouble(),
             container->property("bottomRightRadius").toDouble());
    QCOMPARE(drawnRadius(inkLayerOf(item), container), 16.0);
    stage.step(100);
    QCOMPARE(drawnRadius(outline, container), 16.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    stage.step(0);
    stage.step(300);
    QCOMPARE(outline->property("topLeftRadius").toDouble(), Shapes::full);
}

// The source's Material moves to every other shape it is given, whatever gave it: another
// shape variant is the way from the stadium to a rounded rectangle of 12, as a selection is
// (the case "select and deselect, round")
void tst_ButtonShapeMotion::anotherShapeVariantMoves()
{
    SteppedScene stage(scene("FilledButton {"));
    QVERIFY(stage.isValid());
    auto *item = stage.find(QStringLiteral("button"));
    const QQuickItem *container = containerOf(item);
    stage.step(100);
    item->setProperty("shapeVariant", int(ButtonShapeVariant::Square));
    stage.step(0);
    QCOMPARE(drawnRadius(container, container), 20.0);
    stage.step(50);
    QVERIFY(near(drawnRadius(container, container), 18.104111671447754, "after 50 ms"));
    stage.step(150);
    QCOMPARE(container->property("radius").toDouble(), 12.0);
}

// The shape a button is made with is there at once
void tst_ButtonShapeMotion::aButtonThatIsMadePressedOrSelectedDoesNotMove()
{
    SteppedScene stage(scene("FilledButton { checkable: true; checked: true;"
                             " sizeVariant: ButtonSizeVariant.Medium;"));
    QVERIFY(stage.isValid());
    auto *item = stage.find(QStringLiteral("button"));
    const QQuickItem *container = containerOf(item);
    QCOMPARE(container->property("radius").toDouble(), 16.0);
    stage.step(50);
    QCOMPARE(container->property("radius").toDouble(), 16.0);
    QVERIFY(!partOf(item, "shapeMotion"));
}

// What lies between a stadium and a rounded rectangle is drawn for the box as it is at the
// moment (flutter: painting/stadium_border.dart:374-380): a container that is given another
// height on the way has the corner of that height, and the way goes on
void tst_ButtonShapeMotion::theBoxChangesOnTheWay()
{
    SteppedScene stage(scene("FilledButton { sizeVariant: ButtonSizeVariant.XLarge;"));
    QVERIFY(stage.isValid());
    QQuickWindow *window = stage.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    auto *item = stage.find(QStringLiteral("button"));
    const QQuickItem *container = containerOf(item);
    const QPoint at = item->mapToScene({ item->width() / 2, 40 }).toPoint();
    QCOMPARE(container->height(), 136.0);
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    stage.step(0);
    stage.step(100);
    SKIP_IF_ACTIVATION_LOST(stage);
    const ButtonShape stadium = ButtonShape::fromRadius(Shapes::full);
    const ButtonShape pressed = ButtonShape::fromRadius(16);
    const ButtonShape half = ButtonShapeMotion::shapeAt(stadium, pressed, 100.0);
    QVERIFY(near(drawnRadius(container, container), half.radiusIn(136), "136 high"));
    // a button that is given a size has a container of that size
    item->setHeight(96);
    stage.step(0);
    QCOMPARE(container->height(), 96.0);
    QVERIFY(near(drawnRadius(container, container), half.radiusIn(96), "96 high"));
    QVERIFY(half.radiusIn(96) < half.radiusIn(136) - 4);
    stage.step(50);
    QVERIFY(near(drawnRadius(container, container),
                 ButtonShapeMotion::shapeAt(stadium, pressed, 150.0).radiusIn(96), "at 150 ms"));
    stage.step(50);
    QCOMPARE(container->property("radius").toDouble(), 16.0);
    item->setHeight(60);
    stage.step(0);
    QCOMPARE(container->property("radius").toDouble(), 16.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    stage.step(0);
    stage.step(300);
    QCOMPARE(container->property("radius").toDouble(), Shapes::full);
}

// An IconButton of Material 3 Expressive moves as the label buttons do: the source builds
// both on the Material of its ButtonStyleButton (button_style_button.dart:628-641), whose
// way from one shape to the next follows from the two shapes and the shorter side of the
// box alone, and the shapes of the icon button's states are those of the label buttons
// (expressiveiconbutton.h). So every case of the tables above, read from the original's
// label buttons, holds for the icon button of the same size in its standard width, which is
// as wide as it is high: the filled kind for the filled button's cases, the tonal, the
// standard and the outlined kind for those of the tonal, the text and the outlined button.
//
// The other widths: a wide button is as high as the standard one and wider, so its shorter
// side and its case are the same. A narrow one is less wide than high, and its shorter side
// is its width: the narrow small button, 32 by 40 with the pressed corner of 8 and the square
// one of 12, is the case of the extra small label button, 32 high with the same two corners.
// The other narrow buttons have widths the tables have no case for.
void tst_ButtonShapeMotion::iconButton_data()
{
    QTest::addColumn<int>("index");
    QTest::addColumn<int>("size");
    QTest::addColumn<int>("width");
    int index = 0;
    for (const Case &row : caseRows) {
        // no kind of the icon button has an elevation
        if (row.kind == Elevated) {
            ++index;
            continue;
        }
        QTest::addRow("%s", row.name) << index << row.size
                                      << int(IconButtonWidthVariant::Standard);
        QTest::addRow("%s, wide", row.name) << index << row.size
                                            << int(IconButtonWidthVariant::Wide);
        if (row.size == ButtonSizeVariant::XSmall) {
            QTest::addRow("%s, as the narrow small button", row.name)
                    << index << int(ButtonSizeVariant::Small)
                    << int(IconButtonWidthVariant::Narrow);
        }
        ++index;
    }
}

void tst_ButtonShapeMotion::iconButton()
{
    QFETCH(int, index);
    QFETCH(int, size);
    QFETCH(int, width);
    const Case &row = caseRows[index];
    const char *variant = row.kind == Filled ? "Filled"
            : row.kind == Tonal ? "FilledTonal"
            : row.kind == Text ? "Standard" : "Outlined";
    // the text button's cases have no toggle button; the standard icon button could be one
    QByteArray button = QByteArray("IconButton { variant: IconButton.") + variant
            + "; icon.name: \"add\"; sizeVariant: " + QByteArray::number(size)
            + "; iconButtonWidth: " + QByteArray::number(width)
            + "; shapeVariant: " + QByteArray::number(row.shape) + ";";
    if (row.selected >= 0)
        button += " checkable: true; checked: " + QByteArray(row.selected ? "true;" : "false;");
    SteppedScene stage(scene(button));
    QVERIFY(stage.isValid());
    QQuickWindow *window = stage.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    auto *item = stage.find(QStringLiteral("button"));
    QQuickItem *container = containerOf(item);
    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QTest::mouseMove(window, QPoint(2, 2));
    stage.step(0);

    QCOMPARE(container->width(), ExpressiveIconButton::minimumWidth(size, width));
    QCOMPARE(container->height(), ExpressiveIconButton::minimumHeight(size));
    QCOMPARE(std::min(container->width(), container->height()), row.shortestSide);
    if (width == IconButtonWidthVariant::Narrow)
        QCOMPARE(container->width(), row.shortestSide);
    else
        QCOMPARE(container->height(), row.shortestSide);
    QVERIFY(near(drawnRadius(container, container), row.radius, "at rest"));
    QVERIFY(!partOf(item, "shapeMotion"));

    int count = 0;
    Expected expected;
    for (const Step &step : stepRows) {
        if (std::strcmp(step.name, row.name) != 0)
            continue;
        ++count;
        switch (step.op) {
        case Press:
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            break;
        case Release: {
            // (see original())
            const bool checked = item->property("checked").toBool();
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
            item->setProperty("checked", checked);
            break;
        }
        case Select:
            item->setProperty("checked", true);
            break;
        case Deselect:
            item->setProperty("checked", false);
            break;
        case Wait:
            break;
        }
        stage.step(0);
        if (step.milliseconds > 0)
            stage.step(step.milliseconds);
        SKIP_IF_ACTIVATION_LOST(stage);
        const QByteArray what = QByteArray::number(count) + " " + QByteArray(step.name);
        QVERIFY2(near(drawnRadius(container, container), expected.after(step), what.constData()),
                 what.constData());
        if (const QQuickItem *layer = inkLayerOf(item))
            QVERIFY2(near(drawnRadius(layer, container), step.ink, what.constData()),
                     what.constData());
        else
            QVERIFY(step.op != Press);
    }
    QVERIFY(count > 0);
    stage.step(300);
    const bool pressed = item->property("down").toBool();
    const bool selected = item->property("checkable").toBool()
            && item->property("checked").toBool();
    QCOMPARE(container->property("radius").toDouble(),
             ExpressiveIconButton::shape(row.shape, size, pressed, selected));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ButtonShapeMotion>(argc, argv);
}

#include "tst_buttonshapemotion.moc"
