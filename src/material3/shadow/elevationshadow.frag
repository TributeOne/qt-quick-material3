// SPDX-License-Identifier: BSD-3-Clause
// Derived from Skia (https://skia.googlesource.com/skia, see cmake/SourcePin.cmake): the
// falloff below is the polynomial of its Gaussian color filter
// (src/opts/SkRasterPipeline_opts.h:5326-5336). Copyright 2017 Google LLC. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
//
// The fragment shader of ElevationShadow: the ambient and the spot shadow of a rounded
// rectangle, each a color whose alpha falls along a ramp across the outline, the spot
// shadow over the ambient one (shadow/physicalshadow.h). The lengths are in the units of
// the surface, with the origin in its top left corner; the item that is drawn is larger
// than the surface by the margins.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // red, green, blue and alpha of the two layers, not premultiplied
    vec4 ambientColor;
    vec4 spotColor;
    // (ambient inset, ambient outset, spot inset, spot outset)
    vec4 ramps;
    vec2 spotOffset;
    vec2 surfaceSize;
    // the size of the item that is drawn, and where the surface begins in it
    vec2 drawnSize;
    vec2 surfaceOrigin;
    // the corner radii: top left, top right, bottom left, bottom right
    vec4 cornerRadii;
};

// The signed distance of point, measured from the middle of a rounded rectangle with the
// given half size, to its outline: negative inside.
float roundedRectangleDistance(vec2 point, vec2 halfSize, vec4 radii)
{
    float radius = point.x < 0.0 ? (point.y < 0.0 ? radii.x : radii.z)
                                 : (point.y < 0.0 ? radii.y : radii.w);
    vec2 q = abs(point) - halfSize + radius;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - radius;
}

float falloff(float t)
{
    // The five coefficients stand a second time in PhysicalShadow::falloff() of
    // physicalshadow.cpp, which the test shadow/elevationshadow compares this shader with:
    // whoever changes one of them changes it in both places.
    const float c4 = -2.26661229133605957031; // SkRasterPipeline_opts.h:5331
    const float c3 = 2.89795351028442382812; // SkRasterPipeline_opts.h:5332
    const float c2 = 0.21345567703247070312; // SkRasterPipeline_opts.h:5333
    const float c1 = 0.15489584207534790039; // SkRasterPipeline_opts.h:5334
    const float c0 = 0.00030726194381713867; // SkRasterPipeline_opts.h:5335
    t = clamp(t, 0.0, 1.0);
    return t * (t * (t * (t * c4 + c3) + c2) + c1) + c0;
}

float coverage(float distance, float inset, float outset)
{
    float width = inset + outset;
    return width > 0.0 ? falloff((outset - distance) / width) : 0.0;
}

void main()
{
    vec2 halfSize = 0.5 * surfaceSize;
    vec2 point = qt_TexCoord0 * drawnSize - surfaceOrigin - halfSize;
    float ambient = ambientColor.a
            * coverage(roundedRectangleDistance(point, halfSize, cornerRadii), ramps.x, ramps.y);
    float spot = spotColor.a
            * coverage(roundedRectangleDistance(point - spotOffset, halfSize, cornerRadii),
                       ramps.z, ramps.w);
    // the spot shadow over the ambient shadow, premultiplied
    vec3 color = spotColor.rgb * spot + ambientColor.rgb * ambient * (1.0 - spot);
    float alpha = spot + ambient * (1.0 - spot);
    fragColor = vec4(color, alpha) * qt_Opacity;
}
