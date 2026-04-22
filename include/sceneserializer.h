
//writtenby AI

#pragma once
#include <string>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include "renderer.h"
#include "camera.h"
#include "components.h"

// SerializedMatEntry — POD version of MatEntry for save/load.
// MatEntry in scenemanager.cpp uses char arrays; this uses std::string
// so the serializer doesn't need to include scenemanager internals.
struct SerializedMatEntry {
    std::string name        = "Material";
    glm::vec3   color       = glm::vec3(0.8f);
    float       roughness   = 0.5f;
    float       metalness   = 0.0f;
    float       emissive    = 0.0f;
    // GPU handles — rebuilt on load, do not need to serialize
    GLuint diffuseTex   = 0;
    GLuint normalTex    = 0;
    GLuint roughMetTex  = 0;
    GLuint emissiveTex  = 0;
    // Paths — the source of truth
    std::string diffusePath;
    std::string normalPath;
    std::string roughMetPath;
    std::string emissivePath;
    int         shaderVariant = 0;
    std::string shaderPath;
    GLuint      prog = 0;
};

class SceneSerializer {
public:
    // Main scene save/load — also auto-saves .audioassets.json sidecar
    static bool SaveScene(const std::string& filepath,
                          entt::registry*    registry,
                          Renderer*          renderer);

    static bool LoadScene(const std::string& filepath,
                          entt::registry*    registry,
                          Renderer*          renderer);

    // Editor camera — call manually from File->Save/Load (see PATCH C above)
    static void SaveEditorCamera(const std::string& filepath, const Camera& cam);
    static void LoadEditorCamera(const std::string& filepath, Camera& cam);

    // Audio asset library — called automatically by SaveScene/LoadScene
    static void SaveAudioAssets(const std::string& filepath);
    static void LoadAudioAssets(const std::string& filepath);

    // Material Editor library — call manually from File->Save/Load (see PATCH C)
    static void SaveMatLib(const std::string& filepath,
                           const std::vector<SerializedMatEntry>& lib);

    static void LoadMatLib(const std::string& filepath,
                           std::vector<SerializedMatEntry>& lib,
                           Renderer* renderer);
};