#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <gusmo/ImGuizmo.h>

class GuizmoManager {
public:
    enum class Operation {
        TRANSLATE = ImGuizmo::TRANSLATE,
        ROTATE = ImGuizmo::ROTATE,
        SCALE = ImGuizmo::SCALE,
        UNIVERSAL = ImGuizmo::UNIVERSAL
    };

    enum class Mode {
        LOCAL = ImGuizmo::LOCAL,
        WORLD = ImGuizmo::WORLD
    };

    GuizmoManager();
    
    // Initialize Guizmo (call once at startup)
    void Init();
    
    // Enable/Disable Guizmo
    void SetEnabled(bool enabled);
    bool IsEnabled() const;
    
    // Set the operation mode (Translate, Rotate, Scale)
    void SetOperation(Operation op);
    Operation GetOperation() const;
    
    // Set coordinate mode (Local or World)
    void SetMode(Mode mode);
    Mode GetMode() const;
    
    // Set view and projection matrices
    void SetViewProjection(const glm::mat4& view, const glm::mat4& projection);
    
    // Manipulate a transform using Guizmo
    // Returns true if the gizmo was manipulated
    bool Manipulate(glm::vec3& position, glm::vec3& rotation, glm::vec3& scale);
    
    // Alternative: manipulate using matrix directly
    bool ManipulateMatrix(glm::mat4& matrix);
    
    // Check if Guizmo is currently being used
    bool IsOver() const;
    bool IsUsing() const;

    // Snapping
    void SetSnapping(bool enabled, float snapValue = 1.0f);
    void SetSnapValues(float translateSnap, float rotateSnap, float scaleSnap);
    
    // Rendering (called after ImGui rendering)
    void Render();

private:
    bool enabled = true;
    Operation currentOp = Operation::TRANSLATE;
    Mode currentMode = Mode::WORLD;
    
    glm::mat4 viewMatrix;
    glm::mat4 projectionMatrix;
    
    float translateSnap = 1.0f;
    float rotateSnap = 45.0f;
    float scaleSnap = 0.1f;
    bool snapEnabled = false;
};