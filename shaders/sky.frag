#version 450 core
// Procedural sky: vertical gradient, sun disc + glow and drifting clouds.
// Lightkeeper update: at night (uWorldLight 0) the sun becomes a pale moon, stars come
// out, and the colours come from the night palette; relit (1) it is a warm golden sky.

in vec2 vNdc;
out vec4 FragColor;

uniform mat4 uInvViewProj;
uniform vec3 uCameraPos;
uniform vec3 uSunDir;
uniform vec3 uHorizonColor;
uniform vec3 uZenithColor;
uniform vec3 uBelowColor;   // haze below the horizon, over the sea of clouds
uniform vec3 uCloudColor;
uniform float uWorldLight;  // 0 = night, 1 = relit
uniform float uTime;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float valueNoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), u.x),
               mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);
}

// Stars: the sky is divided into small cells by direction; a few cells hold a star
// (a tiny bright dot, twinkling slowly).
float stars(vec3 dir) {
    vec2 sph = vec2(atan(dir.z, dir.x), asin(clamp(dir.y, -1.0, 1.0)));
    vec2 grid = sph * vec2(110.0, 110.0);
    vec2 cell = floor(grid);
    float h = hash(cell);
    if (h < 0.985) return 0.0;
    vec2 centre = vec2(hash(cell + 7.1), hash(cell + 3.7)) * 0.6 + 0.2;
    float d = length(fract(grid) - centre);
    float twinkle = 0.6 + 0.4 * sin(uTime * (1.0 + 3.0 * hash(cell + 1.3)) + h * 50.0);
    return smoothstep(0.12, 0.0, d) * twinkle * (h - 0.985) / 0.015;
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
    // Below the horizon: a haze that blends into the sea of clouds.
    color = mix(color, uBelowColor, smoothstep(0.0, -0.25, up));

    // Stars fade out as the sky is relit.
    color += vec3(0.9, 0.95, 1.0) * stars(dir) * (1.0 - uWorldLight) * smoothstep(0.0, 0.2, up) * 1.5;

    // The sun at its brightest; a small, pale moon at night.
    float sun = max(dot(dir, normalize(uSunDir)), 0.0);
    vec3 sunDisc = vec3(1.0, 0.85, 0.6) * (pow(sun, 900.0) * 6.0 + pow(sun, 12.0) * 0.25);
    vec3 moonDisc = vec3(0.75, 0.82, 1.0) * (smoothstep(0.9993, 0.9996, sun) * 1.6 + pow(sun, 40.0) * 0.08);
    color += mix(moonDisc, sunDisc, uWorldLight);

    if (up > 0.0) {
        vec2 uv = dir.xz / (up + 0.15) * 1.2 + vec2(uTime * 0.01, uTime * 0.004);
        float c = smoothstep(0.5, 0.8, clouds(uv));
        color = mix(color, uCloudColor, c * 0.65 * smoothstep(0.0, 0.25, up));
    }

    // Exposure (a little more at night), ACES filmic tone map and gamma (lighting is done in linear space).
    color *= mix(1.0, 0.8, uWorldLight);
    color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
