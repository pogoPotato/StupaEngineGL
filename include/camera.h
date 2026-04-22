#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Camera {
    glm::vec3 pos = glm::vec3(0,2,5);
    glm::vec3 front = glm::vec3(0,0,-1);
    glm::vec3 up = glm::vec3(0,1,0);
    float yaw = -90.0f, pitch = 0.0f, fov = 45.0f;
    float lastX=0, lastY=0;
    bool firstMouse=true;

    void updateFront();
    
    // Get view and projection matrices for rendering and Guizmo
    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix() const;};