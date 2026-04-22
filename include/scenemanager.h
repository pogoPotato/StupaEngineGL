#pragma once
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "camera.h"
#include "renderer.h"
#include <vector>
#include <string>
#include <unordered_map>
#include "components.h"
#include "AnimationStateMachine.h"
#include "AnimationWorkspace.h"
#include "AnimationSystem.h"
#include "AnimationImporter.h"

class BulletPhysics;
class ScriptSystem;
class GuizmoManager;

class SceneManager {
public:
    bool isPlaying    = false;
    bool isPlayMode   = false;

    // Build system
    std::vector<std::string> buildMessages;
    bool isBuilding   = false;
    bool buildSuccess = false;

    bool hasSelection = false;
    entt::entity selectedEntity = entt::null;

    GuizmoManager* guizmoManager = nullptr;

    // Gizmo and view options
    int gizmoMode = 0; // ImGuizmo operation mode
    bool showGrid = true;
    bool showPhysicsDebug = false;
    bool showWireframe = false;

    // Camera state saved on Play, restored on Stop
    glm::vec3 editorCamPos   = glm::vec3(0);
    glm::vec3 editorCamFront = glm::vec3(0, 0, -1);

    // Layout constants written by main.cpp each frame
    // scenemanager uses these to place every panel precisely
    float layoutToolbarH = 46.0f;
    float layoutLeftW    = 280.0f;
    float layoutRightW   = 320.0f;
    float layoutBottomH  = 220.0f;
    float layoutSW       = 1920.0f;
    float layoutSH       = 1080.0f;

    void init(entt::registry* reg, Camera* cam, Renderer* rend);
    void handleCameraInput(GLFWwindow* window, float deltaTime);
    void handleSceneLogic(float deltaTime);
    void handleImGui(GLFWwindow* window, char* texPath, char* normPath);

    void physicsReset();

    void spawnCube();
    void spawnPlane();
    void spawnCamera();
    void spawnPointLight();
    void spawnSpotLight();
    void spawnDirLight();

    static void Cleanup(entt::registry& registry);
    void cleanup();

private:
    entt::registry* registry      = nullptr;
    Camera*         camera        = nullptr;
    Renderer*       renderer      = nullptr;
    BulletPhysics*  physicsEngine = nullptr;

    bool viewportRightMouse = false;
    bool viewportFocused    = false;

    // Snapshot of transforms taken on Play, restored on Stop
    std::unordered_map<entt::entity, Transform> playSnapshot;

    void syncPhysicsToECS();
    void addPhysicsBody(entt::entity e, const glm::vec3& pos,
                        const glm::vec3& extents, float mass,
                        bool isStatic, bool isTrigger);
};