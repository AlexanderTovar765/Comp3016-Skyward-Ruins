#version 450 core
// Blinn-Phong lighting from one directional "sun", hemisphere ambient light,
// darkened face edges (so platforms read clearly) and distance fog.

in VS_OUT {
    vec3 worldPos;
    vec3 normal;
    vec2 uv;
} fs;

out vec4 FragColor;

uniform vec4  uColor;
uniform vec3  uEmissive;      // self-lit glow (crystals, portal); unaffected by the sun
uniform vec3  uCameraPos;
uniform vec3  uSunDir;        // direction TOWARDS the sun (normalised)
uniform vec3  uSunColor;
uniform vec3  uSkyAmbient;
uniform vec3  uGroundAmbient;
uniform vec3  uFogColor;
uniform float uFogDensity;

void main() {
    vec3 n = normalize(fs.normal);
    vec3 albedo = uColor.rgb;

    // Darken near the edges of each face: a cheap outline that shows the shape.
    vec2 e = min(fs.uv, 1.0 - fs.uv);
    float edge = smoothstep(0.0, 0.03, min(e.x, e.y));
    albedo *= mix(0.55, 1.0, edge);

    // Sun: diffuse + Blinn-Phong specular
    vec3 V = normalize(uCameraPos - fs.worldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);
    float diff = max(dot(n, L), 0.0);
    float spec = pow(max(dot(n, H), 0.0), 32.0) * 0.15 * step(0.0, diff);
    vec3 color = (albedo * diff + vec3(spec)) * uSunColor;

    // Hemisphere ambient: sky colour from above, ground bounce from below.
    color += albedo * mix(uGroundAmbient, uSkyAmbient, n.y * 0.5 + 0.5);

    color += uEmissive;

    // Exponential-squared fog towards the horizon colour.
    float dist = length(uCameraPos - fs.worldPos);
    float fog = 1.0 - exp(-pow(dist * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fog, 0.0, 1.0));

    // Exposure, ACES filmic tone map and gamma (lighting is done in linear space).
    color *= 0.8;
    color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
