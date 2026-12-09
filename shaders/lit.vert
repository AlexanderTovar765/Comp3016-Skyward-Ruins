#version 450 core
// Transforms each vertex to the screen and passes world-space data to the
// fragment shader for lighting.

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in mat4 aInstanceModel; // platforms: one per instance (uses locations 3, 4, 5, 6)
layout(location = 7) in vec4 aInstanceColor;
layout(location = 8) in vec4 aInstanceExtra; // xyz = resting centre, w = surface look

uniform bool uInstanced;                     // true while drawing the platforms
uniform vec4 uColor;                         // colour for non-instanced draws (models, terrain)

uniform mat4 uModel;
uniform mat4 uViewProj;
uniform mat4 uLightViewProj; // the sun's view, for shadow lookups

out VS_OUT {
    vec3 worldPos;
    vec3 normal;
    vec2 uv;
    vec4 lightSpacePos;
    vec4 color;
    vec3 texPos;        // position used for texturing: fixed to the platform, even while it moves
    flat float surface; // 0 = stone, 1 = cloud, 2 = ice
} vs;

void main() {
    mat4 model = uInstanced ? aInstanceModel : uModel;
    vec4 world = model * vec4(aPosition, 1.0);

    // Inverse-transpose keeps normals correct under non-uniform scaling
    // (platforms are unit cubes scaled to their size).
    vs.normal = normalize(mat3(transpose(inverse(model))) * aNormal);
    vs.worldPos = world.xyz;
    vs.uv = aUV;
    vs.lightSpacePos = uLightViewProj * world;
    vs.color = uInstanced ? aInstanceColor : uColor;
    // Texture with the position the vertex would have if the platform were at rest.
    // Using the plain world position made textures slide across moving platforms.
    vs.texPos = uInstanced ? world.xyz - model[3].xyz + aInstanceExtra.xyz : world.xyz;
    vs.surface = uInstanced ? aInstanceExtra.w : 0.0;

    gl_Position = uViewProj * world;
}
