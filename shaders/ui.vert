#version 450 core
// 2D screen-space shapes (menus, text). Positions arrive in pixels, origin at the
// bottom-left corner, and are converted to normalised device coordinates here.

layout(location = 0) in vec2 aPixel;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec4 aShape;  // xy: position inside the rectangle (from its centre); zw: half size
layout(location = 3) in float aRadius; // corner radius in pixels (0 = sharp)

uniform vec2 uScreenSize;

out vec4 vColor;
out vec4 vShape;
out float vRadius;

void main() {
    vColor = aColor;
    vShape = aShape;
    vRadius = aRadius;
    gl_Position = vec4(aPixel / uScreenSize * 2.0 - 1.0, 0.0, 1.0);
}
