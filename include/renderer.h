#pragma once
#include <vector>
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "camera.h"


class Renderer {
public:
    // the window. don't lose it.
    GLFWwindow* window = nullptr;

    // viewport for rendering
    unsigned int viewportW = 1280;
    unsigned int viewportH = 720;
    unsigned int viewportTex = 0;
    unsigned int viewportFBO = 0;
    unsigned int viewportRBO = 0;

    // camera preview framebuffer - for when you need to see from another angle
    GLuint cameraPreviewFBO = 0;
    GLuint cameraPreviewTex = 0;
    GLuint cameraPreviewRBO = 0;
    int cameraPreviewW = 512;
    int cameraPreviewH = 512;

    // shader programs - aka the actual rendering code
    unsigned int objProg = 0;
    unsigned int depthProg = 0;
    unsigned int skyProg = 0;
    unsigned int simpleProg = 0;

    // geometry - now with EBOs because apparently we care about efficiency
    unsigned int cubeVAO = 0, cubeVBO = 0, cubeEBO = 0;
    unsigned int planeVAO = 0, planeVBO = 0, planeEBO = 0;
    unsigned int gridVAO = 0, gridVBO = 0;
    unsigned int skyVAO = 0, skyVBO = 0;
    unsigned int skyboxCubemap = 0;  // the skybox cubemap

    // entities - the things we're drawing
    std::vector<entt::entity> entities;

    // camera - so we can see things
    Camera camera;

    // methods
    unsigned int createProgram(const char* vertexSrc, const char* fragmentSrc);
    void createGeometry();

    // camera preview stuff
    void createCameraPreview(int w, int h);
    void renderCameraPreview(entt::registry* registry, entt::entity camEntity);
    void renderSceneFromCamera(entt::registry* registry, const glm::mat4& view, const glm::mat4& projection);

    // Resize viewport - called when the window changes size i guess
    void resizeViewport(int w, int h) {
        if(w < 1 || h < 1) return;
        viewportW = w;
        viewportH = h;

        if(viewportFBO) {
            glDeleteFramebuffers(1, &viewportFBO);
            glDeleteTextures(1, &viewportTex);
            glDeleteRenderbuffers(1, &viewportRBO);
        }

        glGenFramebuffers(1, &viewportFBO);
        glBindFramebuffer(GL_FRAMEBUFFER, viewportFBO);

        glGenTextures(1, &viewportTex);
        glBindTexture(GL_TEXTURE_2D, viewportTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, viewportTex, 0);

        glGenRenderbuffers(1, &viewportRBO);
        glBindRenderbuffer(GL_RENDERBUFFER, viewportRBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, viewportRBO);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
};