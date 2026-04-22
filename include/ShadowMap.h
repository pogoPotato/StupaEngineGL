#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>



struct ShadowMap {
    GLuint depthFBO = 0;
    GLuint depthTex = 0;
    int    size     = 1024;

    // Light-space matrix (set by LightingSystem, read by lit shader)
    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);

    void Init(int resolution = 1024) {
        size = resolution;

        glGenFramebuffers(1, &depthFBO);

        glGenTextures(1, &depthTex);
        glBindTexture(GL_TEXTURE_2D, depthTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
                     size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        // Clamp to border so areas outside shadow map are lit (not shadowed)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

        glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                               GL_TEXTURE_2D, depthTex, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void BindForWrite() const {
        glViewport(0, 0, size, size);
        glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
        glClear(GL_DEPTH_BUFFER_BIT);
    }

    void Destroy() {
        if (depthFBO) { glDeleteFramebuffers(1, &depthFBO); depthFBO = 0; }
        if (depthTex) { glDeleteTextures(1, &depthTex);     depthTex = 0; }
    }

    // Build ortho light-space matrix for a directional/spot light
    static glm::mat4 CalcLightSpaceMatrix(
    const glm::vec3& lightPos,
    const glm::vec3& lightDir,
    float            nearP  = 0.1f,
    float            farP   = 100.0f,
    float            orthoW = 40.0f)
{
    glm::mat4 lightProj = glm::ortho(-orthoW, orthoW,
                                     -orthoW, orthoW, 1.0f, farP);
    // Push camera back along light direction so scene is inside frustum
    glm::vec3 camPos    = -glm::normalize(lightDir) * (farP * 0.5f);
    glm::vec3 target    = glm::vec3(0.0f); // look at scene center
    glm::vec3 up        = glm::abs(glm::normalize(lightDir).y) > 0.99f
                          ? glm::vec3(1,0,0) : glm::vec3(0,1,0);
    glm::mat4 lightView = glm::lookAt(camPos, target, up);
    return lightProj * lightView;
}

    // Perspective light-space for spot lights
    static glm::mat4 CalcSpotLightSpaceMatrix(
        const glm::vec3& lightPos,
        const glm::vec3& lightDir,
        float            outerCutoffDeg,
        float            nearP = 0.1f,
        float            farP  = 100.0f)
    {
        float fovY = glm::radians(outerCutoffDeg * 2.0f);
        glm::mat4 lightProj = glm::perspective(fovY, 1.0f, nearP, farP);
        glm::vec3 target    = lightPos + glm::normalize(lightDir);
        glm::mat4 lightView = glm::lookAt(lightPos, target, glm::vec3(0, 1, 0));
        return lightProj * lightView;
    }
};
