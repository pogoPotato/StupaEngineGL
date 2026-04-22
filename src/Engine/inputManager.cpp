#include "inputManager.h"

// Define the global instance
InputManager gInput;

// Callback for mouse movement
static void cursor_callback(GLFWwindow* window, double xpos, double ypos) {
    gInput.mouseX = static_cast<float>(xpos);
    gInput.mouseY = static_cast<float>(ypos);
}

// Callback for mouse buttons
static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_RIGHT)
        gInput.rightMouse = (action == GLFW_PRESS);
    if (button == GLFW_MOUSE_BUTTON_LEFT)
        gInput.leftMouse = (action == GLFW_PRESS);
}

// Setup function to bind callbacks
void InputManager::setupCallbacks(GLFWwindow* window) {
    this->window = window;
    glfwSetCursorPosCallback(window, cursor_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
}

// Update function to track state changes (call at end of frame)
void InputManager::update() {
    prevMouseX = mouseX;
    prevMouseY = mouseY;
    prevRightMouse = rightMouse;
    prevLeftMouse = leftMouse;
}

bool InputManager::isKeyPressed(int key) const {
    if (!window) return false;
    return glfwGetKey(window, key) == GLFW_PRESS;
}

//mouse button states

bool InputManager::IsMouseLeftDown() const {
    return leftMouse;
}

bool InputManager::IsMouseLeftClicked() const {
    return leftMouse && !prevLeftMouse;
}

bool InputManager::IsMouseRightDown() const {
    return rightMouse;
}

bool InputManager::IsMouseRightClicked() const {
    return rightMouse && !prevRightMouse;
}

//mouse position

glm::vec2 InputManager::GetMouseDelta() const {
    return glm::vec2(mouseX - prevMouseX, mouseY - prevMouseY);
}

glm::vec2 InputManager::GetMousePosition() const {
    return glm::vec2(mouseX, mouseY);
}

