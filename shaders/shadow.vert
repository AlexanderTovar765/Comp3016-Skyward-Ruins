#version 450 core
// Depth-only pass from the sun's point of view: only the position matters.

layout(location = 0) in vec3 aPosition;
layout(location = 3) in mat4 aInstanceModel; // platforms are drawn instanced here too

uniform bool uInstanced;
uniform mat4 uModel;
uniform mat4 uLightViewProj;

void main() {
    mat4 model = uInstanced ? aInstanceModel : uModel;
    gl_Position = uLightViewProj * model * vec4(aPosition, 1.0);
}
