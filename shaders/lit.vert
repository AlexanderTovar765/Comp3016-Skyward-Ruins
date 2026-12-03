#version 450 core
// Transforms each vertex to the screen and passes world-space data to the
// fragment shader for lighting.

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uViewProj;
uniform mat4 uLightViewProj; // the sun's view, for shadow lookups

out VS_OUT {
    vec3 worldPos;
    vec3 normal;
    vec2 uv;
    vec4 lightSpacePos;
} vs;

void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);

    // Inverse-transpose keeps normals correct under non-uniform scaling
    // (platforms are unit cubes scaled to their size).
    vs.normal = normalize(mat3(transpose(inverse(uModel))) * aNormal);
    vs.worldPos = world.xyz;
    vs.uv = aUV;
    vs.lightSpacePos = uLightViewProj * world;

    gl_Position = uViewProj * world;
}
