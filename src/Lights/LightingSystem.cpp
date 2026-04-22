

#include "LightingSystem.h"
#include "components.h"
#include "LightComponent.h"
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glad/glad.h>
#include <algorithm>
#include <cstring>

static constexpr GLuint LIGHT_UBO_BINDING    = 1;
static constexpr int    SHADOW_TEX_UNIT_BASE = 6;   // slots 6-9

//init
void LightingSystem::Init() {
    m_shadowMaps.resize(MAX_SHADOW_LIGHTS);
    m_lightSpaceMatrices.resize(MAX_SHADOW_LIGHTS, glm::mat4(1.0f));

    for (auto& sm : m_shadowMaps)
        sm.Init(2048);  // 2K shadow maps
    GLsizeiptr headerSize = 3 * sizeof(glm::vec4);
    GLsizeiptr matSize    = MAX_SHADOW_LIGHTS * sizeof(glm::mat4);
    GLsizeiptr lightSize  = MAX_LIGHTS * sizeof(GPULight);

    glGenBuffers(1, &m_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, m_ubo);
    glBufferData(GL_UNIFORM_BUFFER, headerSize + matSize + lightSize,
                 nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, LIGHT_UBO_BINDING, m_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
//shitdown yeah not shutdown because we want to keep the lights alive for the next scene
void LightingSystem::Shutdown() {
    for (auto& sm : m_shadowMaps)
        sm.Destroy();
    if (m_ubo) {
        glDeleteBuffers(1, &m_ubo);
        m_ubo = 0;
    }
}
//update
void LightingSystem::Update(entt::registry& registry) {
    m_gpuLights.clear();
    m_shadowCasters.clear();

    // from removed lights never corrupts shadow lookups.
    for (int i = 0; i < MAX_SHADOW_LIGHTS; i++)
        m_lightSpaceMatrices[i] = glm::mat4(1.0f);

    int shadowIdx = 0;

    auto view = registry.view<Transform, LightComponent>();
    for (auto e : view) {
        if ((int)m_gpuLights.size() >= MAX_LIGHTS) break;

        auto& t  = view.get<Transform>(e);
        auto& lc = view.get<LightComponent>(e);

        glm::vec3 worldDir = glm::normalize(t.rot * glm::vec3(0.0f, 0.0f, -1.0f));
        lc._worldPos = t.pos;
        lc._worldDir = worldDir;

        GPULight gpu{};
        gpu.position    = glm::vec4(t.pos, (float)lc.type);
        gpu.direction   = glm::vec4(worldDir, 0.0f);
        gpu.color       = glm::vec4(lc.color, lc.intensity);
        gpu.attenuation = glm::vec4(lc.constant, lc.linear, lc.quadratic, lc.range);
        //enforce minimum cutoff angles and make sure inner is always smaller than outer. also compute cosines for shader use.
        float innerDeg = lc.innerCutoff;
        float outerDeg = lc.outerCutoff;

        if (outerDeg < 1.0f) outerDeg = 35.0f;
        if (innerDeg < 1.0f) innerDeg = 20.0f;
        if (innerDeg >= outerDeg) innerDeg = outerDeg * 0.65f;
        outerDeg = glm::clamp(outerDeg, 5.0f,  85.0f);
        innerDeg = glm::clamp(innerDeg, 1.0f,  outerDeg - 3.0f);

        float innerCos = glm::cos(glm::radians(innerDeg));
        float outerCos = glm::cos(glm::radians(outerDeg));

        // The old #if LIGHTCOMPONENT_HAS_LIGHTSIZE guard was silently ignoring
        // the artist-set value and computing a bad intensity-derived fallback.
        float lightSz = glm::clamp(lc.lightSize, 0.0f, 8.0f);

        float assignedShadowIdx = -1.0f;
        if (lc.castShadow && shadowIdx < MAX_SHADOW_LIGHTS)
            assignedShadowIdx = (float)shadowIdx;

        gpu.spotParams = glm::vec4(innerCos, outerCos, lightSz, assignedShadowIdx);

        //build shadow matrices for this light if it casts shadows and we have slots available. also track which slot it got assigned to so we can tell the shader.
        if (lc.castShadow && shadowIdx < MAX_SHADOW_LIGHTS) {
            switch ((LightType)lc.type) {

                case LightType::SPOT: {
                    // [LS-FIX-02] Full FOV = 2 * half-angle + 10% margin
                    float shadowFOV = glm::clamp(2.0f * outerDeg * 1.1f, 10.0f, 170.0f);
                    float nearPlane = 0.1f;
                    float farPlane  = lc.range > 0.1f ? lc.range : 50.0f;

                    glm::mat4 shadowProj = glm::perspective(
                        glm::radians(shadowFOV), 1.0f, nearPlane, farPlane);
                    glm::mat4 shadowView = glm::lookAt(
                        t.pos,
                        t.pos + worldDir,
                        glm::abs(worldDir.y) < 0.99f
                            ? glm::vec3(0, 1, 0)
                            : glm::vec3(1, 0, 0));
                    m_lightSpaceMatrices[shadowIdx] = shadowProj * shadowView;
                    m_shadowLightTypes[shadowIdx]   = 1;  // perspective
                    break;
                }

                case LightType::POINT: {
                    // [LS-FIX-06] Wide perspective approximation (130° FOV)
                    float nearPlane = 0.05f;
                    float farPlane  = lc.range > 0.1f ? lc.range : 20.0f;
                    glm::mat4 shadowProj = glm::perspective(
                        glm::radians(130.0f), 1.0f, nearPlane, farPlane);
                    glm::mat4 shadowView = glm::lookAt(
                        t.pos,
                        t.pos + worldDir,
                        glm::abs(worldDir.y) < 0.99f
                            ? glm::vec3(0, 1, 0)
                            : glm::vec3(1, 0, 0));
                    m_lightSpaceMatrices[shadowIdx] = shadowProj * shadowView;
                    m_shadowLightTypes[shadowIdx]   = 1;  // perspective
                    break;
                }

                case LightType::DIRECTIONAL:
                default: {
                    float orthoSize = 20.0f;
                    float nearPlane = -50.0f;
                    float farPlane  = 50.0f;

                    glm::vec3 shadowOrigin = glm::vec3(0.0f);
                    glm::vec3 shadowTarget = shadowOrigin + worldDir * 10.0f;
                    glm::vec3 shadowPos    = shadowOrigin - worldDir * 20.0f;

                    glm::mat4 shadowProj = glm::ortho(
                        -orthoSize, orthoSize,
                        -orthoSize, orthoSize,
                        nearPlane, farPlane);
                    glm::mat4 shadowView = glm::lookAt(
                        shadowPos,
                        shadowTarget,
                        glm::abs(worldDir.y) < 0.99f
                            ? glm::vec3(0, 1, 0)
                            : glm::vec3(1, 0, 0));
                    m_lightSpaceMatrices[shadowIdx] = shadowProj * shadowView;
                    m_shadowLightTypes[shadowIdx]   = 0;  // orthographic
                    break;
                }
            }

            m_shadowCasters.push_back({ e, shadowIdx });
            shadowIdx++;
        }

        m_gpuLights.push_back(gpu);
    }

    UploadUBO();
}
//updload ubo data to gpu
void LightingSystem::UploadUBO() {
    glBindBuffer(GL_UNIFORM_BUFFER, m_ubo);

    glm::vec4 header0((float)m_gpuLights.size(),
                      ambientColor.r, ambientColor.g, ambientColor.b);
    glm::vec4 header1(ambientIntensity, 0.0f, 0.0f, 0.0f);
    glm::vec4 header2(0.0f);

    GLsizeiptr off = 0;
    glBufferSubData(GL_UNIFORM_BUFFER, off, sizeof(glm::vec4), glm::value_ptr(header0));
    off += sizeof(glm::vec4);
    glBufferSubData(GL_UNIFORM_BUFFER, off, sizeof(glm::vec4), glm::value_ptr(header1));
    off += sizeof(glm::vec4);
    glBufferSubData(GL_UNIFORM_BUFFER, off, sizeof(glm::vec4), glm::value_ptr(header2));
    off += sizeof(glm::vec4);

    for (int i = 0; i < MAX_SHADOW_LIGHTS; i++) {
        glBufferSubData(GL_UNIFORM_BUFFER,
                        off + (GLsizeiptr)(i * sizeof(glm::mat4)),
                        sizeof(glm::mat4),
                        glm::value_ptr(m_lightSpaceMatrices[i]));
    }
    off += MAX_SHADOW_LIGHTS * sizeof(glm::mat4);

    if (!m_gpuLights.empty()) {
        glBufferSubData(GL_UNIFORM_BUFFER,
                        off,
                        (GLsizeiptr)(m_gpuLights.size() * sizeof(GPULight)),
                        m_gpuLights.data());
    }

    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

//rendering shadow maps for all shadow-casting lights
void LightingSystem::RenderShadowPasses(entt::registry& registry, GLuint depthProg) {
    if (m_shadowCasters.empty()) return;

    glUseProgram(depthProg);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);  // front-face cull reduces self-shadowing acne

    for (auto& sc : m_shadowCasters) {
        int isPerspective = m_shadowLightTypes[sc.shadowIdx];
        glUniform1i(glGetUniformLocation(depthProg, "u_perspectiveShadow"), isPerspective);

        m_shadowMaps[sc.shadowIdx].BindForWrite();
        DrawDepthScene(registry, depthProg, m_lightSpaceMatrices[sc.shadowIdx]);
    }

    glCullFace(GL_BACK);
    glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
//depth scene
void LightingSystem::DrawDepthScene(entt::registry& registry, GLuint depthProg,
                                     const glm::mat4& lightSpaceMat) {
    GLint lsmLoc = glGetUniformLocation(depthProg, "lightSpace");
    GLint mLoc   = glGetUniformLocation(depthProg, "model");
    GLint htLoc  = glGetUniformLocation(depthProg, "hasTexture");
    GLint dtLoc  = glGetUniformLocation(depthProg, "diffuseTexture");

    glUniformMatrix4fv(lsmLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMat));
    glUniform1i(htLoc, 0);

    auto view = registry.view<Transform, Mesh>();
    for (auto e : view) {
        if (registry.any_of<LightComponent>(e)) continue;

        auto& t    = view.get<Transform>(e);
        auto& mesh = view.get<Mesh>(e);

        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(t.getMatrix()));

        if (registry.any_of<Material>(e)) {
            auto& mat = registry.get<Material>(e);
            if (mat.diffuseTex) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, mat.diffuseTex);
                glUniform1i(htLoc, 1);
                glUniform1i(dtLoc, 0);
            } else {
                glUniform1i(htLoc, 0);
            }
        }

        glBindVertexArray(mesh.VAO);
        if (mesh.useIndices)
            glDrawElements(GL_TRIANGLES, mesh.vertexCount, GL_UNSIGNED_INT, nullptr);
        else
            glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
        glBindVertexArray(0);
    }
}

// lights and shader have sex here----->>> fine fine bind them kkk
void LightingSystem::BindLightsToShader(GLuint prog) const {
    GLuint blockIdx = glGetUniformBlockIndex(prog, "LightBlock");
    if (blockIdx != GL_INVALID_INDEX)
        glUniformBlockBinding(prog, blockIdx, LIGHT_UBO_BINDING);

    for (int i = 0; i < MAX_SHADOW_LIGHTS; i++) {
        GLuint tex = (i < (int)m_shadowMaps.size()) ? m_shadowMaps[i].depthTex : 0;
        glActiveTexture(GL_TEXTURE0 + SHADOW_TEX_UNIT_BASE + i);
        glBindTexture(GL_TEXTURE_2D, tex);

        char uname[32];
        snprintf(uname, 32, "u_shadowMap[%d]", i);
        glUniform1i(glGetUniformLocation(prog, uname), SHADOW_TEX_UNIT_BASE + i);
    }
}