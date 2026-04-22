#pragma once


#include <glad/glad.h>
#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <vector>
#include <array>

// WARNING: Do NOT reorder or add fields without updating the shader UBO struct.
struct GPULight {
    glm::vec4 position;   
    glm::vec4 direction; 
    glm::vec4 color; 
    glm::vec4 attenuation;
    glm::vec4 spotParams; 
};
static_assert(sizeof(GPULight) == 5 * sizeof(glm::vec4),
              "GPULight size mismatch — shader std140 layout will break");

// shadow helpers
struct ShadowMap {
    GLuint fbo      = 0;
    GLuint depthTex = 0;
    int    size     = 0;

    void Init(int resolution) {
        size = resolution;
        glGenFramebuffers(1, &fbo);

        glGenTextures(1, &depthTex);
        glBindTexture(GL_TEXTURE_2D, depthTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F,
                     size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float border[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
        // Manual PCF in shader — hardware compare mode disabled
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                               GL_TEXTURE_2D, depthTex, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void Destroy() {
        if (fbo)      { glDeleteFramebuffers(1, &fbo);    fbo      = 0; }
        if (depthTex) { glDeleteTextures(1,   &depthTex); depthTex = 0; }
    }

    void BindForWrite() const {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, size, size);
        glClear(GL_DEPTH_BUFFER_BIT);
    }
};

struct ShadowCaster {
    entt::entity entity;
    int          shadowIdx;
};
//lighting system
class LightingSystem {
public:
    static constexpr int MAX_LIGHTS        = 16;
    static constexpr int MAX_SHADOW_LIGHTS =  4;

    // Public ambient controls — set from scene/GUI code
    glm::vec3 ambientColor     = glm::vec3(0.4f, 0.45f, 0.55f);
    float     ambientIntensity = 0.15f;

    void Init();
    void Shutdown();

    // Call once per frame before rendering scene
    void Update(entt::registry& registry);

    // Call after Update() — renders depth maps for all shadow-casting lights
    void RenderShadowPasses(entt::registry& registry, GLuint depthProg);

    void BindLightsToShader(GLuint prog) const;

    GLuint GetShadowMapTexture(int slot) const {
        if (slot < 0 || slot >= MAX_SHADOW_LIGHTS) return 0;
        if (slot >= (int)m_shadowMaps.size())       return 0;
        return m_shadowMaps[slot].depthTex;
    }

    // How many shadow slots are populated this frame.
    int GetShadowMapCount() const {
        return (int)m_shadowCasters.size();
    }

private:
    GLuint m_ubo = 0;

    std::vector<GPULight>     m_gpuLights;
    std::vector<ShadowMap>    m_shadowMaps;
    std::vector<glm::mat4>    m_lightSpaceMatrices;
    std::vector<ShadowCaster> m_shadowCasters;

    // per shadow-casting light: 0=point, 1=spot, 2=directional (for shader branching optimizations)
    int m_shadowLightTypes[MAX_SHADOW_LIGHTS] = { 0, 0, 0, 0 };

    void UploadUBO();
    void DrawDepthScene(entt::registry& registry, GLuint depthProg,
                        const glm::mat4& lightSpaceMat);
};