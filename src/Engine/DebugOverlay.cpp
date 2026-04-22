
#ifndef STUPA_GAME_BUILD   // entire file is compiled out for game builds also written by ai this sucks but its just a debug overlay so whatever

#include "DebugOverlay.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <vector>

// =============================================================================
//  Embedded 8×8 bitmap font  (ASCII 0-127)
// =============================================================================
static const unsigned char FONT8x8[128][8] = {
    {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
    {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // SPACE
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, // !
    {0x36,0x36,0x00,0x00,0x00,0x00,0x00,0x00}, // "
    {0x36,0x36,0x7F,0x36,0x7F,0x36,0x36,0x00}, // #
    {0x0C,0x3E,0x03,0x1E,0x30,0x1F,0x0C,0x00}, // $
    {0x00,0x63,0x33,0x18,0x0C,0x66,0x63,0x00}, // %
    {0x1C,0x36,0x1C,0x6E,0x3B,0x33,0x6E,0x00}, // &
    {0x06,0x06,0x03,0x00,0x00,0x00,0x00,0x00}, // '
    {0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0x00}, // (
    {0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0x00}, // )
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, // *
    {0x00,0x0C,0x0C,0x3F,0x0C,0x0C,0x00,0x00}, // +
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x06}, // ,
    {0x00,0x00,0x00,0x3F,0x00,0x00,0x00,0x00}, // -
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x00}, // .
    {0x60,0x30,0x18,0x0C,0x06,0x03,0x01,0x00}, // /
    {0x3E,0x63,0x73,0x7B,0x6F,0x67,0x3E,0x00}, // 0
    {0x0C,0x0E,0x0C,0x0C,0x0C,0x0C,0x3F,0x00}, // 1
    {0x1E,0x33,0x30,0x1C,0x06,0x33,0x3F,0x00}, // 2
    {0x1E,0x33,0x30,0x1C,0x30,0x33,0x1E,0x00}, // 3
    {0x38,0x3C,0x36,0x33,0x7F,0x30,0x78,0x00}, // 4
    {0x3F,0x03,0x1F,0x30,0x30,0x33,0x1E,0x00}, // 5
    {0x1C,0x06,0x03,0x1F,0x33,0x33,0x1E,0x00}, // 6
    {0x3F,0x33,0x30,0x18,0x0C,0x0C,0x0C,0x00}, // 7
    {0x1E,0x33,0x33,0x1E,0x33,0x33,0x1E,0x00}, // 8
    {0x1E,0x33,0x33,0x3E,0x30,0x18,0x0E,0x00}, // 9
    {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x00}, // :
    {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x06}, // ;
    {0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0x00}, // <
    {0x00,0x00,0x3F,0x00,0x00,0x3F,0x00,0x00}, // =
    {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00}, // >
    {0x1E,0x33,0x30,0x18,0x0C,0x00,0x0C,0x00}, // ?
    {0x3E,0x63,0x7B,0x7B,0x7B,0x03,0x1E,0x00}, // @
    {0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0x00}, // A
    {0x3F,0x66,0x66,0x3E,0x66,0x66,0x3F,0x00}, // B
    {0x3C,0x66,0x03,0x03,0x03,0x66,0x3C,0x00}, // C
    {0x1F,0x36,0x66,0x66,0x66,0x36,0x1F,0x00}, // D
    {0x7F,0x46,0x16,0x1E,0x16,0x46,0x7F,0x00}, // E
    {0x7F,0x46,0x16,0x1E,0x16,0x06,0x0F,0x00}, // F
    {0x3C,0x66,0x03,0x03,0x73,0x66,0x7C,0x00}, // G
    {0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0x00}, // H
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // I
    {0x78,0x30,0x30,0x30,0x33,0x33,0x1E,0x00}, // J
    {0x67,0x66,0x36,0x1E,0x36,0x66,0x67,0x00}, // K
    {0x0F,0x06,0x06,0x06,0x46,0x66,0x7F,0x00}, // L
    {0x63,0x77,0x7F,0x7F,0x6B,0x63,0x63,0x00}, // M
    {0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0x00}, // N
    {0x1C,0x36,0x63,0x63,0x63,0x36,0x1C,0x00}, // O
    {0x3F,0x66,0x66,0x3E,0x06,0x06,0x0F,0x00}, // P
    {0x1E,0x33,0x33,0x33,0x3B,0x1E,0x38,0x00}, // Q
    {0x3F,0x66,0x66,0x3E,0x36,0x66,0x67,0x00}, // R
    {0x1E,0x33,0x07,0x0E,0x38,0x33,0x1E,0x00}, // S
    {0x3F,0x2D,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // T
    {0x33,0x33,0x33,0x33,0x33,0x33,0x3F,0x00}, // U
    {0x33,0x33,0x33,0x33,0x33,0x1E,0x0C,0x00}, // V
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // W
    {0x63,0x63,0x36,0x1C,0x1C,0x36,0x63,0x00}, // X
    {0x33,0x33,0x33,0x1E,0x0C,0x0C,0x1E,0x00}, // Y
    {0x7F,0x63,0x31,0x18,0x4C,0x66,0x7F,0x00}, // Z
    {0x1E,0x06,0x06,0x06,0x06,0x06,0x1E,0x00}, // [
    {0x03,0x06,0x0C,0x18,0x30,0x60,0x40,0x00}, // backslash
    {0x1E,0x18,0x18,0x18,0x18,0x18,0x1E,0x00}, // ]
    {0x08,0x1C,0x36,0x63,0x00,0x00,0x00,0x00}, // ^
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, // _
    {0x0C,0x0C,0x18,0x00,0x00,0x00,0x00,0x00}, // `
    {0x00,0x00,0x1E,0x30,0x3E,0x33,0x6E,0x00}, // a
    {0x07,0x06,0x06,0x3E,0x66,0x66,0x3B,0x00}, // b
    {0x00,0x00,0x1E,0x33,0x03,0x33,0x1E,0x00}, // c
    {0x38,0x30,0x30,0x3e,0x33,0x33,0x6E,0x00}, // d
    {0x00,0x00,0x1E,0x33,0x3f,0x03,0x1E,0x00}, // e
    {0x1C,0x36,0x06,0x0f,0x06,0x06,0x0F,0x00}, // f
    {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x1F}, // g
    {0x07,0x06,0x36,0x6E,0x66,0x66,0x67,0x00}, // h
    {0x0C,0x00,0x0E,0x0C,0x0C,0x0C,0x1E,0x00}, // i
    {0x30,0x00,0x30,0x30,0x30,0x33,0x33,0x1E}, // j
    {0x07,0x06,0x66,0x36,0x1E,0x36,0x67,0x00}, // k
    {0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // l
    {0x00,0x00,0x33,0x7F,0x7F,0x6B,0x63,0x00}, // m
    {0x00,0x00,0x1F,0x33,0x33,0x33,0x33,0x00}, // n
    {0x00,0x00,0x1E,0x33,0x33,0x33,0x1E,0x00}, // o
    {0x00,0x00,0x3B,0x66,0x66,0x3E,0x06,0x0F}, // p
    {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x78}, // q
    {0x00,0x00,0x3B,0x6E,0x66,0x06,0x0F,0x00}, // r
    {0x00,0x00,0x3E,0x03,0x1E,0x30,0x1F,0x00}, // s
    {0x08,0x0C,0x3E,0x0C,0x0C,0x2C,0x18,0x00}, // t
    {0x00,0x00,0x33,0x33,0x33,0x33,0x6E,0x00}, // u
    {0x00,0x00,0x33,0x33,0x33,0x1E,0x0C,0x00}, // v
    {0x00,0x00,0x63,0x6B,0x7F,0x7F,0x36,0x00}, // w
    {0x00,0x00,0x63,0x36,0x1C,0x36,0x63,0x00}, // x
    {0x00,0x00,0x33,0x33,0x33,0x3E,0x30,0x1F}, // y
    {0x00,0x00,0x3F,0x19,0x0C,0x26,0x3F,0x00}, // z
    {0x38,0x0C,0x0C,0x07,0x0C,0x0C,0x38,0x00}, // {
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, // |
    {0x07,0x0C,0x0C,0x38,0x0C,0x0C,0x07,0x00}, // }
    {0x6E,0x3B,0x00,0x00,0x00,0x00,0x00,0x00}, // ~
    {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF},  // DEL
};

// =============================================================================
//  Shaders
//
//  LINE_VERT: negates Y so world lines match the FBO's flipped orientation.
//  TEXT_FRAG: double-flips UVs to correct glyph orientation in the flipped FBO.
//  QUAD_VERT / TEXT_VERT: plain ortho, no flipping needed (quad geometry
//              is already authored in screen-space with Y-from-bottom).
// =============================================================================
static const char* LINE_VERT = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aColor;
uniform mat4 uVP;
out vec3 vColor;
void main(){
    gl_Position = uVP * vec4(aPos, 1.0);  // NO y-flip
    vColor = aColor;
}
)";

static const char* LINE_FRAG = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main(){ FragColor = vec4(vColor, 1.0); }
)";

static const char* QUAD_VERT = R"(
#version 330 core
layout(location=0) in vec2 aPos;
uniform mat4 uOrtho;
void main(){
    gl_Position = uOrtho * vec4(aPos, 0.0, 1.0);
}
)";

static const char* QUAD_FRAG = R"(
#version 330 core
uniform vec4 uColor;
out vec4 FragColor;
void main(){ FragColor = uColor; }
)";

static const char* TEXT_VERT = R"(
#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUV;
uniform mat4 uOrtho;
out vec2 vUV;
void main(){
    gl_Position = uOrtho * vec4(aPos, 0.0, 1.0);
    vUV = aUV;
}
)";

// Double UV-flip corrects glyph orientation inside the FBO that is displayed
// upside-down by ImGui::Image(). Do not remove either flip.
static const char* TEXT_FRAG = R"(
#version 330 core
in vec2 vUV;
uniform sampler2D uFont;
uniform vec3 uColor;
out vec4 FragColor;
void main(){
    float a = texture(uFont, vUV).r;  // NO flip
    if(a < 0.1) discard;
    FragColor = vec4(uColor, a);
}
)";

// =============================================================================
//  Singleton
// =============================================================================
DebugOverlay& DebugOverlay::Get() {
    static DebugOverlay inst;
    return inst;
}

// =============================================================================
//  Lifecycle
// =============================================================================
unsigned int DebugOverlay::CompileShader(const char* vert, const char* frag) {
    auto compile = [](GLenum type, const char* src) -> unsigned int {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        return s;
    };
    unsigned int v = compile(GL_VERTEX_SHADER,   vert);
    unsigned int f = compile(GL_FRAGMENT_SHADER, frag);
    unsigned int p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

void DebugOverlay::BuildBitmapFont() {
    const int COLS = 16, ROWS = 8;
    const int AW = COLS * 8, AH = ROWS * 8;
    std::vector<unsigned char> atlas(AW * AH, 0);
    for (int c = 0; c < 128; c++) {
        int cx = (c % COLS) * 8;
        int cy = (c / COLS) * 8;
        for (int row = 0; row < 8; row++) {
            unsigned char bits = FONT8x8[c][row];
            for (int col = 0; col < 8; col++)
                if (bits & (0x80 >> col))
                    atlas[(cy + row) * AW + (cx + col)] = 255;
        }
    }
    glGenTextures(1, &m_fontTex);
    glBindTexture(GL_TEXTURE_2D, m_fontTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, AW, AH, 0, GL_RED, GL_UNSIGNED_BYTE, atlas.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void DebugOverlay::BuildQuadBuffers() {
    // Unit quad [0,1]×[0,1] — model matrix scales/translates it
    float verts[] = { 0,0, 1,0, 1,1, 0,0, 1,1, 0,1 };
    glGenVertexArrays(1, &m_quadVAO); glGenBuffers(1, &m_quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, false, 8, 0);
    glBindVertexArray(0);
}

void DebugOverlay::BuildLineBuffers() {
    glGenVertexArrays(1, &m_lineVAO); glGenBuffers(1, &m_lineVBO);
    glBindVertexArray(m_lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_lineVBO);
    // Pre-allocate for up to 4096 line segments
    glBufferData(GL_ARRAY_BUFFER, 4096 * sizeof(float) * 6 * 2, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, false, sizeof(float) * 6, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, false, sizeof(float) * 6, (void*)(sizeof(float) * 3));
    glBindVertexArray(0);
}

void DebugOverlay::Init(int w, int h) {
    m_screenW = w; m_screenH = h;
    m_lineShader = CompileShader(LINE_VERT, LINE_FRAG);
    m_quadShader = CompileShader(QUAD_VERT, QUAD_FRAG);
    m_textShader = CompileShader(TEXT_VERT, TEXT_FRAG);
    BuildBitmapFont();
    BuildQuadBuffers();
    BuildLineBuffers();

    glGenVertexArrays(1, &m_textVAO);
    glGenBuffers(1, &m_textVBO);
    glBindVertexArray(m_textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_textVBO);
    glBufferData(GL_ARRAY_BUFFER, 2048 * 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glBindVertexArray(0);
}

void DebugOverlay::Shutdown() {
    glDeleteVertexArrays(1, &m_lineVAO); glDeleteBuffers(1, &m_lineVBO);
    glDeleteVertexArrays(1, &m_quadVAO); glDeleteBuffers(1, &m_quadVBO);
    glDeleteVertexArrays(1, &m_textVAO); glDeleteBuffers(1, &m_textVBO);
    glDeleteProgram(m_lineShader);
    glDeleteProgram(m_quadShader);
    glDeleteProgram(m_textShader);
    glDeleteTextures(1, &m_fontTex);
}

void DebugOverlay::SetScreenSize(int w, int h) { m_screenW = w; m_screenH = h; }

// =============================================================================
//  BeginFrame — tick timers, smooth FPS, clear transient state
// =============================================================================
void DebugOverlay::BeginFrame(float dt, const glm::mat4& view, const glm::mat4& proj) {
    if (dt <= 0.f) dt = 0.016f;
    dt = std::min(dt, 0.5f);
    m_deltaTime = dt;
    m_view = view; m_proj = proj;

    float fps = 1.f / dt;
    m_fpsSmooth += (fps - m_fpsSmooth) * 0.1f;

    auto tick = [&](auto& vec) {
        for (auto& e : vec) e.duration -= dt;
        vec.erase(std::remove_if(vec.begin(), vec.end(),
            [](const auto& e){ return e.duration <= 0.f; }), vec.end());
    };
    tick(m_lines);
    tick(m_boxes);
    tick(m_labels);
    m_entityColumn.clear();
}

// =============================================================================
//  Add primitives
// =============================================================================
void DebugOverlay::AddLine(glm::vec3 a, glm::vec3 b, glm::vec3 col, float dur) {
    constexpr size_t MAX = 2048;
    if (m_lines.size() >= MAX)
        m_lines.erase(m_lines.begin(), m_lines.begin() + (m_lines.size() - MAX + 1));
    m_lines.push_back({a, b, col, dur <= 0.f ? 0.1f : dur});
}

void DebugOverlay::AddRaycast(glm::vec3 from, glm::vec3 to, bool hit) {
    AddLine(from, to, hit ? glm::vec3(1,0,0) : glm::vec3(0,1,0));
}

void DebugOverlay::AddVelocity(glm::vec3 origin, glm::vec3 vel) {
    AddLine(origin, origin + vel, {0.5f, 0.f, 1.f});
}

void DebugOverlay::AddPathLine(glm::vec3 a, glm::vec3 b) {
    AddLine(a, b, {1,1,0});
}

void DebugOverlay::AddAABB(glm::vec3 c, glm::vec3 e, glm::vec3 col, float dur) {
    constexpr size_t MAX = 1024;
    if (m_boxes.size() >= MAX)
        m_boxes.erase(m_boxes.begin(), m_boxes.begin() + (m_boxes.size() - MAX + 1));
    m_boxes.push_back({c, e, col, dur <= 0.f ? 0.1f : dur});
}

void DebugOverlay::AddLabel(glm::vec3 pos, const std::string& text, glm::vec3 col, float dur) {
    m_labels.push_back({pos, text, col, dur <= 0.f ? 0.1f : dur});
    if (showEntityInfo) m_entityColumn.push_back({text, col});
}

// ------------------------------------------------------------------
//  NEW: Higher-level helpers
// ------------------------------------------------------------------

// Draws collider AABB in world space.
// Yellow = solid collider, Cyan = trigger
void DebugOverlay::AddColliderBox(glm::vec3 worldPos, glm::vec3 extents,
                                   glm::vec3 offset, bool isTrigger, float dur) {
    glm::vec3 col = isTrigger ? glm::vec3(0.0f, 0.9f, 1.0f)   // cyan for triggers
                              : glm::vec3(0.9f, 0.9f, 0.1f);  // yellow for solid
    AddAABB(worldPos + offset, extents, col, dur);
}

// Draws a velocity vector as a line + small arrowhead cross
void DebugOverlay::AddVelocityVector(glm::vec3 origin, glm::vec3 vel, float scale) {
    if (glm::length(vel) < 0.001f) return;

    glm::vec3 end = origin + vel * scale;
    glm::vec3 col = {0.3f, 0.7f, 1.0f};  // light blue

    // Main shaft
    AddLine(origin, end, col);

    // Arrowhead: two short lines perpendicular to velocity
    glm::vec3 dir = glm::normalize(vel);

    // Build a perpendicular vector (avoid degenerate cross product)
    glm::vec3 up = (fabsf(dir.y) < 0.9f) ? glm::vec3(0,1,0) : glm::vec3(1,0,0);
    glm::vec3 perp1 = glm::normalize(glm::cross(dir, up));
    glm::vec3 perp2 = glm::cross(dir, perp1);

    float arrowLen = glm::length(vel) * scale * 0.15f;
    arrowLen = std::min(arrowLen, 0.4f);  // cap arrow size

    glm::vec3 base = end - dir * arrowLen;
    AddLine(end, base + perp1 * arrowLen, col);
    AddLine(end, base - perp1 * arrowLen, col);
    AddLine(end, base + perp2 * arrowLen, col);
    AddLine(end, base - perp2 * arrowLen, col);
}

// =============================================================================
//  WorldToScreen
//  Returns true + fills screen if the point is in front of the camera.
//  screen.y is "pixels from bottom" (matches ortho convention).
// =============================================================================
bool DebugOverlay::WorldToScreen(glm::vec3 world, glm::vec2& screen) {
    glm::vec4 clip = m_proj * m_view * glm::vec4(world, 1.f);
    if (clip.w <= 0.f) return false;
    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    if (ndc.x < -1 || ndc.x > 1 || ndc.y < -1 || ndc.y > 1) return false;

    screen.x =  (ndc.x * 0.5f + 0.5f) * m_screenW;
    // NDC y=+1 → top of screen. In FBO coords (Y-from-bottom), top = m_screenH.
    // But our FBO is displayed flipped, so we invert: ndc.y=+1 → y=0 (bottom).
    screen.y = (1.f - (ndc.y * 0.5f + 0.5f)) * m_screenH;
    return true;
}

// =============================================================================
//  DrawFilledRect
//  x, y  = pixels from bottom-left of screen (matches ortho)
//  w, h  = size in pixels
//
//  The unit quad [0,1]×[0,1] is translated and scaled by the model matrix.
// =============================================================================
void DebugOverlay::DrawFilledRect(float x, float y, float w, float h, glm::vec4 col) {
    glm::mat4 ortho = glm::ortho(0.f, (float)m_screenW, 0.f, (float)m_screenH);
    glm::mat4 model = glm::translate(glm::mat4(1), {x, y, 0})
                    * glm::scale(glm::mat4(1), {w, h, 1});
    glUseProgram(m_quadShader);
    glUniformMatrix4fv(glGetUniformLocation(m_quadShader, "uOrtho"), 1, false,
                       glm::value_ptr(ortho * model));
    glUniform4fv(glGetUniformLocation(m_quadShader, "uColor"), 1, glm::value_ptr(col));
    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

// =============================================================================
//  DrawText2D
//  x, y = pixels from bottom-left of screen.
//  Characters are drawn left-to-right; Y increases upward (ortho convention).
// =============================================================================
void DebugOverlay::DrawText2D(float x, float y, const std::string& text,
                               glm::vec3 col, float scale) {
    if (text.empty()) return;

    glm::mat4 ortho = glm::ortho(0.f, (float)m_screenW, 0.f, (float)m_screenH);

    glUseProgram(m_textShader);
    glUniform3fv(glGetUniformLocation(m_textShader, "uColor"), 1, glm::value_ptr(col));
    glUniform1i(glGetUniformLocation(m_textShader, "uFont"), 0);
    glUniformMatrix4fv(glGetUniformLocation(m_textShader, "uOrtho"), 1, false,
                       glm::value_ptr(ortho));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_fontTex);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const float CW = 8 * scale, CH = 8 * scale;
    const int   ATLAS_COLS = 16;
    const float AW = 128.f, AH = 64.f;

    struct V2UV { float x, y, u, v; };
    std::vector<V2UV> verts;
    verts.reserve(text.size() * 6);

    float cx = x;
    for (char ch : text) {
        int ci = (unsigned char)ch & 0x7F;
        float tx = (ci % ATLAS_COLS) * 8.f / AW;
        float ty = (ci / ATLAS_COLS) * 8.f / AH;
        float tw = 8.f / AW, th = 8.f / AH;
        float x0 = cx, y0 = y, x1 = cx + CW, y1 = y + CH;
verts.push_back({x0, y0, tx,      ty + th });  // UV y flipped
verts.push_back({x1, y0, tx + tw, ty + th });
verts.push_back({x1, y1, tx + tw, ty      });
verts.push_back({x0, y0, tx,      ty + th });
verts.push_back({x1, y1, tx + tw, ty      });
verts.push_back({x0, y1, tx,      ty      });
        cx += CW;
    }

    // Use a temporary VAO/VBO so we don't stomp m_textVAO state
    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(V2UV), verts.data(), GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, false, sizeof(V2UV), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, false, sizeof(V2UV), (void*)(2 * sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts.size());
    glBindVertexArray(0);
    glDeleteVertexArrays(1, &vao); glDeleteBuffers(1, &vbo);
    glDisable(GL_BLEND);
}

// =============================================================================
//  RenderHUDBar
//
//  The HUD bar sits at the TOP of the visual display (which is the BOTTOM of
//  the FBO, because the FBO is flipped when displayed by ImGui::Image).
//
//  "Top of visual display" = bottom of FBO = Y=0 in our ortho.
//  Bar height = HUD_H pixels. Text sits centred vertically inside that band.
// =============================================================================
void DebugOverlay::RenderHUDBar() {
    if (!showHUD) return;

    const float HUD_H = 28.f;
    const float BAR_Y = 0.f;       // bottom of FBO = visually at top
    const float SCALE = 1.5f;
    const float CH    = 8 * SCALE;
    const float TEXT_Y = BAR_Y + (HUD_H - CH) * 0.5f;
    const float PAD   = 6.f;

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    DrawFilledRect(0, BAR_Y, (float)m_screenW, HUD_H, {0.f, 0.f, 0.f, 0.78f});
    glDisable(GL_BLEND);

    glm::vec3 fpsCol = m_fpsSmooth >= 55 ? glm::vec3(0.2f, 1.f, 0.2f)
                     : m_fpsSmooth >= 30 ? glm::vec3(1.f, 0.9f, 0.1f)
                                         : glm::vec3(1.f, 0.2f, 0.2f);

    const char* rendStr = (const char*)glGetString(GL_RENDERER);
    std::string gpu = gpuOverride.empty() ? (rendStr ? rendStr : "Unknown") : gpuOverride;
    if (gpu.size() > 34) gpu = gpu.substr(0, 34);

    GLint totalKB = 0, availKB = 0;
    glGetIntegerv(0x9048, &totalKB);
    glGetIntegerv(0x9049, &availKB);
    int usedMB  = (totalKB - availKB) / 1024;
    int totalMB = totalKB / 1024;

    char buf[256];
    float curX = PAD;

    snprintf(buf, sizeof(buf), "FPS:%.0f", m_fpsSmooth);
    DrawText2D(curX, TEXT_Y, buf, fpsCol, SCALE);
    curX += strlen(buf) * 8 * SCALE + PAD * 2;

    snprintf(buf, sizeof(buf), "%.2fms", m_deltaTime * 1000.f);
    DrawText2D(curX, TEXT_Y, buf, {0.75f, 0.75f, 0.75f}, SCALE);
    curX += strlen(buf) * 8 * SCALE + PAD * 2;

    DrawText2D(curX, TEXT_Y, "|", {0.35f, 0.35f, 0.35f}, SCALE);
    curX += 8 * SCALE + PAD;

    snprintf(buf, sizeof(buf), "GPU:%s", gpu.c_str());
    DrawText2D(curX, TEXT_Y, buf, {0.4f, 0.9f, 1.f}, SCALE);
    curX += strlen(buf) * 8 * SCALE + PAD * 2;

    if (totalMB > 0) {
        snprintf(buf, sizeof(buf), "VRAM:%d/%dMB", usedMB, totalMB);
        DrawText2D(curX, TEXT_Y, buf, {0.6f, 1.f, 0.6f}, SCALE);
        curX += strlen(buf) * 8 * SCALE + PAD * 2;
    }

    DrawText2D(curX, TEXT_Y, "|", {0.35f, 0.35f, 0.35f}, SCALE);
    curX += 8 * SCALE + PAD;

    snprintf(buf, sizeof(buf), "%dx%d", m_screenW, m_screenH);
    DrawText2D(curX, TEXT_Y, buf, {0.9f, 0.9f, 0.5f}, SCALE);

    // Right-aligned primitive counts
    snprintf(buf, sizeof(buf), "Lines:%d Boxes:%d Labels:%d",
             (int)m_lines.size(), (int)m_boxes.size(), (int)m_labels.size());
    float rw = strlen(buf) * 8 * SCALE;
    DrawText2D(m_screenW - rw - PAD, TEXT_Y, buf, {0.5f, 0.5f, 0.5f}, SCALE);
}

// =============================================================================
//  RenderLines — world-space line batch
// =============================================================================
void DebugOverlay::RenderLines() {
    if (!showLines || m_lines.empty()) return;

    std::vector<float> vdata;
    vdata.reserve(m_lines.size() * 12);
    for (auto& l : m_lines) {
        vdata.insert(vdata.end(), {l.start.x, l.start.y, l.start.z,
                                   l.color.r, l.color.g, l.color.b});
        vdata.insert(vdata.end(), {l.end.x,   l.end.y,   l.end.z,
                                   l.color.r, l.color.g, l.color.b});
    }

    glBindVertexArray(m_lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_lineVBO);
    glBufferData(GL_ARRAY_BUFFER, vdata.size() * sizeof(float), vdata.data(), GL_DYNAMIC_DRAW);

    glm::mat4 VP = m_proj * m_view;
    glUseProgram(m_lineShader);
    glUniformMatrix4fv(glGetUniformLocation(m_lineShader, "uVP"), 1, false, glm::value_ptr(VP));
    glLineWidth(2.f);
    glDrawArrays(GL_LINES, 0, (GLsizei)(m_lines.size() * 2));
    glBindVertexArray(0);
}

// =============================================================================
//  RenderBoxes — world-space AABB wireframes, drawn as 12 line segments
// =============================================================================
void DebugOverlay::RenderBoxes() {
    if (!showBoxes || m_boxes.empty()) return;

    std::vector<float> vdata;
    vdata.reserve(m_boxes.size() * 12 * 2 * 6);

    auto pushSeg = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c) {
        vdata.insert(vdata.end(), {a.x,a.y,a.z, c.r,c.g,c.b,
                                   b.x,b.y,b.z, c.r,c.g,c.b});
    };

    for (auto& box : m_boxes) {
        glm::vec3 mn = box.center - box.extents;
        glm::vec3 mx = box.center + box.extents;
        glm::vec3 c  = box.color;
        // Bottom face
        pushSeg({mn.x,mn.y,mn.z}, {mx.x,mn.y,mn.z}, c);
        pushSeg({mx.x,mn.y,mn.z}, {mx.x,mn.y,mx.z}, c);
        pushSeg({mx.x,mn.y,mx.z}, {mn.x,mn.y,mx.z}, c);
        pushSeg({mn.x,mn.y,mx.z}, {mn.x,mn.y,mn.z}, c);
        // Top face
        pushSeg({mn.x,mx.y,mn.z}, {mx.x,mx.y,mn.z}, c);
        pushSeg({mx.x,mx.y,mn.z}, {mx.x,mx.y,mx.z}, c);
        pushSeg({mx.x,mx.y,mx.z}, {mn.x,mx.y,mx.z}, c);
        pushSeg({mn.x,mx.y,mx.z}, {mn.x,mx.y,mn.z}, c);
        // Vertical pillars
        pushSeg({mn.x,mn.y,mn.z}, {mn.x,mx.y,mn.z}, c);
        pushSeg({mx.x,mn.y,mn.z}, {mx.x,mx.y,mn.z}, c);
        pushSeg({mx.x,mn.y,mx.z}, {mx.x,mx.y,mx.z}, c);
        pushSeg({mn.x,mn.y,mx.z}, {mn.x,mx.y,mx.z}, c);
    }

    glBindVertexArray(m_lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_lineVBO);
    glBufferData(GL_ARRAY_BUFFER, vdata.size() * sizeof(float), vdata.data(), GL_DYNAMIC_DRAW);

    glm::mat4 VP = m_proj * m_view;
    glUseProgram(m_lineShader);
    glUniformMatrix4fv(glGetUniformLocation(m_lineShader, "uVP"), 1, false, glm::value_ptr(VP));
    glLineWidth(1.5f);
    glDrawArrays(GL_LINES, 0, (GLsizei)(vdata.size() / 6));
    glBindVertexArray(0);
}

// =============================================================================
//  RenderLabels — project world labels to screen and draw 2-D text
// =============================================================================
void DebugOverlay::RenderLabels() {
    if (!showLabels || m_labels.empty()) return;

    for (auto& lbl : m_labels) {
        glm::vec2 screen;
        if (!WorldToScreen(lbl.worldPos, screen)) continue;

        // screen.y is already "pixels from bottom" (see WorldToScreen)
        // Offset the label slightly above the projected point
        float ty = screen.y + 4.f;
        float tx = screen.x;

        // Background pill
        float tw = lbl.text.size() * 8 * 1.25f;
        float th = 8 * 1.25f + 4.f;
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        DrawFilledRect(tx - 2.f, ty - 2.f, tw + 4.f, th, {0.f, 0.f, 0.f, 0.6f});
        glDisable(GL_BLEND);

        DrawText2D(tx, ty, lbl.text, lbl.color, 1.25f);
    }
}

// =============================================================================
//  RenderEntityInfoColumn
//
//  Sits at the BOTTOM-LEFT of the visual display.
//  In FBO coordinates (Y-from-bottom) that is NEAR THE TOP of the FBO, since
//  the FBO is displayed flipped.
//
//  Visual "bottom-left" = FBO top-left
//   → Y from bottom of FBO ≈ (m_screenH - HUD_H - bgH) to (m_screenH - HUD_H)
//
//  Lines are drawn bottom-up so the first entry is at the visual bottom of
//  the column (closest to the HUD bar).
// =============================================================================
void DebugOverlay::RenderEntityInfoColumn() {
    if (!showEntityInfo) return;

    const float SCALE  = 1.5f;
    const float LINE_H = 14.f;
    const float COL_W  = 490.f;
    const float HUD_H  = 28.f;
    const float PAD_X  = 8.f;

    struct Line { std::string text; glm::vec3 color; };
    std::vector<Line> allLines;

    allLines.push_back({"-- STUPA ENGINE DEBUG --", {0.4f, 0.9f, 1.f}});

    char buf[256];
    snprintf(buf, sizeof(buf), "Entities:%d  Lines:%d  Boxes:%d",
             (int)m_entityColumn.size(), (int)m_lines.size(), (int)m_boxes.size());
    allLines.push_back({buf, {0.65f, 0.65f, 0.65f}});

    glm::vec3 fpsCol = m_fpsSmooth >= 55 ? glm::vec3(0.2f,1.f,0.2f)
                     : m_fpsSmooth >= 30 ? glm::vec3(1.f,0.9f,0.1f)
                                         : glm::vec3(1.f,0.2f,0.2f);
    snprintf(buf, sizeof(buf), "FPS:%.0f  dt:%.2fms", m_fpsSmooth, m_deltaTime * 1000.f);
    allLines.push_back({buf, fpsCol});
    allLines.push_back({"-----------------------------", {0.28f, 0.28f, 0.28f}});

    for (auto& e : m_entityColumn)
        allLines.push_back({e.text, e.color});

    // ---------- position in FBO space ----------
    // The column must appear visually at bottom-left of the viewport.
    // FBO is flipped → visual bottom = FBO top = Y near m_screenH.
    // Below HUD bar (visually), in FBO that is just above Y=0:
    //   column bottom edge (FBO) = HUD_H + 2
    //   column grows upward in FBO (= downward visually)

    int maxLines = (int)((m_screenH - HUD_H - 8.f) / LINE_H);
    int count    = std::min((int)allLines.size(), maxLines);
    float bgH    = count * LINE_H + 6.f;
    float bgY    = HUD_H + 2.f;   // just above the HUD bar in FBO Y

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    DrawFilledRect(PAD_X - 2.f, bgY, COL_W, bgH, {0.f, 0.f, 0.f, 0.55f});
    glDisable(GL_BLEND);

    float cy = bgY + 3.f;
    for (int i = 0; i < count; i++) {
        if (!allLines[i].text.empty())
            DrawText2D(PAD_X, cy, allLines[i].text, allLines[i].color, SCALE);
        cy += LINE_H;
    }
}

// =============================================================================
//  Render — master entry point, called after scene draw, inside viewport FBO
// =============================================================================
void DebugOverlay::Render() {
    // Save GL state
    GLint prevProg;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
    GLboolean depthWasOn = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blendWasOn = glIsEnabled(GL_BLEND);

    glDisable(GL_DEPTH_TEST);

    // World-space passes (use view/proj + LINE_VERT y-flip)
    RenderLines();
    RenderBoxes();
    RenderLabels();

    // Screen-space passes (ortho, no depth)
    if (isEditorPlayMode) {
        RenderEntityInfoColumn();
    }
    RenderHUDBar();

    // Restore GL state
    if (depthWasOn) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (blendWasOn) glEnable(GL_BLEND);      else glDisable(GL_BLEND);
    glUseProgram(prevProg);
}

#endif // !STUPA_GAME_BUILD