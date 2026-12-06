#version 450 core
// Blinn-Phong lighting from one shadowed directional "sun", hemisphere ambient
// light, up to 8 point lights (crystals, portal), materials (stone platforms,
// terrain, water, plain-coloured models), a landing marker under the player,
// and distance fog.

in VS_OUT {
    vec3 worldPos;
    vec3 normal;
    vec2 uv;
    vec4 lightSpacePos;
    vec4 color;
} fs;

out vec4 FragColor;

// Materials
const int MAT_FLAT    = 0; // plain colour (models)
const int MAT_STONE   = 1; // triplanar stone texture + moss (platforms)
const int MAT_TERRAIN = 2; // height/slope-coloured terrain far below
const int MAT_WATER   = 3; // animated water

uniform int   uMaterial;
uniform float uSaturation;    // 1 = normal colour, 0 = greyscale (a locked portal)
uniform vec3  uEmissive;      // self-lit glow (crystals, portal); unaffected by the sun
uniform float uSpecular;      // highlight strength
uniform float uShininess;     // highlight tightness
uniform vec3  uCameraPos;
uniform vec3  uSunDir;        // direction TOWARDS the sun (normalised)
uniform vec3  uSunColor;
uniform vec3  uSkyAmbient;
uniform vec3  uGroundAmbient;
uniform vec3  uFogColor;
uniform float uFogDensity;
uniform float uTime;

// Shadows
uniform sampler2DShadow uShadowMap;
uniform bool  uShadowsEnabled;
uniform float uShadowTexel;   // 1 / shadow map size

// Procedural textures
uniform sampler2D uStoneTex;
uniform sampler2D uDetailTex;

// Point lights
#define MAX_POINT_LIGHTS 8
uniform int   uPointLightCount;
uniform vec3  uPointLightPos[MAX_POINT_LIGHTS];
uniform vec3  uPointLightColor[MAX_POINT_LIGHTS];
uniform float uPointLightRadius[MAX_POINT_LIGHTS];

// Landing marker
uniform bool  uLandingMarker;
uniform vec3  uPlayerFeet;

// ---------------------------------------------------------------------------

// 0 = fully in shadow, 1 = fully lit. Averages 9 lookups (3x3 PCF) for soft edges;
// each lookup is itself filtered by the hardware comparison sampler.
float shadowFactor(vec3 n) {
    if (!uShadowsEnabled) return 1.0;
    vec3 p = fs.lightSpacePos.xyz / fs.lightSpacePos.w * 0.5 + 0.5;
    if (p.z > 1.0) return 1.0; // beyond the shadow map's far plane
    // Slope-scaled bias: surfaces angled away from the sun need more, or they shadow themselves ("acne").
    float bias = max(0.0015 * (1.0 - dot(n, uSunDir)), 0.0004);
    float sum = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            sum += texture(uShadowMap, vec3(p.xy + vec2(x, y) * uShadowTexel, p.z - bias));
    return sum / 9.0;
}

// Projects a texture along all three axes and blends by the normal, so scaled
// boxes never show stretched UVs.
vec3 triplanar(sampler2D tex, vec3 pos, vec3 n, float scale) {
    vec3 w = pow(abs(n), vec3(4.0));
    w /= (w.x + w.y + w.z);
    return texture(tex, pos.zy * scale).rgb * w.x +
           texture(tex, pos.xz * scale).rgb * w.y +
           texture(tex, pos.xy * scale).rgb * w.z;
}

// Terrain colour from height and steepness: sand, grass, rock, snow.
vec3 terrainAlbedo(vec3 pos, vec3 n) {
    float h = pos.y;
    float slope = 1.0 - n.y;
    vec3 sand  = vec3(0.62, 0.55, 0.38);
    vec3 grass = vec3(0.10, 0.24, 0.07);
    vec3 rock  = vec3(0.30, 0.27, 0.25);
    vec3 snow  = vec3(0.90, 0.92, 0.95);
    vec3 c = mix(sand, grass, smoothstep(-54.5, -52.5, h));
    c = mix(c, rock, smoothstep(0.25, 0.45, slope));
    c = mix(c, snow, smoothstep(-31.0, -28.0, h) * (1.0 - smoothstep(0.35, 0.6, slope)));
    return c * (0.75 + 0.5 * texture(uDetailTex, fs.uv).r);
}

// Small moving waves: bends the normal with a few sine waves over time.
vec3 waterNormal(vec3 pos) {
    float t = uTime;
    float dx = 0.05 * cos(pos.x * 0.35 + t * 1.3) + 0.03 * cos((pos.x + pos.z) * 0.6 - t * 0.9);
    float dz = 0.05 * cos(pos.z * 0.30 + t * 1.1) + 0.03 * cos((pos.x - pos.z) * 0.5 + t * 1.7);
    return normalize(vec3(-dx, 1.0, -dz));
}

void main() {
    vec3 n = normalize(fs.normal);
    vec3 albedo = fs.color.rgb;
    albedo = mix(vec3(dot(albedo, vec3(0.299, 0.587, 0.114))), albedo, uSaturation); // desaturate towards grey

    if (uMaterial == MAT_STONE) {
        albedo *= triplanar(uStoneTex, fs.worldPos, n, 0.5);
        // Moss on upward-facing surfaces.
        float moss = smoothstep(0.7, 0.95, n.y) * (0.55 + 0.45 * texture(uDetailTex, fs.worldPos.xz * 0.15).r);
        albedo = mix(albedo, vec3(0.13, 0.26, 0.07), moss * 0.6);
        // Darken near the edges of each face: a cheap outline that shows the shape.
        vec2 e = min(fs.uv, 1.0 - fs.uv);
        float edge = smoothstep(0.0, 0.03, min(e.x, e.y));
        albedo *= mix(0.55, 1.0, edge);
    } else if (uMaterial == MAT_TERRAIN) {
        albedo = terrainAlbedo(fs.worldPos, n);
    } else if (uMaterial == MAT_WATER) {
        n = waterNormal(fs.worldPos);
    }

    // Sun: diffuse + Blinn-Phong specular, dimmed by the shadow map
    vec3 V = normalize(uCameraPos - fs.worldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);
    float diff = max(dot(n, L), 0.0);
    float spec = pow(max(dot(n, H), 0.0), uShininess) * uSpecular * step(0.0, diff);
    vec3 color = (albedo * diff + vec3(spec)) * uSunColor * shadowFactor(n);

    // Hemisphere ambient: sky colour from above, ground bounce from below.
    color += albedo * mix(uGroundAmbient, uSkyAmbient, n.y * 0.5 + 0.5);

    // Point lights with a smooth fall-off that reaches exactly zero at their radius.
    for (int i = 0; i < uPointLightCount; ++i) {
        vec3 toLight = uPointLightPos[i] - fs.worldPos;
        float d = length(toLight);
        float r = uPointLightRadius[i];
        if (d >= r) continue;
        vec3 l = toLight / d;
        float att = pow(clamp(1.0 - (d * d) / (r * r), 0.0, 1.0), 2.0);
        float pd = max(dot(n, l), 0.0);
        float ps = pow(max(dot(n, normalize(l + V)), 0.0), uShininess) * uSpecular;
        color += (albedo * pd + vec3(ps)) * uPointLightColor[i] * att;
    }

    // Landing marker: darken upward faces directly beneath the player, so the
    // landing spot is always readable whatever the sun angle.
    if (uLandingMarker && n.y > 0.5 && fs.worldPos.y < uPlayerFeet.y + 0.05) {
        float r = length(fs.worldPos.xz - uPlayerFeet.xz);
        float heightAbove = uPlayerFeet.y - fs.worldPos.y;
        float radius = 0.45 + 0.04 * heightAbove;
        float marker = 1.0 - smoothstep(radius * 0.7, radius, r);
        marker *= 1.0 - smoothstep(10.0, 25.0, heightAbove); // fades out over long drops
        color *= 1.0 - 0.55 * marker;
    }

    color += uEmissive;

    if (uMaterial == MAT_WATER) {
        // Fresnel: water reflects more sky at grazing angles.
        float fresnel = pow(1.0 - max(dot(n, V), 0.0), 4.0);
        color = mix(color, uFogColor * 1.1, 0.25 + 0.6 * fresnel);
    }

    // Exponential-squared fog towards the horizon colour.
    float dist = length(uCameraPos - fs.worldPos);
    float fog = 1.0 - exp(-pow(dist * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fog, 0.0, 1.0));

    // Exposure, ACES filmic tone map and gamma (lighting is done in linear space).
    color *= 0.8;
    color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
