#version 450 core
// Procedural sky: vertical gradient, sun disc + glow and drifting clouds.

in vec2 vNdc;
out vec4 FragColor;

uniform mat4 uInvViewProj;
uniform vec3 uCameraPos;
uniform vec3 uSunDir;
uniform vec3 uHorizonColor;
uniform vec3 uZenithColor;
uniform float uTime;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float valueNoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), u.x),
               mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);
}

float clouds(vec2 p) {
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 5; ++i) { v += a * valueNoise(p); p *= 2.03; a *= 0.5; }
    return v;
}

void main() {
    vec4 world = uInvViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 dir = normalize(world.xyz / world.w - uCameraPos);

    float up = clamp(dir.y, -1.0, 1.0);
    vec3 color = mix(uHorizonColor, uZenithColor, pow(max(up, 0.0), 0.6));
    // Below the horizon: fade into a deep blue haze so the open void reads as height.
    color = mix(color, vec3(0.10, 0.18, 0.36), smoothstep(0.0, -0.6, up));

    float sun = max(dot(dir, normalize(uSunDir)), 0.0);
    color += vec3(1.0, 0.85, 0.6) * (pow(sun, 900.0) * 6.0 + pow(sun, 12.0) * 0.25);

    if (up > 0.0) {
        vec2 uv = dir.xz / (up + 0.15) * 1.2 + vec2(uTime * 0.01, uTime * 0.004);
        float c = smoothstep(0.5, 0.8, clouds(uv));
        color = mix(color, vec3(1.0), c * 0.65 * smoothstep(0.0, 0.25, up));
    }

    // Exposure, ACES filmic tone map and gamma (lighting is done in linear space).
    color *= 0.8;
    color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
