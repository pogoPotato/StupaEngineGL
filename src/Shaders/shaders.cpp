//Compleetly writtn by ai 
//graphic programming sucks i cant do that 
// just for context -- i was using bind my custom compiling wrapper and there was no way to cimpile shader file seperatly
// so all shaders are in this one file

#include <glad/glad.h>
#include <iostream>
// ─────────────────────────────────────────────────────────────────────────────
//  OBJECT VERTEX SHADER
// ─────────────────────────────────────────────────────────────────────────────
const char* objVS = R"GLSL(
#version 330 core
layout(location=0) in vec3  aPos;
layout(location=1) in vec3  aNormal;
layout(location=2) in vec2  aTexCoords;
layout(location=3) in vec3  aTangent;
layout(location=4) in vec4  aColor;
layout(location=5) in ivec4 aBoneIDs;      // ← NEW: which bones affect this vertex
layout(location=6) in vec4  aBoneWeights;  // ← NEW: how much each bone affects it

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 u_jitter;

// ── GPU Skinning ────────────────────────────────────────────────────────────
uniform int  uHasBones;     // ← NEW: 1 if this entity has bone transforms, 0 if not
uniform mat4 uBones[100];   // ← NEW: bone palette (AnimationSystem fills Animator::boneTransforms)
// ────────────────────────────────────────────────────────────────────────────

out vec3  FragPos;
out vec3  FragPosView;
out vec2  TexCoords;
out mat3  TBN;
out vec3  Normal;
out vec3  NormalView;
out float Depth;
out vec2  ScreenUV;
out vec4  VertColor;
out vec3  FragPosWorld;

struct GPULight {
    vec4 position;
    vec4 direction;
    vec4 color;
    vec4 attenuation;
    vec4 spotParams;
};
layout(std140) uniform LightBlock {
    vec4     header0;
    vec4     header1;
    vec4     header2;
    mat4     lightSpaces[4];
    GPULight lights[16];
};

void main() {

    // ── Skinning ────────────────────────────────────────────────────────────
    // If this entity has bones, compute the blended skin matrix from the
    // 4 influencing bones and use it to deform position/normal/tangent.
    // If no bones, fall through using the original values unchanged.

    vec3 skinnedPos     = aPos;
    vec3 skinnedNormal  = aNormal;
    vec3 skinnedTangent = aTangent;

   if (uHasBones == 1)
{
    float weightSum = aBoneWeights.x + aBoneWeights.y + 
                      aBoneWeights.z + aBoneWeights.w;

    // Only skin if weights are actually set — if all zero, skip
    if (weightSum > 0.001)
    {
        mat4 skinMatrix =
            aBoneWeights.x * uBones[aBoneIDs.x] +
            aBoneWeights.y * uBones[aBoneIDs.y] +
            aBoneWeights.z * uBones[aBoneIDs.z] +
            aBoneWeights.w * uBones[aBoneIDs.w];

        skinnedPos     = vec3(skinMatrix * vec4(aPos, 1.0));
        skinnedNormal  = mat3(skinMatrix) * aNormal;
        skinnedTangent = mat3(skinMatrix) * aTangent;
    }
}
    // ── End Skinning ────────────────────────────────────────────────────────

    vec4 worldPos   = model * vec4(skinnedPos, 1.0);   // ← was vec4(aPos, 1.0)
    FragPos         = worldPos.xyz;
    FragPosWorld    = worldPos.xyz;
    TexCoords       = aTexCoords;
    VertColor       = aColor;

    mat3 normalMat = transpose(inverse(mat3(model)));
    vec3 T = normalize(normalMat * skinnedTangent);    // ← was aTangent
    vec3 N = normalize(normalMat * skinnedNormal);     // ← was aNormal
    T      = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T);
    TBN    = mat3(T, B, N);
    Normal = N;

    vec4 viewPos4 = view * worldPos;
    FragPosView   = viewPos4.xyz;
    Depth         = -viewPos4.z;
    NormalView    = normalize(mat3(transpose(inverse(view))) * N);

    vec4 clipPos  = projection * viewPos4;
    clipPos.xy   += u_jitter * clipPos.w;
    gl_Position   = clipPos;

    ScreenUV = clipPos.xy / clipPos.w * 0.5 + 0.5;
}
)GLSL";


// ─────────────────────────────────────────────────────────────────────────────
//  OBJECT FRAGMENT SHADER  — v7.0
// ─────────────────────────────────────────────────────────────────────────────
const char* objFS = R"GLSL(
#version 330 core
out vec4 FragColor;

in vec3  FragPos;
in vec3  FragPosView;
in vec2  TexCoords;
in mat3  TBN;
in vec3  Normal;
in vec3  NormalView;
in float Depth;
in vec2  ScreenUV;
in vec4  VertColor;
in vec3  FragPosWorld;

// ── Samplers ──────────────────────────────────────────────────────────────────
uniform sampler2D diffuseTexture;
uniform sampler2D normalMap;
uniform sampler2D envMap;
uniform sampler2D roughMetMap;
uniform sampler2D emissiveMap;
uniform sampler2D ssrBuffer;        // previous frame SSR colour (ping-pong FBO)
uniform sampler2D ssgiBuffer;       // [STABLE 01] separate SSGI history buffer
uniform sampler2D u_shadowMap[4];
uniform sampler2D u_depthBuffer;    // scene linear depth prepass

// ── Material uniforms ─────────────────────────────────────────────────────────
uniform vec3  objectColor;
uniform float roughness;
uniform float metalness;
uniform float emissive;
uniform float u_ao;
uniform float u_ssrStrength;
uniform float u_ssrStep;
uniform float u_ssrMaxDist;
uniform float u_ssrThickness;
uniform int   u_useVertexColor;

// ── Texture presence flags ────────────────────────────────────────────────────
uniform int hasTexture;
uniform int hasNormalMap;
uniform int hasRoughMetMap;
uniform int hasEmissiveMap;
uniform int hasEnvMap;
uniform int hasSSR;
uniform int hasSSGI;               // [STABLE 01] flag for SSGI buffer availability

// ── Camera ────────────────────────────────────────────────────────────────────
uniform vec3  viewPos;
uniform mat4  view;
uniform mat4  u_invView;           // [STABLE 06] set inverse(view) once on CPU side
uniform mat4  projection;
uniform mat4  u_prevMVP;
uniform float u_time;
uniform int   u_frameIndex;        // [STABLE 04] integer frame counter for grain

// ── Atmosphere ────────────────────────────────────────────────────────────────
uniform float u_fogDensity;
uniform float u_fogHeightFalloff;
uniform vec3  u_fogColor;
uniform float u_rimStrength;
uniform vec3  u_rimColor;
uniform float u_vignetteStrength;

// ── LightBlock UBO ────────────────────────────────────────────────────────────
#define MAX_LIGHTS        16
#define MAX_SHADOW_LIGHTS  4

struct GPULight {
    vec4 position;
    vec4 direction;
    vec4 color;
    vec4 attenuation;
    vec4 spotParams;
};
layout(std140) uniform LightBlock {
    vec4     header0;
    vec4     header1;
    vec4     header2;
    mat4     lightSpaces[MAX_SHADOW_LIGHTS];
    GPULight lights[MAX_LIGHTS];
};

// ─────────────────────────────────────────────────────────────────────────────
const float PI     = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float INV_PI = 0.31830988618;

// ─────────────────────────────────────────────────────────────────────────────
//  UTILITY
// ─────────────────────────────────────────────────────────────────────────────
float rand(vec2 co) {
    return fract(sin(dot(co, vec2(12.9898, 78.233))) * 43758.5453);
}

float hash(vec2 p) {
    p = fract(p * vec2(443.8975, 397.2973));
    p += dot(p, p + 19.19);
    return fract(p.x * p.y);
}

// Interleaved gradient noise — spatially stable, low discrepancy
float IGN(vec2 pixel) {
    return fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
}

vec2 VogelDisk(int i, int n, float phi) {
    float r     = sqrt(float(i) + 0.5) / sqrt(float(n));
    float theta = 2.39996323 * float(i) + phi;
    return vec2(cos(theta), sin(theta)) * r;
}

vec2 SphereUV(vec3 v) {
    vec3 n = normalize(v);
    return vec2(0.5 + atan(n.z, n.x) / TWO_PI,
                0.5 - asin(clamp(n.y, -0.999, 0.999)) / PI);
}

void DuffTangentFrame(vec3 n, out vec3 t, out vec3 b) {
    float s = n.z >= 0.0 ? 1.0 : -1.0;
    float a = -1.0 / (s + n.z);
    float c = n.x * n.y * a;
    t = vec3(1.0 + s * n.x * n.x * a, s * c, -s * n.x);
    b = vec3(c, s + n.y * n.y * a, -n.y);
}

// ─────────────────────────────────────────────────────────────────────────────
//  ENVIRONMENT SAMPLING — physically driven LOD
// ─────────────────────────────────────────────────────────────────────────────
vec3 SampleEnv(vec3 dir, float roughL, float gamma) {
    if (hasEnvMap != 1) {
        float up = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);
        return mix(vec3(0.08, 0.06, 0.04), vec3(0.12, 0.15, 0.22), up);
    }

    vec2 uv = SphereUV(dir);
    vec3 c;

    if (roughL < 0.01) {
        c = texture(envMap, uv).rgb;
    } else {
        float spread = roughL * roughL * 0.06;
        vec3  acc    = vec3(0.0);
        float wSum   = 0.0;
        int   taps   = roughL > 0.5 ? 8 : (roughL > 0.2 ? 5 : 3);
        float phi0   = rand(uv) * TWO_PI;
        for (int i = 0; i < 8 && i < taps; i++) {
            float a   = phi0 + float(i) * (TWO_PI / float(taps));
            vec3 jDir = normalize(dir + vec3(cos(a), sin(a)*0.4, sin(a)) * spread);
            acc      += texture(envMap, SphereUV(jDir)).rgb;
            wSum     += 1.0;
        }
        c = acc / wSum;
    }
    c = c / (1.0 + c * 0.18);
    return pow(max(c, vec3(0.0)), vec3(gamma));
}

// ─────────────────────────────────────────────────────────────────────────────
//  SHADOW — Normal-Offset PCSS
// ─────────────────────────────────────────────────────────────────────────────
float FindBlocker(sampler2D smap, vec2 uv, float zRcv,
                  float searchR, float bias, float phi) {
    float sum = 0.0; int cnt = 0;
    for (int i = 0; i < 16; i++) {
        vec2 tap = VogelDisk(i, 16, phi) * searchR;
        float d  = texture(smap, uv + tap).r;
        if (zRcv - bias > d) { sum += d; cnt++; }
    }
    return cnt > 0 ? sum / float(cnt) : -1.0;
}

float PCSS(sampler2D smap, vec4 lsPos_raw, vec3 N, vec3 L,
           float lightSize, bool isPerspective, vec3 worldPos_normalOffset) {

    float NdotL    = clamp(dot(N, L), 0.0, 1.0);
    float normalOff= mix(0.003, 0.0, NdotL);

    vec3 p;
    if (isPerspective) {
        if (lsPos_raw.w <= 0.0) return 0.0;
        p = lsPos_raw.xyz / lsPos_raw.w;
        p = p * 0.5 + 0.5;
    } else {
        p = lsPos_raw.xyz * 0.5 + 0.5;
    }

    if (p.z > 1.0 || p.z < 0.0)              return 0.0;
    if (any(lessThan   (p.xy, vec2(0.005))))  return 0.0;
    if (any(greaterThan(p.xy, vec2(0.995))))  return 0.0;

    vec2  ts   = 1.0 / vec2(textureSize(smap, 0));
    float sinT = sqrt(1.0 - NdotL * NdotL);
    float tanT = max(sinT / max(NdotL, 0.001), 0.0);
    float bias = clamp(0.00008 * tanT, 0.000015, 0.0005) + normalOff * 0.5;

    float zRcv = p.z;
    float phi  = rand(p.xy + vec2(zRcv * 17.3)) * TWO_PI;
    float lsS  = max(lightSize, 0.3);
    float sR   = clamp(lsS * max(zRcv - 0.05, 0.0) * ts.x * 48.0,
                       ts.x * 0.5, ts.x * 32.0);

    float avgBlk = FindBlocker(smap, p.xy, zRcv, sR, bias, phi);
    if (avgBlk < 0.0) return 0.0;

    float penumbra = clamp((zRcv - avgBlk) / max(avgBlk, 0.001), 0.0, 1.0);
    float filterR  = clamp(penumbra * lsS * ts.x * 60.0,
                           ts.x * 0.5, ts.x * 16.0);

    float shadow = 0.0;
    float phi2   = phi + 1.618;
    for (int i = 0; i < 24; i++) {
        vec2  tap = VogelDisk(i, 24, phi2) * filterR;
        float d   = texture(smap, p.xy + tap).r;
        shadow   += (zRcv - bias > d) ? 1.0 : 0.0;
    }
    shadow /= 24.0;

    vec2 fade = smoothstep(0.0, 0.04, p.xy) * (1.0 - smoothstep(0.96, 1.0, p.xy));
    return shadow * fade.x * fade.y;
}

// ─────────────────────────────────────────────────────────────────────────────
//  CONTACT SHADOWS  [STABLE 05] — view-angle adaptive bias
// ─────────────────────────────────────────────────────────────────────────────
float ContactShadow(vec3 posView, vec3 normalView, vec3 lightDirView) {
    const int   STEPS     = 12;
    const float MAX_DIST  = 0.35;
    const float THICKNESS = 0.04;

    // [STABLE 05] Push origin along normal to avoid self-intersection on curves
    float NdotL    = max(dot(normalize(normalView), normalize(lightDirView)), 0.0);
    float selfBias = mix(0.06, 0.015, NdotL);
    vec3  origin   = posView + normalize(normalView) * selfBias;

    vec3 rayDir = normalize(lightDirView) * (MAX_DIST / float(STEPS));

    for (int i = 0; i < STEPS; i++) {
        origin += rayDir;
        vec4 clip = projection * vec4(origin, 1.0);
        if (clip.w <= 0.0) return 0.0;
        vec2 uv = clip.xy / clip.w * 0.5 + 0.5;
        if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return 0.0;
        float sceneD = texture(u_depthBuffer, uv).r;
        float rayD   = clip.z / clip.w * 0.5 + 0.5;
        float diff   = rayD - sceneD;
        if (diff > 0.0 && diff < THICKNESS)
            return 1.0 - float(i) / float(STEPS);
    }
    return 0.0;
}

// ─────────────────────────────────────────────────────────────────────────────
//  PBR BRDF
// ─────────────────────────────────────────────────────────────────────────────
float D_GGX(float NdotH, float a) {
    float a2 = a * a;
    float d  = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d + 1e-5);
}

// Karis 2014 analytic split-sum fit [QUALITY 01]
vec2 EnvBRDFApprox(float NdotV, float roughness) {
    const vec4 c0 = vec4(-1.0, -0.0275, -0.572,  0.022);
    const vec4 c1 = vec4( 1.0,  0.0425,  1.040, -0.040);
    vec4 r = roughness * c0 + c1;
    float a004 = min(r.x * r.x, exp2(-9.28 * NdotV)) * r.x + r.y;
    return vec2(-1.04, 1.04) * a004 + r.zw;
}

float E_GGX(float NdotV, float a) {
    return exp2(-0.68 * a * (1.0 - NdotV) - 0.77 * a);
}

float G_SmithGGX_Correlated(float NdotV, float NdotL, float r) {
    float a2  = r * r;
    float GGXL = NdotV * sqrt((-NdotL * a2 + NdotL) * NdotL + a2);
    float GGXV = NdotL * sqrt((-NdotV * a2 + NdotV) * NdotV + a2);
    return 0.5 / (GGXV + GGXL + 1e-5);
}

vec3 F_Schlick(float cosA, vec3 F0) {
    float x  = clamp(1.0 - cosA, 0.0, 1.0);
    float x2 = x * x;
    return F0 + (1.0 - F0) * (x2 * x2 * x);
}

vec3 F_Schlick_F82(float cosA, vec3 F0, vec3 F82) {
    float x  = clamp(1.0 - cosA, 0.0, 1.0);
    float x2 = x * x; float x5 = x2 * x2 * x; float x7 = x5 * x2;
    float b  = 6.0 * pow(1.0/7.0, 5.0) * (1.0 - 1.0/7.0);
    return F0 + (F82 - F0) * (x5 - b * x7) + (1.0 - F0) * x5;
}

vec3 F_SchlickRoughness(float cosA, vec3 F0, float r) {
    float x = pow(clamp(1.0 - cosA, 0.0, 1.0), 5.0);
    return F0 + (max(vec3(1.0 - r), F0) - F0) * x;
}

float Fd_Burley(float NdotV, float NdotL, float LdotH, float r) {
    float eb  = mix(0.0, 0.5, r);
    float ef  = mix(1.0, 1.0 / 1.51, r);
    float fd90= eb + 2.0 * LdotH * LdotH * r;
    float fdV = 1.0 + (fd90 - 1.0) * pow(clamp(1.0 - NdotV, 0.0, 1.0), 5.0);
    float fdL = 1.0 + (fd90 - 1.0) * pow(clamp(1.0 - NdotL, 0.0, 1.0), 5.0);
    return ef * fdV * fdL * INV_PI;
}

float ClearcoatBRDF(vec3 N, vec3 V, vec3 L, float ccRoughness) {
    vec3  H     = normalize(V + L);
    float NdotH = max(dot(N, H), 0.0);
    float NdotV = max(dot(N, V), 0.001);
    float NdotL = max(dot(N, L), 0.0);
    float VdotH = max(dot(V, H), 0.0);
    if (NdotL <= 0.0) return 0.0;
    float r2 = max(ccRoughness * ccRoughness, 0.04);
    float D  = D_GGX(NdotH, r2);
    float G  = G_SmithGGX_Correlated(NdotV, NdotL, r2);
    float F  = F_Schlick(VdotH, vec3(0.05)).r; // [QUALITY 05] IOR 1.5 F0
    return D * G * F * NdotL;
}

vec3 BRDF(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo,
          float r, float m, vec3 F0) {
    vec3  H     = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0001);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);
    float LdotH = max(dot(L, H), 0.0);
    if (NdotL <= 0.0) return vec3(0.0);

    float a = max(r * r, 0.001);
    float D = D_GGX(NdotH, a);
    float G = G_SmithGGX_Correlated(NdotV, NdotL, a);
    vec3  F = (m > 0.5)
              ? F_Schlick_F82(VdotH, F0, F0 * 0.82)
              : F_Schlick(VdotH, F0);

    vec3  kD = (vec3(1.0) - F) * (1.0 - m);
    float fd  = Fd_Burley(NdotV, NdotL, LdotH, r);
    vec3 spec = D * G * F;
    vec3 diff = kD * albedo * fd;

    // Kulla-Conty multi-scattering
    float Ess  = E_GGX(NdotV, r);
    float Esl  = E_GGX(NdotL, r);
    float ms   = (1.0 - Ess) * (1.0 - Esl) / max(PI * (1.0 - 0.5 * (Ess + Esl)), 1e-5);
    vec3 FAvg  = F0 + (1.0 - F0) / 21.0;
    vec3 msSpec= ms * FAvg * FAvg / (1.0 - FAvg * (1.0 - ms));
    spec      += msSpec * m;

    return (diff + spec) * radiance * NdotL;
}

// ─────────────────────────────────────────────────────────────────────────────
//  ATTENUATION
// ─────────────────────────────────────────────────────────────────────────────
float AttenWindow(float dist, float range) {
    if (range <= 0.0) return 1.0;
    float x = clamp(dist / range, 0.0, 1.0);
    float w = 1.0 - x * x * x * x; w = w * w;
    return w / (dist * dist + 0.01);
}

float SpotAttenuation(vec3 L, vec3 spotDir, float innerCos, float outerCos) {
    float theta = dot(L, -normalize(spotDir));
    float eps   = max(innerCos - outerCos, 0.0001);
    float t     = clamp((theta - outerCos) / eps, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// ─────────────────────────────────────────────────────────────────────────────
//  HBAO+ with bent normal  [STABLE 03] — temporally stable seed
// ─────────────────────────────────────────────────────────────────────────────
float HBAO(vec3 posView, vec3 normView, vec2 screenUV, out vec3 bentNormal) {
    const float RADIUS    = 0.5;
    const int   NUM_DIR   = 4;
    const int   NUM_STEPS = 8;
    vec2 ts = 1.0 / vec2(textureSize(u_depthBuffer, 0));

    // [STABLE 03] Seed: integer pixel + frame index snaps cleanly per frame,
    //             no sub-pixel drift. IGN gives spatially blue-noise distribution.
    vec2 pixelCoord = floor(screenUV * vec2(textureSize(u_depthBuffer, 0)));
    float noise     = IGN(pixelCoord + vec2(u_frameIndex & 7) * 37.0);
    float baseAngle = noise * PI;

    vec3  vN = normalize(normView);
    vec3  T, B;
    DuffTangentFrame(vN, T, B);

    float occlusion = 0.0;
    vec3  bentAcc   = vec3(0.0);

    for (int d = 0; d < NUM_DIR; d++) {
        float dirAngle  = baseAngle + float(d) * (PI / float(NUM_DIR));
        vec2  sliceDir  = vec2(cos(dirAngle), sin(dirAngle));
        float horizonH  = 0.05;
        // [STABLE 09] Per-direction accumulator — normalise before adding
        float dirOcc    = 0.0;

        for (int s = 1; s <= NUM_STEPS; s++) {
            float ss   = float(s) / float(NUM_STEPS);
            vec2  sUV  = screenUV + sliceDir * ss * RADIUS * ts * 8.0;
            if (sUV.x < 0.0 || sUV.x > 1.0 || sUV.y < 0.0 || sUV.y > 1.0) break;
            float sDepth = texture(u_depthBuffer, sUV).r;
            if (sDepth > 0.9999) break;  // sky
            float ndcZ   = sDepth * 2.0 - 1.0;
            float A      = projection[2][2], Bp = projection[3][2];
            float sViewZ = Bp / (ndcZ + A);
            vec2  sNDC   = sUV * 2.0 - 1.0;
            vec3  sPos   = vec3(sNDC.x * (-sViewZ) / projection[0][0],
                                sNDC.y * (-sViewZ) / projection[1][1],
                                sViewZ);
            vec3  hVec   = sPos - posView;
            float len    = length(hVec);
            if (len < 0.001) continue;
            float h   = dot(normalize(hVec), vN);
            float att = 1.0 - clamp(len / RADIUS, 0.0, 1.0);
            if (h > horizonH) {
                float delta   = (h - horizonH) * att * att;
                dirOcc       += delta;
                bentAcc      += normalize(hVec) * delta;
                horizonH      = h;
            }
        }
        // [STABLE 09] Clamp per-direction contribution
        occlusion += clamp(dirOcc, 0.0, 1.0);
    }

    occlusion /= float(NUM_DIR);
    float aoFactor = clamp(1.0 - occlusion * 1.5, 0.0, 1.0);

    if (length(bentAcc) > 0.001)
        bentNormal = normalize(vN - normalize(bentAcc) * occlusion * 0.5);
    else
        bentNormal = vN;

    return aoFactor;
}

// ─────────────────────────────────────────────────────────────────────────────
//  DEPTH RECONSTRUCTION
// ─────────────────────────────────────────────────────────────────────────────
float DepthToViewZ(float d) {
    float A = projection[2][2], B = projection[3][2];
    return B / (d * 2.0 - 1.0 + A);
}
vec3 UVToViewPos(vec2 uv, float depth) {
    float viewZ = DepthToViewZ(depth);
    return vec3((uv * 2.0 - 1.0) * vec2(-viewZ / projection[0][0],
                                         -viewZ / projection[1][1]), viewZ);
}
vec3 ViewToUV(vec3 p) {
    vec4 clip = projection * vec4(p, 1.0);
    if (clip.w <= 0.0) return vec3(-1.0);
    return vec3(clip.xy / clip.w * 0.5 + 0.5, clip.z / clip.w * 0.5 + 0.5);
}

// ─────────────────────────────────────────────────────────────────────────────
//  SSR — 2-level march with stable AABB history clamp  [STABLE 02, STABLE 07]
// ─────────────────────────────────────────────────────────────────────────────
vec4 MarchRay(vec3 rayOriginView, vec3 rayDirView, float thickness) {
    const int   COARSE = 32;
    const int   REFINE = 8;
    float stepSize = 0.06;
    vec3  pos = rayOriginView, prevPos = pos;
    vec3  hitUVZ = vec3(-1.0);

    for (int i = 0; i < COARSE; i++) {
        if (i > 0 && (i & 7) == 0) stepSize *= 1.8;
        prevPos = pos;
        pos    += rayDirView * stepSize;
        vec3 uvz = ViewToUV(pos);
        if (uvz.x < 0.0 || uvz.x > 1.0 || uvz.y < 0.0 || uvz.y > 1.0) break;
        float sD = texture(u_depthBuffer, uvz.xy).r;
        if (uvz.z > sD && (uvz.z - sD) < thickness * 2.0) {
            vec3 lo = prevPos, hi = pos;
            for (int j = 0; j < REFINE; j++) {
                vec3 mid  = (lo + hi) * 0.5;
                vec3 muvz = ViewToUV(mid);
                float msc = texture(u_depthBuffer, muvz.xy).r;
                if (muvz.z > msc) { hi = mid; hitUVZ = muvz; }
                else               lo = mid;
            }
            break;
        }
        if (uvz.z > sD + thickness * 8.0) break;
    }

    if (hitUVZ.x < 0.0) return vec4(0.0);
    vec2 ef = smoothstep(0.0, 0.1, hitUVZ.xy) * (1.0 - smoothstep(0.9, 1.0, hitUVZ.xy));
    float fade = ef.x * ef.y * (1.0 - smoothstep(0.80, 1.0, hitUVZ.z));
    return vec4(texture(ssrBuffer, hitUVZ.xy).rgb, fade);
}

vec3 GGX_IS(float u1, float u2, float r) {
    float a   = r * r;
    float phi = TWO_PI * u1;
    float ct  = sqrt((1.0 - u2) / max(1.0 + (a*a - 1.0)*u2, 1e-5));
    float st  = sqrt(1.0 - ct*ct);
    return vec3(cos(phi)*st, sin(phi)*st, ct);
}

vec3 SSR(vec3 fragPosView, vec3 normalView, float rough, vec3 F0_in, float NdotV_in) {
    float fade = 1.0 - smoothstep(0.0, 0.65, rough);
    if (fade < 0.01) return vec3(0.0);
    vec3 Nv = normalize(normalView);
    vec3 Vv = normalize(-fragPosView);
    // [QUALITY 03] NdotV^2 for physically correct Fresnel-weighted grazing fade
    float vaFade = clamp(dot(Nv, Vv), 0.0, 1.0);
    vaFade       = vaFade * vaFade;
    if (vaFade < 0.01) return vec3(0.0);

    float thickness = mix(0.04, 0.30, rough);
    vec3  T, B;
    DuffTangentFrame(Nv, T, B);
    float n1 = hash(ScreenUV), n2 = hash(ScreenUV + vec2(0.37, 0.15));

    vec3  mirrorDir = reflect(-Vv, Nv);
    vec4  mirrorHit = MarchRay(fragPosView + Nv * 0.025, mirrorDir, thickness);
    vec3  accC      = mirrorHit.rgb * mirrorHit.a;
    float accConf   = mirrorHit.a, accW = 1.0;

    if (rough > 0.03) {
        int RAYS = rough > 0.3 ? 6 : 4;
        for (int i = 0; i < RAYS; i++) {
            float u1  = fract(n1 + float(i)*0.38196601);
            float u2  = fract(n2 + float(i)*0.61803399);
            vec3  Hts = GGX_IS(u1, u2, rough);
            vec3  Hvs = T*Hts.x + B*Hts.y + Nv*Hts.z;
            vec3  Lvs = reflect(-Vv, Hvs);
            if (dot(Lvs, Nv) <= 0.01) continue;
            vec4  hit = MarchRay(fragPosView + Nv*0.025, Lvs, thickness);
            float w   = clamp(dot(Lvs, mirrorDir), 0.0, 1.0) + 0.15;
            accC    += hit.rgb * hit.a * w;
            accConf += hit.a * w;
            accW    += w;
        }
    }

    vec3  ssrCol = accW > 0.0 ? accC / accW : vec3(0.0);
    float conf   = (accW > 0.0 ? accConf / accW : 0.0) * fade * vaFade;

    if (conf > 0.01) {
        float mvpSum = abs(u_prevMVP[0][0]) + abs(u_prevMVP[1][1]) +
                       abs(u_prevMVP[2][2]) + abs(u_prevMVP[3][3]);
        if (mvpSum > 0.001) {
            // [STABLE 06] Use u_invView instead of per-pixel inverse(view)
            vec3 wp   = (u_invView * vec4(fragPosView, 1.0)).xyz;
            vec4 pClip= u_prevMVP * vec4(wp, 1.0);
            if (pClip.w > 0.0) {
                vec2 pUV = pClip.xy / pClip.w * 0.5 + 0.5;
                if (pUV.x >= 0.0 && pUV.x <= 1.0 &&
                    pUV.y >= 0.0 && pUV.y <= 1.0) {
                    vec3 hist = texture(ssrBuffer, pUV).rgb;

                    // [STABLE 07] AABB clamp with variance epsilon to prevent
                    // oscillation on near-uniform colour fields (mirrors, floors)
                    vec3 cMin = ssrCol, cMax = ssrCol;
                    vec2 ts2  = 1.0 / vec2(textureSize(ssrBuffer, 0));
                    for (int ox = -1; ox <= 1; ox++)
                    for (int oy = -1; oy <= 1; oy++) {
                        vec3 n3 = texture(ssrBuffer, ScreenUV + vec2(ox,oy)*ts2).rgb;
                        cMin = min(cMin, n3); cMax = max(cMax, n3);
                    }
                    // Epsilon expand AABB to prevent clamp lock-in
                    vec3 eps = max((cMax - cMin) * 0.1, vec3(0.005));
                    cMin -= eps; cMax += eps;
                    hist    = clamp(hist, cMin, cMax);
                    ssrCol  = mix(ssrCol, hist, 0.25);
                }
            }
        }
    }

    return ssrCol * conf;
}

// ─────────────────────────────────────────────────────────────────────────────
//  SSGI  [STABLE 01, STABLE 08] — pure spatial, no feedback loop
// ─────────────────────────────────────────────────────────────────────────────
vec3 SSGI(vec3 fragPosView, vec3 normalView, vec3 albedo) {
    if (metalness > 0.7) return vec3(0.0);
    vec3 Nv = normalize(normalView);
    vec3 T, B;
    DuffTangentFrame(Nv, T, B);

    const int   GI_RAYS  = 5;
    const float GI_RAD   = 1.2;
    const float GI_THICK = 0.3;
    // [STABLE 08] Noise seed uses integer pixel only — no u_time jitter
    vec2  pixelCoord = floor(ScreenUV * vec2(textureSize(u_depthBuffer, 0)));
    float noise      = hash(pixelCoord * 0.01 + float(u_frameIndex & 3) * vec2(0.317, 0.618));
    float baseA      = noise * TWO_PI;

    vec3  gi = vec3(0.0);
    float w  = 0.0;

    for (int i = 0; i < GI_RAYS; i++) {
        float phi  = baseA + float(i) * (TWO_PI / float(GI_RAYS));
        float cosT = sqrt(float(i+1) / float(GI_RAYS+1));
        float sinT = sqrt(1.0 - cosT*cosT);
        vec3  ray  = normalize(T*(cos(phi)*sinT) + B*(sin(phi)*sinT) + Nv*cosT);

        float stepSize = GI_RAD / 8.0;
        vec3  pos      = fragPosView + Nv * 0.04;
        for (int s = 0; s < 8; s++) {
            pos += ray * stepSize;
            vec3 uvz = ViewToUV(pos);
            if (uvz.x < 0.0||uvz.x > 1.0||uvz.y < 0.0||uvz.y > 1.0) break;
            float sceneD = texture(u_depthBuffer, uvz.xy).r;
            if (sceneD > 0.9999) break;
            float diff = uvz.z - sceneD;
            if (diff > 0.0 && diff < GI_THICK) {
                // [STABLE 01] Read from ssgiBuffer (separate from SSR ping-pong)
                vec3 bounce = hasSSGI == 1
                              ? texture(ssgiBuffer, uvz.xy).rgb
                              : texture(ssrBuffer,  uvz.xy).rgb;
                if (dot(bounce, bounce) < 0.0001) break;
                float atten = 1.0 - float(s) / 8.0; atten *= atten;
                gi += bounce * cosT * atten;
                w  += cosT * atten;
                break;
            }
            if (diff > GI_THICK * 6.0) break;
        }
    }

    if (w < 0.001) return vec3(0.0);
    return (gi / w) * albedo * INV_PI * 0.5;
}

// ─────────────────────────────────────────────────────────────────────────────
//  VOLUMETRIC LIGHT SHAFTS
// ─────────────────────────────────────────────────────────────────────────────
vec3 VolumetricScatter(vec3 worldPos, vec3 lightDir, vec3 lightColor,
                        sampler2D smap, mat4 lsMat, float density) {
    if (density < 0.001) return vec3(0.0);
    const int STEPS = 8;
    vec3  stepVec = -lightDir * (5.0 / float(STEPS));
    vec3  pos     = worldPos;
    float scatter = 0.0;

    for (int i = 0; i < STEPS; i++) {
        pos += stepVec;
        vec4 lsPos = lsMat * vec4(pos, 1.0);
        vec3 p     = lsPos.xyz * 0.5 + 0.5;
        if (p.x < 0.0||p.x > 1.0||p.y < 0.0||p.y > 1.0) break;
        float d    = texture(smap, p.xy).r;
        float inL  = (p.z - 0.001 < d) ? 1.0 : 0.0;
        float cosA = dot(normalize(viewPos - pos), lightDir);
        float mie  = 0.25 + 0.75 * cosA * cosA;
        scatter   += inL * mie * (5.0 / float(STEPS));
    }
    return lightColor * scatter * density * 0.04;
}

// ─────────────────────────────────────────────────────────────────────────────
//  TONE MAPPING
// ─────────────────────────────────────────────────────────────────────────────
vec3 ACES_Filmic(vec3 x) {
    const float a=2.51,b=0.03,c=2.43,d=0.59,e=0.14;
    return clamp((x*(a*x+b))/(x*(c*x+d)+e), 0.0, 1.0);
}

// ─────────────────────────────────────────────────────────────────────────────
//  FILM GRAIN  [STABLE 04] — frame-snapped, pixel-stable, ultra-subtle
// ─────────────────────────────────────────────────────────────────────────────
float FilmGrain(vec2 screenUV) {
    vec2 pixelCoord = floor(screenUV * vec2(textureSize(u_depthBuffer, 0)));
    // [STABLE 04] Snap to integer frame (60fps assumed) — no sub-frame crawl
    float frameSeed = float(u_frameIndex & 15);
    float g = hash(pixelCoord * 0.01 + frameSeed * vec2(0.127, 0.311));
    return (g - 0.5) * 0.003;  // ultra-subtle, 0.003 amplitude
}

// ─────────────────────────────────────────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────────────────────────────────────────
void main() {

    // ── Albedo ────────────────────────────────────────────────────────────────
    vec3  albedo = pow(max(objectColor, vec3(0.0)), vec3(2.2));
    float alpha  = 1.0;

    if (hasTexture == 1) {
        vec4 t = texture(diffuseTexture, TexCoords);
        if (t.a < 0.1) discard;
        alpha  = t.a;
        albedo = pow(t.rgb, vec3(2.2));
    }
    if (u_useVertexColor == 1) {
        albedo *= pow(VertColor.rgb, vec3(2.2));
        alpha  *= VertColor.a;
    }

    // ── Roughness / Metallic / AO ─────────────────────────────────────────────
    float r = roughness, m = metalness, ao = u_ao;
    if (hasRoughMetMap == 1) {
        vec3 rm = texture(roughMetMap, TexCoords).rgb;
        r = rm.r; m = rm.g; ao = rm.b;
    }
    r  = clamp(r,  0.04, 0.99);
    m  = clamp(m,  0.00, 1.00);
    ao = clamp(ao, 0.05, 1.00);

    // ── Normal ────────────────────────────────────────────────────────────────
    vec3 N = normalize(Normal);
    if (hasNormalMap == 1) {
        vec3 nm = texture(normalMap, TexCoords).rgb * 2.0 - 1.0;
        N = normalize(TBN * nm);
    }
    if (hasNormalMap == 1) {
        vec3  dNdx = dFdx(N), dNdy = dFdy(N);
        float var  = dot(dNdx,dNdx) + dot(dNdy,dNdy);
        r = clamp(sqrt(r*r + clamp(var*2.0, 0.0, 0.18)), 0.04, 0.99);
    }

    vec3  V     = normalize(viewPos - FragPos);
    vec3  R     = reflect(-V, N);
    float NdotV = max(dot(N, V), 0.0001);
    vec3  F0    = mix(vec3(0.04), albedo, m);

    int   lightCount = int(header0.x);
    vec3  ambientCol = header0.yzw;
    float ambientInt = header1.x;

    // ── HBAO+ [STABLE 03] ────────────────────────────────────────────────────
    vec3  bentNormalView;
    float hbaoFactor = HBAO(FragPosView, NormalView, ScreenUV, bentNormalView);
    float aoFinal    = ao * hbaoFactor;

    // [STABLE 06] Use u_invView uniform — no per-pixel matrix inverse
    vec3  bentNWorld  = normalize(mat3(u_invView) * bentNormalView);
    float specConeAng = clamp(dot(R, bentNWorld), 0.0, 1.0);
    float specOcc     = clamp(pow(specConeAng, 4.0) + aoFinal * 0.3, 0.0, 1.0);

    // ── Main lighting loop ────────────────────────────────────────────────────
    vec3 Lo         = vec3(0.0);
    vec3 volumetric = vec3(0.0);

    for (int i = 0; i < lightCount && i < MAX_LIGHTS; i++) {
        GPULight lt = lights[i];
        int   ltype = int(lt.position.w);
        vec3  lpos  = lt.position.xyz;
        vec3  ldir  = lt.direction.xyz;
        vec3  lcol  = pow(max(lt.color.xyz, vec3(0.0)), vec3(2.2));
        float lint  = lt.color.w;
        float lrange= lt.attenuation.w;
        float lsize = lt.spotParams.z;
        int   sidx  = int(lt.spotParams.w);

        vec3  L   = vec3(0.0);
        float att = 1.0;
        if (ltype == 2 || ltype == 3) {
            L = normalize(-ldir);
        } else {
            float dist = length(lpos - FragPos);
            L   = normalize(lpos - FragPos);
            att = AttenWindow(dist, lrange);
            if (ltype == 1) att *= SpotAttenuation(L, ldir, lt.spotParams.x, lt.spotParams.y);
        }
        if (att < 0.0001) continue;

        // PCSS Shadow
        float shadow = 0.0;
        if (sidx >= 0 && sidx < MAX_SHADOW_LIGHTS) {
            vec4 lsPos = lightSpaces[sidx] * vec4(FragPos, 1.0);
            bool isP   = (ltype == 1 || ltype == 0);
            shadow = PCSS(u_shadowMap[sidx], lsPos, N, L,
                          lsize > 0.0 ? lsize : 1.0, isP, FragPos);
        }

        // Contact shadow [STABLE 05]
        vec3  LView     = normalize(mat3(view) * L);
        float contactSh = ContactShadow(FragPosView, NormalView, LView) * (1.0 - shadow);
        float lit       = 1.0 - (shadow + contactSh * 0.5) * 0.92;

        vec3 radiance = lcol * lint * att;
        Lo += BRDF(N, V, L, radiance, albedo, r, m, F0) * lit;

        // Volumetric shafts
        if ((ltype == 2 || ltype == 3) && sidx >= 0 && sidx < MAX_SHADOW_LIGHTS) {
            volumetric += VolumetricScatter(FragPosWorld, normalize(ldir),
                                            lcol * lint,
                                            u_shadowMap[sidx],
                                            lightSpaces[sidx], u_fogDensity);
        }

        // Thin SSS wrap
        if (ltype == 2 || ltype == 3) {
            float wrapNL = clamp((dot(N,L)+0.3)/1.3, 0.0, 1.0);
            float thinSSS= pow(wrapNL, 2.0) * (1.0-m) * 0.08;
            Lo += albedo * vec3(1.15,0.55,0.25) * thinSSS * lint * att * lit;
        }

        // Clearcoat
        float clearcoat = 0.0;
        if (m < 0.1 && r < 0.35 && emissive > 1.5)
            clearcoat = clamp((emissive - 1.5) * 0.5, 0.0, 0.3);
        if (clearcoat > 0.001)
            Lo += lcol * lint * att * lit * ClearcoatBRDF(N, V, L, 0.1) * clearcoat;
    }

    // Fallback light
    if (lightCount == 0) {
        vec3 L2 = normalize(vec3(4.0,8.0,5.0) - FragPos);
        Lo += BRDF(N, V, L2, vec3(1.15) * AttenWindow(length(vec3(4,8,5)-FragPos),80.0),
                   albedo, r, m, F0);
        Lo += BRDF(N, V, normalize(vec3(-1,0.5,-1)), vec3(0.06,0.08,0.12),
                   albedo, r, m, F0);
    }

    // ── IBL  [QUALITY 01-04, STABLE 02] ──────────────────────────────────────

    // Fog attenuation factor computed here so IBL is also fogged [QUALITY 04]
    float fogFactor = 1.0;
    if (u_fogDensity > 0.0) {
        float heightA = exp(-max(FragPos.y, 0.0) * u_fogHeightFalloff);
        float fogDist = Depth * u_fogDensity * heightA;
        fogFactor = clamp(exp(-fogDist * fogDist), 0.0, 1.0);
    }

    vec3 Fenv  = F_SchlickRoughness(NdotV, F0, r);
    vec3 kDenv = (vec3(1.0) - Fenv) * (1.0 - m);

    vec3 bentNWorldDiff = normalize(mat3(u_invView) * bentNormalView);
    // [QUALITY 02] Blend two diffuse roughness samples for smoother irradiance
    vec3 irradiance = mix(SampleEnv(bentNWorldDiff, 0.95, 1.0),
                          SampleEnv(bentNWorldDiff, 0.80, 1.0), 0.35) * 1.1;
    vec3 diffIBL    = irradiance * albedo * kDenv;

    vec3 prefilt = SampleEnv(R, r, 1.0);

    // [QUALITY 01] Karis analytic split-sum
    vec2 envBRDF2 = EnvBRDFApprox(NdotV, r);
    vec3 specIBL  = prefilt * (F0 * envBRDF2.x + envBRDF2.y);

    // [QUALITY 06] Multi-scatter compensation applied to IBL specular
    float Ess_ibl = E_GGX(NdotV, r);
    vec3  FAvg    = F0 + (1.0 - F0) / 21.0;
    float ms_ibl  = (1.0 - Ess_ibl) * (1.0 - Ess_ibl)
                    / max(PI * (1.0 - Ess_ibl), 1e-5);
    specIBL      += specIBL * ms_ibl * FAvg / (1.0 - FAvg * ms_ibl) * m;

    specIBL *= specOcc;

    // Multi-bounce second diffuse bounce
    vec3 secondBounce = SampleEnv(R, min(r * 1.5 + 0.3, 0.99), 1.0)
                        * albedo * (1.0 - m) * 0.12;

    float iblScale = hasEnvMap == 1 ? 0.28 : 0.22;
    vec3  ambient  = (diffIBL + specIBL + secondBounce) * iblScale * aoFinal;
    ambient       += albedo * ambientCol * ambientInt * (1.0 - m) * aoFinal;

    // [QUALITY 04] Apply fog to IBL so ambient matches atmospheric depth
    ambient = mix(u_fogColor * iblScale, ambient, fogFactor);

    // ── SSR  [STABLE 02] ──────────────────────────────────────────────────────
    if (hasSSR == 1 && u_ssrStrength > 0.0) {
        vec3  ssrCol  = SSR(FragPosView, NormalView, r, F0, NdotV);
        float ssrW    = u_ssrStrength * (1.0 - r * 0.75);
        vec3  ssrBlend= ssrCol * Fenv * ssrW;

        // [STABLE 02] Safe IBL replacement — never subtract more than available
        float ssrMag  = clamp(length(ssrBlend), 0.0, 1.0);
        vec3  iblSpec  = specIBL * iblScale * aoFinal;
        ambient       -= min(iblSpec * ssrMag * 0.85, iblSpec); // clamped subtraction
        ambient       += ssrBlend;
    }

    // ── SSGI  [STABLE 01, STABLE 08] ─────────────────────────────────────────
    ambient += SSGI(FragPosView, NormalView, albedo) * aoFinal;

    // ── Emissive ──────────────────────────────────────────────────────────────
    vec3 emissiveOut = vec3(0.0);
    if (hasEmissiveMap == 1) {
        emissiveOut = pow(texture(emissiveMap, TexCoords).rgb, vec3(2.2)) * emissive;
    } else if (emissive > 0.0 && m >= 0.1) {
        emissiveOut = albedo * emissive;
    }
    if (length(emissiveOut) > 0.5)
        emissiveOut += SampleEnv(N, 0.8, 1.0) * length(emissiveOut) * 0.08;

    // ── Rim ───────────────────────────────────────────────────────────────────
    float rimF   = pow(1.0 - clamp(NdotV, 0.0, 1.0), 4.0);
    vec3  rimOut = rimF * u_rimColor * u_rimStrength * (1.0 - r * 0.5);

    // ── Combine ───────────────────────────────────────────────────────────────
    vec3 color = ambient + Lo + emissiveOut + rimOut + volumetric;

    // ── Fog — final composite ─────────────────────────────────────────────────
    if (u_fogDensity > 0.0)
        color = mix(u_fogColor, color, fogFactor);

    // ── Vignette ──────────────────────────────────────────────────────────────
    if (u_vignetteStrength > 0.0) {
        vec2  uvc = ScreenUV * 2.0 - 1.0;
        float vd  = length(uvc * vec2(0.85, 1.0));
        color    *= clamp(1.0 - u_vignetteStrength * smoothstep(0.35, 1.35, vd), 0.0, 1.0);
    }

    // ── Film grain [STABLE 04] ────────────────────────────────────────────────
    color += FilmGrain(ScreenUV);

    // ── ACES + sRGB ───────────────────────────────────────────────────────────
    color = ACES_Filmic(color * 1.05);
    color = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));

    FragColor = vec4(color, alpha);
}
)GLSL";


// ─────────────────────────────────────────────────────────────────────────────
//  DEPTH SHADER
// ─────────────────────────────────────────────────────────────────────────────
const char* depthVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aTexCoords;
layout(location=3) in vec3 aTangent;

uniform mat4 model;
uniform mat4 lightSpace;
uniform int  u_perspectiveShadow;

out vec2  vTexCoords;
out float vLinearDepth;

void main() {
    vTexCoords    = aTexCoords;
    vec4 worldPos = model * vec4(aPos, 1.0);
    vec4 lsPos    = lightSpace * worldPos;
    gl_Position   = lsPos;
    vLinearDepth  = (u_perspectiveShadow == 0)
                    ? lsPos.z / lsPos.w * 0.5 + 0.5
                    : lsPos.z / lsPos.w;
}
)GLSL";

const char* depthFS = R"GLSL(
#version 330 core
in vec2  vTexCoords;
in float vLinearDepth;

uniform sampler2D diffuseTexture;
uniform int       hasTexture;
uniform int       u_perspectiveShadow;

void main() {
    if (hasTexture == 1) {
        if (texture(diffuseTexture, vTexCoords).a < 0.5) discard;
    }
}
)GLSL";


// ─────────────────────────────────────────────────────────────────────────────
//  SKY SHADER
// ─────────────────────────────────────────────────────────────────────────────
const char* skyVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
out vec3 TexCoords;
uniform mat4 projection;
uniform mat4 view;
void main() {
    TexCoords   = aPos;
    vec4 pos    = projection * view * vec4(aPos, 1.0);
    gl_Position = pos.xyww;
}
)GLSL";

const char* skyFS = R"GLSL(
#version 330 core
out vec4 FragColor;
in  vec3 TexCoords;

uniform sampler2D skybox;
uniform float     u_skyExposure;
uniform vec3      u_skyTint;

const float PI = 3.14159265359, TWO_PI = 6.28318530718;

vec2 SphereUV(vec3 v) {
    vec3 n = normalize(v);
    return vec2(0.5 + atan(n.z, n.x)/TWO_PI,
                0.5 - asin(clamp(n.y,-0.999,0.999))/PI);
}
vec3 ACES_Filmic(vec3 x) {
    return clamp((x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14), 0.0, 1.0);
}

void main() {
    vec3  color = texture(skybox, SphereUV(TexCoords)).rgb;
    color      *= max(u_skyExposure, 0.01);
    color      *= length(u_skyTint) > 0.0 ? u_skyTint : vec3(1.0);
    float peak  = max(max(color.r,color.g),color.b);
    if (peak > 0.8) color = ACES_Filmic(color);
    color += vec3(0.02,0.04,0.08) * clamp(1.0-abs(normalize(TexCoords).y)*2.0,0.0,1.0)*0.5;
    color  = pow(clamp(color,0.0,1.0), vec3(1.0/2.2));
    FragColor = vec4(color, 1.0);
}
)GLSL";


// ─────────────────────────────────────────────────────────────────────────────
//  SIMPLE / DEBUG SHADER
// ─────────────────────────────────────────────────────────────────────────────
const char* simpleVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 view, projection, model;
void main() { gl_Position = projection * view * model * vec4(aPos,1.0); }
)GLSL";

const char* simpleFS = R"GLSL(
#version 330 core
out vec4 FragColor;
uniform vec3 color;
uniform float alpha;
void main() { FragColor = vec4(color, alpha > 0.0 ? alpha : 1.0); }
)GLSL";


// ─────────────────────────────────────────────────────────────────────────────
//  PREPASS SHADERS
// ─────────────────────────────────────────────────────────────────────────────
const char* prepassVS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aTexCoords;
layout(location=3) in vec3 aTangent;
uniform mat4 model, view, projection;
out vec3 vNormal;
out vec2 vTexCoords;
void main() {
    vec4 wp     = model * vec4(aPos,1.0);
    gl_Position = projection * view * wp;
    vNormal     = normalize(mat3(transpose(inverse(model))) * aNormal);
    vTexCoords  = aTexCoords;
}
)GLSL";

const char* prepassFS = R"GLSL(
#version 330 core
layout(location=0) out vec4 gNormal;
in vec3 vNormal;
in vec2 vTexCoords;
uniform sampler2D diffuseTexture;
uniform int hasTexture;
void main() {
    if (hasTexture == 1 && texture(diffuseTexture, vTexCoords).a < 0.5) discard;
    gNormal = vec4(vNormal * 0.5 + 0.5, 1.0);
}
)GLSL";


// ─────────────────────────────────────────────────────────────────────────────
//  createProgram
// ─────────────────────────────────────────────────────────────────────────────
unsigned int createProgram(const char* vertexSrc, const char* fragmentSrc) {
    auto compile = [](GLenum type, const char* src, const char* label) -> unsigned int {
        unsigned int id = glCreateShader(type);
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);
        int ok; char log[4096];
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            glGetShaderInfoLog(id, 4096, nullptr, log);
            std::cerr << "[SHADER] " << label << " compile error:\n" << log << "\n";
        }
        return id;
    };
    unsigned int vs   = compile(GL_VERTEX_SHADER,   vertexSrc,   "VS");
    unsigned int fs   = compile(GL_FRAGMENT_SHADER,  fragmentSrc, "FS");
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    int ok; char log[4096];
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(prog, 4096, nullptr, log);
        std::cerr << "[SHADER] Link error:\n" << log << "\n";
    }
    glDeleteShader(vs); glDeleteShader(fs);
    return prog;
}