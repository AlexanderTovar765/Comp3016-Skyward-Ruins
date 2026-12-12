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
const float SURFACE_ICE   = 2.0; // frosty planks
const float SURFACE_CRATE = 3.0; // wobbly crates (crumbling platforms)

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
// A small hash: a repeatable "random" number for a grid cell.
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

// Cosy pass: wooden planks on the tops of platforms. Planks run along X, 0.32 wide, with
// dark gaps between them, staggered end joints, a little grain from the detail texture,
// and each plank a slightly different shade.
vec3 woodPlanks(vec3 pos) {
    float w = 0.32;
    float p = pos.z / w;
    float id = floor(p);
    float f = fract(p);
    float gap = smoothstep(0.0, 0.06, f) * smoothstep(1.0, 0.94, f);
    float shift = hash(vec2(id, 3.1));
    float along = fract(pos.x / 1.4 + shift);
    float joint = smoothstep(0.0, 0.012, along) * smoothstep(1.0, 0.988, along);
    float grain = texture(uDetailTex, vec2(pos.x * 0.5 + shift * 7.0, id * 0.13 + f * 0.2)).r;
    vec3 wood = vec3(0.60, 0.40, 0.23) * (0.80 + 0.30 * hash(vec2(id, 7.7))) * (0.82 + 0.32 * grain);
    return wood * mix(0.35, 1.0, gap * joint);
}

// Moss and tiny flowers along the rim of a platform's top. `rim` is 1 at the edge.
vec3 mossAndFlowers(vec3 albedo, vec3 pos, float rim) {
    float moss = rim * (0.45 + 0.55 * texture(uDetailTex, pos.xz * 0.35).r);
    albedo = mix(albedo, vec3(0.22, 0.40, 0.14), clamp(moss, 0.0, 1.0) * 0.85);
    vec2 cell = floor(pos.xz / 0.16);
    float h = hash(cell);
    if (h > 0.80 && rim > 0.5) {
        float d = length(fract(pos.xz / 0.16) - vec2(0.5));
        float petal = smoothstep(0.24, 0.14, d);
        float k = hash(cell + 9.3);
        vec3 flower = k < 0.33 ? vec3(1.0, 0.55, 0.72) : (k < 0.66 ? vec3(1.0, 0.86, 0.32) : vec3(0.97, 0.96, 0.92));
        albedo = mix(albedo, flower, petal);
    }
    return albedo;
}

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

    float top = smoothstep(0.6, 0.9, n.y);                         // 1 on a platform's upward face
    float rim = 1.0 - smoothstep(0.03, 0.14, min(e.x, e.y));       // 1 at the edge of a face

    if (uMaterial == MAT_STONE && fs.surface > SURFACE_CRATE - 0.5) {
        // Crate: light wood on every face, with a darker frame round the edge and a
        // diagonal brace across it.
        vec2 uv = fs.uv;
        float boards = fract(uv.y * 4.0);
        float gap = smoothstep(0.0, 0.05, boards) * smoothstep(1.0, 0.95, boards);
        float grain = texture(uDetailTex, vec2(uv.x * 1.5, uv.y * 0.3 + fs.texPos.y)).r;
        vec3 pine = vec3(0.74, 0.54, 0.32) * (0.85 + 0.25 * grain) * mix(0.55, 1.0, gap);
        float frame = 1.0 - smoothstep(0.08, 0.11, min(e.x, e.y));
        float brace = 1.0 - smoothstep(0.035, 0.06, abs(uv.x - uv.y));
        vec3 dark = vec3(0.45, 0.30, 0.17) * (0.85 + 0.25 * grain);
        albedo = mix(pine, dark, max(frame, brace));
        albedo = mix(albedo, albedo * fs.color.rgb * 1.6, 0.25); // a hint of the platform colour (the warning flash shows here)
        albedo *= mix(0.6, 1.0, edge);
    } else if (uMaterial == MAT_STONE && fs.surface > SURFACE_ICE - 0.5) {
        // Frosty planks: planks on top under a layer of frost that glitters, icy stone
        // on the sides, and very shiny.
        vec3 stone = triplanar(uStoneTex, fs.texPos, n, 0.5) * vec3(0.75, 0.85, 0.95);
        vec3 frost = mix(woodPlanks(fs.texPos), vec3(0.86, 0.94, 1.0), 0.7);
        albedo = mix(mix(stone, vec3(0.85, 0.93, 1.0), 0.45), frost, top);
        vec2 cell = floor(fs.texPos.xz / 0.06);
        float h = hash(cell);
        float sparkle = step(0.985, h) * (0.5 + 0.5 * sin(uTime * 3.0 + h * 60.0)) * top;
        albedo += vec3(sparkle) * 1.5;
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
        // Cosy pass: warm stone on the sides, wooden planks on top with moss and little
        // flowers round the rim. The platform's colour (its type) tints both a little.
        // Everything is textured with fs.texPos, pinned to the platform, so it moves with it.
        vec3 tint = albedo;
        vec3 stone = mix(vec3(0.60, 0.54, 0.48), tint, 0.35) * triplanar(uStoneTex, fs.texPos, n, 0.5);
        vec3 planks = mix(woodPlanks(fs.texPos), tint * 0.95, 0.35);
        planks = mossAndFlowers(planks, fs.texPos, rim);
        albedo = mix(stone, planks, top);
        albedo *= mix(0.6, 1.0, edge);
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
