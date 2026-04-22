#define GLM_ENABLE_EXPERIMENTAL
#include "camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/transform.hpp>

void Camera::updateFront() {
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(front);
}
glm::mat4 Camera::GetViewMatrix() const {
    return glm::lookAt(pos, pos + front, up);
}

glm::mat4 Camera::GetProjectionMatrix() const {
    // Assuming a 16:9 aspect ratio for viewport (adjust if needed)
    // This is a default - make sure to use actual viewport dimensions
    return glm::perspective(glm::radians(fov), 16.0f / 9.0f, 0.1f, 100.0f);
}