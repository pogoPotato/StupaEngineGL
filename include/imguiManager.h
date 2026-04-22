#pragma once
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <gusmo/ImGuizmo.h>

struct ImGuiManager {
    void init(GLFWwindow* window);
    void newFrame();
    void render();
    void shutdown();
    
    // Initialize Guizmo
    void initGuizmo();
};