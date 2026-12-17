// SPDX-License-Identifier: BSD-3-Clause
// The fragment shader of TextMagnifier: the lens of material_ui's Magnifier and its shadow, in
// the order of the framework's RawMagnifier (flutter: widgets/magnifier.dart:519-554): the
// picture of the scene, clipped to the lens's rounded rectangle and under its film, then the
// shadow over it, cut off where the lens is. The lengths are in the item's own units, with the
// origin in its top left corner; the lens lies inside at lensOrigin.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 itemSize;
    vec2 lensOrigin;
    vec2 lensSize;
    // the corner radius of the lens and of the shadow's shape, as they fit
    float lensRadius;
    float shadowRadius;
    // the colors, premultiplied: the window's, under the picture; the film; the shadow
    vec4 backdrop;
    vec4 film;
    vec4 shadowColor;
    vec2 shadowOffset;
    float shadowSpread;
    float shadowSigma;
};

// The scene under the focal point, as large as the lens shows it, premultiplied
layout(binding = 1) uniform sampler2D source;

// The signed distance of point, measured from the middle of a rounded rectangle with the given
// half size and one corner radius, to its outline: negative inside
float roundedRectangleDistance(vec2 point, vec2 halfSize, float radius)
{
    vec2 q = abs(point) - halfSize + radius;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - radius;
}

// The share of a pixel inside an outline at the given signed distance, the edge one pixel wide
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
    vec2 point = qt_TexCoord0 * itemSize - lensOrigin;
    vec2 halfLens = 0.5 * lensSize;
    float distance = roundedRectangleDistance(point - halfLens, halfLens, lensRadius);

    // The picture, on the window's color: what lies behind every item of the source's scene
    vec4 picture = texture(source, point / lensSize);
    vec4 scene = picture + backdrop * (1.0 - picture.a);
    // under the film (material_ui: magnifier.dart:355-362), clipped with antialiasing
    // (ClipPath.shape, flutter: widgets/magnifier.dart:525-535)
    vec4 lens = (film + scene * (1.0 - film.a)) * coverage(distance);

    // The shadow: the rounded rectangle moved by the offset and grown by the spread, blurred
    // with a Gaussian of the sigma (flutter: painting/shape_decoration.dart:354-359,
    // painting/rounded_rectangle_border.dart:112-121, painting/box_shadow.dart:69-72). The blur
    // is taken across the outline only, which is exact for a straight edge and close where the
    // radius is many times the sigma, as here. Drawn over the lens and cut off with a hard edge
    // where the lens is (_NegativeClip with Clip.hardEdge, flutter: widgets/magnifier.dart:
    // 539-573; material_ui: magnifier.dart:268).
    float shadowDistance = roundedRectangleDistance(point - halfLens - shadowOffset,
                                                    halfLens + shadowSpread, shadowRadius);
    float shadowShare = 0.5 * (1.0 - erf(shadowDistance / (sqrt(2.0) * shadowSigma)));
    vec4 shadow = shadowColor * shadowShare * step(0.0, distance);

    fragColor = (shadow + lens * (1.0 - shadow.a)) * qt_Opacity;
}
