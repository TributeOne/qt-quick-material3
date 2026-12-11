// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, the Flutter framework and Skia, see
// outlinecoverage.h.
// Copyright 2013 and 2014 The Flutter Authors. Copyright 2006 and 2008 The Android Open
// Source Project (Skia). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// The fragment shader of Outline: the stroke of a rounded rectangle in one color, covered
// as outlineCoverage() in outlinecoverage.cpp covers a device pixel. It is that function,
// line by line, in single precision; the comments and the references to the source are
// there. Lengths are in device pixels, in the frame of the outlined item (its top left
// corner is the origin). The effect is larger than the item by a margin, so that a pixel
// the item's edge cuts through gets a fragment.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // the color of the stroke, premultiplied
    vec4 strokeColor;
    // the size of the effect, in device pixels
    vec2 effectSize;
    // where the item's top left corner lies in the effect, in device pixels
    vec2 itemOrigin;
    // the item's box, in device pixels
    vec2 boxSize;
    // the outer corner radii: top left, top right, bottom left, bottom right
    vec4 cornerRadii;
    // the width of the stroke, the start and the end of the gap in the top edge
    vec4 strokeAndGap;
};

const float pi = 3.14159265358979;
const float onePieceLimit = 4.1213203;
const float twoPiecesLimit = 76.694;
const float fourPiecesLimit = 1122.03;
const float quarterSplitAngle = 0.37695902; // 21.598160983692445 degrees
const float quarterSplitCos = 0.92978830;
const float quarterSplitSin = 0.36809471;
const float halfSqrt2 = 0.70710678;

float halfPlaneCoverage(float distance, vec2 normal)
{
    float a = max(abs(normal.x), abs(normal.y));
    float b = min(abs(normal.x), abs(normal.y));
    float halfWidth = (a + b) / 2.0;
    if (distance >= halfWidth)
        return 0.0;
    if (distance <= -halfWidth)
        return 1.0;
    if (abs(distance) <= (a - b) / 2.0)
        return 0.5 - distance / a;
    float rest = halfWidth - abs(distance);
    float corner = rest * rest / (2.0 * a * b);
    return distance > 0.0 ? corner : 1.0 - corner;
}

float snapToQuarter(float y)
{
    return floor(y * 4.0 + 0.5) / 4.0;
}

int cornerPieces(float radius)
{
    if (radius <= onePieceLimit)
        return 1;
    if (radius <= twoPiecesLimit)
        return 2;
    if (radius <= fourPiecesLimit)
        return 4;
    return 0;
}

// the state of a corner piece, for the helpers below
vec2 q0;
vec2 q1;
vec2 q2;
bool down;
int count;
float lastY;

vec2 curve(int step)
{
    float t = down ? float(step) / float(count) : 1.0 - float(step) / float(count);
    float s = 1.0 - t;
    return s * s * q0 + 2.0 * s * t * q1 + t * t * q2;
}

vec2 snapped(int step)
{
    vec2 point = curve(step);
    if (step == 0)
        return vec2(point.x, snapToQuarter(point.y));
    if (step == count)
        return vec2(point.x, lastY);
    vec2 stepXY = point - curve(step - 1);
    if (abs(stepXY.y) >= 2.0 && abs(stepXY.y) * 64.0 > abs(stepXY.x)) {
        float y = min(lastY, floor(point.y + 0.5));
        return vec2(point.x - stepXY.x / stepXY.y * (point.y - y), y);
    }
    return vec2(point.x, min(lastY, snapToQuarter(point.y)));
}

float arcCoverage(vec2 c, float radius, vec2 side)
{
    vec2 p = vec2(0.5) - c;
    float r = length(p);
    if (r == 0.0)
        return 1.0;
    int pieces = cornerPieces(radius);
    if (pieces == 0)
        return halfPlaneCoverage(r - radius, p / r);

    float angle = clamp(atan(side.y * p.y, side.x * p.x), 0.0, pi / 2.0);

    // the piece's ends by their indices in the tables of angles and directions (no sine and
    // cosine for the geometry: see outlinecoverage.cpp)
    float bounds[5] = float[5](0.0, quarterSplitAngle, pi / 4.0, pi / 2.0 - quarterSplitAngle,
                               pi / 2.0);
    vec2 directions[5] = vec2[5](vec2(1.0, 0.0), vec2(quarterSplitCos, quarterSplitSin),
                                 vec2(halfSqrt2, halfSqrt2), vec2(quarterSplitSin, quarterSplitCos),
                                 vec2(0.0, 1.0));
    int startIndex = 0;
    int endIndex = 4;
    if (pieces == 2) {
        if (angle < pi / 4.0)
            endIndex = 2;
        else
            startIndex = 2;
    } else if (pieces == 4) {
        if (angle < quarterSplitAngle)
            startIndex = 0;
        else if (angle < pi / 4.0)
            startIndex = 1;
        else if (angle < pi / 2.0 - quarterSplitAngle)
            startIndex = 2;
        else
            startIndex = 3;
        endIndex = startIndex + 1;
    }
    float halfAngle = (bounds[endIndex] - bounds[startIndex]) / 2.0;
    float middle = (bounds[startIndex] + bounds[endIndex]) / 2.0;
    vec2 u0 = directions[startIndex];
    vec2 u2 = directions[endIndex];
    float toControl = radius / (1.0 + dot(u0, u2));
    q0 = floor((c + side * radius * u0) * 256.0) / 256.0;
    q1 = floor((c + side * toControl * (u0 + u2)) * 256.0) / 256.0;
    q2 = floor((c + side * radius * u2) * 256.0) / 256.0;

    ivec2 offset = ivec2(round((2.0 * q1 - q0 - q2) * 256.0));
    int dx = abs(offset.x >> 2);
    int dy = abs(offset.y >> 2);
    int distance = dx > dy ? dx + (dy >> 1) : dy + (dx >> 1);
    distance = (distance + 16) >> 5;
    int bits = findMSB(distance) + 1;
    int shift = clamp(bits >> 1, 1, 6);
    count = 1 << shift;

    float tangent = tan(angle - middle);
    float cosA = cos(halfAngle);
    float sinA = sin(halfAngle);
    float a2 = tangent * (cosA - 1.0 / cosA) / 2.0;
    float a0 = tangent * (cosA + 1.0 / cosA) / 2.0;
    float u = 2.0 * a0 / (sinA + sqrt(max(sinA * sinA - 4.0 * a2 * a0, 0.0)));
    float parameter = clamp((u + 1.0) / 2.0, 0.0, 1.0);

    down = q0.y <= q2.y;
    lastY = snapToQuarter(curve(count).y);

    int step = min(int((down ? parameter : 1.0 - parameter) * float(count)), count - 1);
    float coverage = 1.0;
    int first = max(step - 1, 0);
    int last = min(step + 1, count - 1);
    vec2 from = snapped(first);
    for (int chord = first; chord <= last; ++chord) {
        vec2 to = snapped(chord + 1);
        vec2 edge = to - from;
        float edgeLength = length(edge);
        if (edgeLength > 1e-6) {
            vec2 normal = vec2(edge.y, -edge.x) / edgeLength;
            if (dot(normal, c - from) > 0.0)
                normal = -normal;
            coverage = min(coverage, halfPlaneCoverage(dot(vec2(0.5) - from, normal), normal));
        }
        from = to;
    }
    return coverage;
}

float roundedRectangleCoverage(vec4 box, vec4 radii)
{
    // box: left, top, right, bottom in the frame of the pixel
    if (box.z <= box.x || box.w <= box.y)
        return 0.0;
    float coverX = clamp(min(box.z, 1.0) - max(box.x, 0.0), 0.0, 1.0);
    float coverY = clamp(min(box.w, 1.0) - max(box.y, 0.0), 0.0, 1.0);
    if (coverX <= 0.0 || coverY <= 0.0)
        return 0.0;
    bool isLeft = 0.5 < (box.x + box.z) / 2.0;
    bool isTop = 0.5 < (box.y + box.w) / 2.0;
    float radius = isLeft ? (isTop ? radii.x : radii.z) : (isTop ? radii.y : radii.w);
    vec2 side = vec2(isLeft ? -1.0 : 1.0, isTop ? -1.0 : 1.0);
    vec2 center = vec2(isLeft ? box.x : box.z, isTop ? box.y : box.w) - side * radius;
    if (radius > 0.0 && side.x * (0.5 - center.x) > 0.0 && side.y * (0.5 - center.y) > 0.0)
        return min(arcCoverage(center, radius, side), min(coverX, coverY));
    return coverX * coverY;
}

void main()
{
    // the top left corner of this fragment's pixel, in the item's frame
    vec2 pixel = qt_TexCoord0 * effectSize - itemOrigin - vec2(0.5);
    float stroke = strokeAndGap.x;
    vec4 box = vec4(-pixel, boxSize - pixel);
    float outer = roundedRectangleCoverage(box, cornerRadii);
    float coverage = 0.0;
    if (outer > 0.0) {
        float inner = roundedRectangleCoverage(box + vec4(stroke, stroke, -stroke, -stroke),
                                               max(cornerRadii - vec4(stroke), vec4(0.0)));
        coverage = max(outer - inner, 0.0);
        if (strokeAndGap.z > strokeAndGap.y && pixel.y + 0.5 < boxSize.y / 2.0) {
            float inGap = clamp(min(pixel.x + 1.0, strokeAndGap.z) - max(pixel.x, strokeAndGap.y),
                                0.0, 1.0);
            coverage *= 1.0 - inGap;
        }
    }
    fragColor = strokeColor * (coverage * qt_Opacity);
}
