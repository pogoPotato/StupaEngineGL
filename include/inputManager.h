#pragma once
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

struct InputManager {
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    float prevMouseX = 0.0f;
    float prevMouseY = 0.0f;
    
    bool rightMouse = false;
    bool prevRightMouse = false;
    
    bool leftMouse = false;
    bool prevLeftMouse = false;

    void setupCallbacks(GLFWwindow* window);
    void update(); // Call this at end of frame to track state changes

    bool isKeyPressed(int key) const;
    
    // Mouse button states
    bool IsMouseLeftDown() const;
    bool IsMouseLeftClicked() const;
    bool IsMouseRightDown() const;
    bool IsMouseRightClicked() const;
    
    // Mouse movement
    glm::vec2 GetMouseDelta() const;
    glm::vec2 GetMousePosition() const;
    
    GLFWwindow* window = nullptr;
};

// Declare global instance
extern InputManager gInput;
