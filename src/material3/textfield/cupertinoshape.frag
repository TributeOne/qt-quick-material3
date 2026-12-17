// SPDX-License-Identifier: BSD-3-Clause
// The fragment shader of CupertinoTextMagnifier and of the shadow of
// CupertinoTextSelectionToolbar: a rounded rectangle with corners that may be elliptical, the
// framework's RRect, and in this order: a box shadow of it, a picture clipped to it, a border
// inside it. The lengths are in the item's own units, with the origin in its top left corner; the
// rectangle lies inside at shapeOrigin.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 itemSize;
    vec2 shapeOrigin;
    vec2 shapeSize;
    // the corners' radii along x and y, as they fit (RRect.scaleRadii)
    vec2 radii;
    // the colors, premultiplied
    vec4 shadowColor;
    vec4 borderColor;
    float shadowSigma;
    float shadowSpread;
    // 1: the shadow only outside the shape (BlurStyle.outer), 0: everywhere
    float shadowOuter;
    // 1: the picture fills the shape, 0: nothing
    float hasPicture;
    float borderWidth;
};

layout(binding = 1) uniform sampler2D picture;

// About the signed distance to a rounded rectangle with elliptical corners, from its middle;
// negative inside. A corner is measured in the space where it is a circle of the smaller
// radius: close enough for corners that are almost round, as here.
float shapeDistance(vec2 point, vec2 halfSize, vec2 r)
{
    vec2 q = abs(point) - halfSize + r;
    float m = max(min(r.x, r.y), 0.0001);
    vec2 corner = max(q, 0.0) * (m / max(r, vec2(0.0001)));
    return min(max(q.x, q.y), 0.0) + length(corner) - m;
}

float coverage(float distance)
{
    return clamp(0.5 - distance / max(fwidth(distance), 0.0001), 0.0, 1.0);
}

// The error function, to within 0.0001 (Abramowitz and Stegun 7.1.26)
float erf(float x)
{
    float t = 1.0 / (1.0 + 0.3275911 * abs(x));
    float y = 1.0 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736)
            * t + 0.254829592) * t * exp(-x * x);
    return sign(x) * y;
}

void main()
{
    vec2 point = qt_TexCoord0 * itemSize - shapeOrigin;
    vec2 halfShape = 0.5 * shapeSize;
    float distance = shapeDistance(point - halfShape, halfShape, radii);

    // the shadow: the shape grown by the spread, blurred with a Gaussian of the sigma across
    // its outline (painting/box_shadow.dart:69-72)
    float shadowDistance = shapeDistance(point - halfShape, halfShape + shadowSpread,
                                         radii + shadowSpread);
    float shadowShare = 0.5 * (1.0 - erf(shadowDistance / (sqrt(2.0) * max(shadowSigma, 0.0001))));
    vec4 color = shadowColor * shadowShare * mix(1.0, step(0.0, distance), shadowOuter);

    float inside = coverage(distance);
    if (hasPicture > 0.5) {
        vec4 scene = texture(picture, point / shapeSize) * inside;
        color = scene + color * (1.0 - scene.a);
    }
    if (borderWidth > 0.0) {
        float ring = inside * (1.0 - coverage(distance + borderWidth));
        vec4 border = borderColor * ring;
        color = border + color * (1.0 - border.a);
    }
    fragColor = color * qt_Opacity;
}
