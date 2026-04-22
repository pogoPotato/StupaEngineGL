#include "guizmoManager.h"
#include <gusmo/ImGuizmo.h>
#include <imgui.h>
#include <glm/gtc/quaternion.hpp>

GuizmoManager::GuizmoManager() 
    : viewMatrix(glm::identity<glm::mat4>()), 
      projectionMatrix(glm::identity<glm::mat4>()) {
}

void GuizmoManager::Init() {
    ImGuizmo::SetOrthographic(false);
    ImGuizmo::AllowAxisFlip(true);
}

void GuizmoManager::SetEnabled(bool enabled) {
    this->enabled = enabled;
    ImGuizmo::Enable(enabled);
}

bool GuizmoManager::IsEnabled() const {
    return enabled;
}

void GuizmoManager::SetOperation(Operation op) {
    currentOp = op;
}

GuizmoManager::Operation GuizmoManager::GetOperation() const {
    return currentOp;
}

void GuizmoManager::SetMode(Mode mode) {
    currentMode = mode;
}

GuizmoManager::Mode GuizmoManager::GetMode() const {
    return currentMode;
}

void GuizmoManager::SetViewProjection(const glm::mat4& view, const glm::mat4& projection) {
    viewMatrix = view;
    projectionMatrix = projection;
}

bool GuizmoManager::Manipulate(glm::vec3& position, glm::vec3& rotation, glm::vec3& scale) {
    if (!enabled) return false;
    
    // Build matrix from position, euler rotation (degrees), and scale
    glm::mat4 matrix = glm::identity<glm::mat4>();
    matrix = glm::translate(matrix, position);
    
    // rotation is in DEGREES coming in from scenemanager
    glm::quat quat = glm::quat(glm::radians(rotation));
    matrix *= glm::mat4_cast(quat);
    matrix  = glm::scale(matrix, scale);
    
    // SetRect is now called externally (in scenemanager.cpp) using the
    // exact screen-space rect of the viewport Image widget.
    // Do NOT call SetRect here - it would get wrong coordinates.
    
    bool manipulated = ImGuizmo::Manipulate(
        glm::value_ptr(viewMatrix),
        glm::value_ptr(projectionMatrix),
        static_cast<ImGuizmo::OPERATION>(static_cast<int>(currentOp)),
        static_cast<ImGuizmo::MODE>(static_cast<int>(currentMode)),
        glm::value_ptr(matrix),
        nullptr,
        snapEnabled ? reinterpret_cast<float*>(&translateSnap) : nullptr
    );
    
    if (manipulated) {
        // Extract position
        position = glm::vec3(matrix[3]);
        
        // Extract scale
        scale.x = glm::length(glm::vec3(matrix[0]));
        scale.y = glm::length(glm::vec3(matrix[1]));
        scale.z = glm::length(glm::vec3(matrix[2]));
        
        // Normalize rotation columns to remove scale
        glm::mat3 rotMatrix = glm::mat3(matrix);
        rotMatrix[0] = glm::normalize(rotMatrix[0]);
        rotMatrix[1] = glm::normalize(rotMatrix[1]);
        rotMatrix[2] = glm::normalize(rotMatrix[2]);
        
        // Extract euler angles (in radians), then convert to degrees
        float sy = glm::sqrt(rotMatrix[0][0] * rotMatrix[0][0] + rotMatrix[1][0] * rotMatrix[1][0]);
        bool singular = sy < 1e-6f;
        
        if (!singular) {
            rotation.x = atan2f(rotMatrix[2][1], rotMatrix[2][2]);
            rotation.y = atan2f(-rotMatrix[2][0], sy);
            rotation.z = atan2f(rotMatrix[1][0], rotMatrix[0][0]);
        } else {
            rotation.x = atan2f(-rotMatrix[1][2], rotMatrix[1][1]);
            rotation.y = atan2f(-rotMatrix[2][0], sy);
            rotation.z = 0.0f;
        }

        // Convert radians → degrees so the caller gets degrees back
        rotation = glm::degrees(rotation);
    }
    
    return manipulated;
}

bool GuizmoManager::ManipulateMatrix(glm::mat4& matrix) {
    if (!enabled) return false;
    
    //  SetRect is called externally - do not call it here.
    
    return ImGuizmo::Manipulate(
        glm::value_ptr(viewMatrix),
        glm::value_ptr(projectionMatrix),
        static_cast<ImGuizmo::OPERATION>(static_cast<int>(currentOp)),
        static_cast<ImGuizmo::MODE>(static_cast<int>(currentMode)),
        glm::value_ptr(matrix),
        nullptr,
        snapEnabled ? reinterpret_cast<float*>(&translateSnap) : nullptr
    );
}

bool GuizmoManager::IsOver() const {
    return ImGuizmo::IsOver();
}

bool GuizmoManager::IsUsing() const {
    return ImGuizmo::IsUsing();
}

void GuizmoManager::SetSnapping(bool enabled, float snapValue) {
    snapEnabled = enabled;
    translateSnap = snapValue;
}

void GuizmoManager::SetSnapValues(float translateSnap, float rotateSnap, float scaleSnap) {
    this->translateSnap = translateSnap;
    this->rotateSnap    = rotateSnap;
    this->scaleSnap     = scaleSnap;
}

void GuizmoManager::Render() {
    // ImGuizmo renders via ImGui's drawlist automatically - nothing needed here
}