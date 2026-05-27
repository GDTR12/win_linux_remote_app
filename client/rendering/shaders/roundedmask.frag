#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radiusPx;
    vec2 itemSize;
    vec2 sourceOffset;
    vec2 sourceScale;
} ubuf;

layout(binding = 1) uniform sampler2D source;

void main()
{
    vec2 halfSize = ubuf.itemSize * 0.5;
    float radius = min(ubuf.radiusPx, min(halfSize.x, halfSize.y));
    vec2 position = qt_TexCoord0 * ubuf.itemSize - halfSize;
    vec2 edge = abs(position) - (halfSize - vec2(radius));
    float distanceToShape = length(max(edge, vec2(0.0))) + min(max(edge.x, edge.y), 0.0) - radius;
    float feather = max(fwidth(distanceToShape), 0.75);
    float maskAlpha = 1.0 - smoothstep(0.0, feather, distanceToShape);
    vec2 sourceCoordinate = ubuf.sourceOffset + qt_TexCoord0 * ubuf.sourceScale;
    fragColor = texture(source, sourceCoordinate) * maskAlpha * ubuf.qt_Opacity;
}
