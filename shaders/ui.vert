#version 450 core
// 2D screen-space shapes (menus, text). Positions arrive in pixels, origin at the
// bottom-left corner, and are converted to normalised device coordinates here.

layout(location = 0) in vec2 aPixel;
layout(location = 1) in vec4 aColor;

uniform vec2 uScreenSize;

out vec4 vColor;

void main() {
    vColor = aColor;
    gl_Position = vec4(aPixel / uScreenSize * 2.0 - 1.0, 0.0, 1.0);
}
