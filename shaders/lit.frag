#version 450 core
// Blinn-Phong lighting from one shadowed directional "sun", hemisphere ambient
// light, up to 8 point lights (crystals, portal, hearts), materials (stone, cloud
// and ice platforms, the sea of clouds below, plain-coloured models), a landing
// marker under the player, and distance fog.

in VS_OUT {
    vec3 worldPos;
    vec3 normal;
    vec2 uv;
    vec4 lightSpacePos;
    vec4 color;
    vec3 texPos;
    flat float surface;
} fs;

out vec4 FragColor;

// Materials
const int MAT_FLAT      = 0; // plain colour (models)
const int MAT_STONE     = 1; // platforms: triplanar stone + moss, or cloud, or ice (fs.surface)
const int MAT_CLOUD_SEA = 2; // the sea of clouds far below
const int MAT_GLOW      = 3; // pure added light: halos and lighthouse beams (additive blending)

// Platform surfaces (per instance)
const float SURFACE_CLOUD = 1.0;
const float SURFACE_ICE   = 2.0;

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
uniform float uCloudSeaHeight; // base height of the cloud sea
uniform float uCloudSeaRelief; // how tall its billows are
uniform float uWorldLight;     // 0 = night, 1 = relit (Lightkeeper update)
uniform bool  uGlowBeam;       // MAT_GLOW: a beam also fades along its length...
uniform vec3  uGlowOrigin;     // ...from here
uniform float uGlowLength;     // ...to nothing at this distance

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

// Cloud colour: bright on the billow tops, cooler and darker down in the troughs,
// with soft wisps from the detail texture drifting slowly across.
vec3 cloudSeaAlbedo(vec3 pos) {
    float h = clamp((pos.y - uCloudSeaHeight) / uCloudSeaRelief * 0.5 + 0.5, 0.0, 1.0);
    vec3 trough = vec3(0.40, 0.48, 0.68);
    vec3 crest  = vec3(1.00, 1.00, 1.00);
    vec2 drift = vec2(uTime * 0.004, uTime * 0.0015);
    float wisps = texture(uDetailTex, fs.uv * 0.35 + drift).r * 0.6 + texture(uDetailTex, fs.uv * 0.09 - drift).r * 0.4;
    return mix(trough, crest, smoothstep(0.15, 0.85, h)) * (0.85 + 0.3 * wisps);
}

// Exposure, ACES filmic tone map and gamma (lighting is done in linear space).
// Night scenes get a little more exposure, the way eyes adjust to the dark.
vec3 toScreen(vec3 color) {
    color *= mix(1.0, 0.8, uWorldLight);
    color = clamp((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14), 0.0, 1.0);
    return pow(color, vec3(1.0 / 2.2));
}

void main() {
    vec3 n = normalize(fs.normal);
    if (uMaterial == MAT_GLOW) {
        // A soft glow: strongest where the surface faces the camera (the middle of a halo
        // or beam), fading to nothing at its edges, so the shape itself is never visible.
        vec3 V = normalize(uCameraPos - fs.worldPos);
        float facing = abs(dot(n, V));
        float glow = pow(facing, 3.0);
        if (uGlowBeam) {
            float along = clamp(1.0 - length(fs.worldPos - uGlowOrigin) / uGlowLength, 0.0, 1.0);
            glow = pow(facing, 1.5) * along * along;
        }
        float dist = length(uCameraPos - fs.worldPos);
        float fog = clamp(1.0 - exp(-pow(dist * uFogDensity, 2.0)), 0.0, 1.0);
        FragColor = vec4(toScreen(uEmissive * glow * (1.0 - fog)), 1.0);
        return;
    }
    vec3 albedo = fs.color.rgb;
    albedo = mix(vec3(dot(albedo, vec3(0.299, 0.587, 0.114))), albedo, uSaturation); // desaturate towards grey

    float specStrength = uSpecular;
    float shininess = uShininess;
    float wrap = 0.0; // lets light wrap around the shape: soft-looking materials (cloud)

    // Edge darkening: a cheap outline that shows each platform's shape.
    vec2 e = min(fs.uv, 1.0 - fs.uv);
    float edge = smoothstep(0.0, 0.03, min(e.x, e.y));

    if (uMaterial == MAT_STONE && fs.surface > SURFACE_ICE - 0.5) {
        // Ice: pale, faintly showing the stone underneath, and very shiny.
        albedo *= mix(triplanar(uStoneTex, fs.texPos, n, 0.5), vec3(1.0), 0.65);
        albedo *= mix(0.7, 1.0, edge);
        specStrength = 1.2;
        shininess = 120.0;
    } else if (uMaterial == MAT_STONE && fs.surface > SURFACE_CLOUD - 0.5) {
        // Cloud: soft white puff with drifting wisps, no hard outline.
        float puff = triplanar(uDetailTex, fs.texPos + vec3(uTime * 0.15, 0.0, 0.0), n, 0.25).r;
        albedo *= 0.88 + 0.24 * puff;
        albedo *= mix(0.7, 1.0, edge);
        specStrength = 0.0;
        wrap = 0.6;
    } else if (uMaterial == MAT_STONE) {
        // Stone, textured with fs.texPos (pinned to the platform, so it moves with it).
        albedo *= triplanar(uStoneTex, fs.texPos, n, 0.5);
        // Moss on upward-facing surfaces.
        float moss = smoothstep(0.7, 0.95, n.y) * (0.55 + 0.45 * texture(uDetailTex, fs.texPos.xz * 0.15).r);
        albedo = mix(albedo, vec3(0.13, 0.26, 0.07), moss * 0.6);
        albedo *= mix(0.55, 1.0, edge);
    } else if (uMaterial == MAT_CLOUD_SEA) {
        albedo = cloudSeaAlbedo(fs.worldPos);
        wrap = 0.35;
    }

    // Sun: diffuse + Blinn-Phong specular, dimmed by the shadow map
    vec3 V = normalize(uCameraPos - fs.worldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);
    float diff = max((dot(n, L) + wrap) / (1.0 + wrap), 0.0);
    float spec = pow(max(dot(n, H), 0.0), shininess) * specStrength * step(0.0, diff);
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
        float ps = pow(max(dot(n, normalize(l + V)), 0.0), shininess) * specStrength;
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

    if (uMaterial == MAT_STONE && fs.surface > SURFACE_ICE - 0.5) {
        // Fresnel: ice reflects more sky at grazing angles.
        float fresnel = pow(1.0 - max(dot(n, V), 0.0), 4.0);
        color = mix(color, uFogColor * 1.1, 0.15 + 0.5 * fresnel);
    }
    if (uMaterial == MAT_CLOUD_SEA) {
        color += vec3(0.05, 0.06, 0.08) * mix(0.35, 1.0, uWorldLight); // clouds glow faintly with scattered light
    }

    // Exponential-squared fog towards the horizon colour.
    float dist = length(uCameraPos - fs.worldPos);
    float fog = 1.0 - exp(-pow(dist * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fog, 0.0, 1.0));

    FragColor = vec4(toScreen(color), 1.0);
}
