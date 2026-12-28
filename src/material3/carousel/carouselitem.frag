// SPDX-License-Identifier: BSD-3-Clause
// The fragment shader of CarouselItemPicture: the part of a picture of all items that is one
// item, cut to a rounded rectangle. The lengths are in the item's own units, with the origin in
// its top left corner; the rectangle lies inside at shapeOrigin.
//
// textfield/cupertinoshape.frag cuts a picture too, but one of the shape alone: each of its users
// would have to say where in the picture the shape lies, and each pixel of an item, large as it is,
// would pay for a shadow and a border it does not have.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radius;
    vec2 itemSize;
    vec2 shapeOrigin;
    vec2 shapeSize;
    // where the item lies in the picture, and how large that is
    vec2 pictureOrigin;
    vec2 pictureSize;
};

layout(binding = 1) uniform sampler2D picture;

// The signed distance of point, measured from the middle of a rounded rectangle with the given
// half size, to its outline, negative inside, and the share of a pixel inside of it
// (ink/statelayer.frag)
float roundedRectangleDistance(vec2 point, vec2 halfSize, float radius)
{
    vec2 q = abs(point) - halfSize + radius;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - radius;
}

float coverage(float distance)
{
    return clamp(0.5 - distance / max(fwidth(distance), 0.0001), 0.0, 1.0);
}

void main()
{
    vec2 point = qt_TexCoord0 * itemSize;
    vec2 halfShape = 0.5 * shapeSize;
    float corner = min(radius, min(halfShape.x, halfShape.y));
    float inside = coverage(
            roundedRectangleDistance(point - shapeOrigin - halfShape, halfShape, corner));
    fragColor = texture(picture, (point + pictureOrigin) / pictureSize) * (inside * qt_Opacity);
}
