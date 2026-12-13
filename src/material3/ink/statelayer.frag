// SPDX-License-Identifier: BSD-3-Clause
// The fragment shader of StateLayer: clipped to a rounded rectangle, each ripple in the
// ripple's color with its opacity inside its circle, and over them the highlights in the
// layer's color with their opacity everywhere. The lengths are in the item's own units,
// with the origin in its top left corner.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    // the red, green and blue of the layer, not premultiplied
    vec4 inkColor;
    // the red, green and blue of the ripples, not premultiplied: inkColor unless the
    // ripples have a color of their own
    vec4 rippleColor;
    vec2 itemSize;
    // the corner radii: top left, top right, bottom left, bottom right
    vec4 cornerRadii;
    float highlightOpacity;
    // the ripples: center (x, y), radius, opacity. An opacity of 0 draws nothing.
    vec4 ripple0;
    vec4 ripple1;
    vec4 ripple2;
    vec4 ripple3;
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

// The share of a pixel that lies inside an outline at the given signed distance, with the
// edge one pixel wide: the antialiasing of a clip or of a filled shape.
float coverage(float distance)
{
    return clamp(0.5 - distance / max(fwidth(distance), 0.0001), 0.0, 1.0);
}

// What is left to see through a ripple at point
float rest(vec4 ripple, vec2 point)
{
    return 1.0 - ripple.w * coverage(length(point - ripple.xy) - ripple.z);
}

void main()
{
    vec2 point = qt_TexCoord0 * itemSize;
    float clip = coverage(roundedRectangleDistance(point - 0.5 * itemSize, 0.5 * itemSize,
                                                   cornerRadii));
    // Layers of one color drawn over each other are one layer of that color: what is left
    // to see through all of them is the product of what each one leaves. The highlights lie
    // over the ripples: of the ripples, what the highlights leave is seen. The source adds
    // the splash of a press first and its highlight then (ink_well.dart:1266-1271).
    float ripplesThrough = rest(ripple0, point) * rest(ripple1, point) * rest(ripple2, point)
            * rest(ripple3, point);
    float through = (1.0 - highlightOpacity) * ripplesThrough;
    float alpha = (1.0 - through) * clip * qt_Opacity;
    // premultiplied: the layer's color with the share of the highlights, the ripples'
    // with what is seen of them; of one color both, this is that color times alpha
    vec3 color = rippleColor.rgb * ((1.0 - ripplesThrough) * (1.0 - highlightOpacity))
            + inkColor.rgb * highlightOpacity;
    fragColor = vec4(color * clip * qt_Opacity, alpha);
}
