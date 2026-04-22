#pragma once
#include <glm/glm.hpp>


enum class LightType : int {
    POINT       = 0,
    SPOT        = 1,
    DIRECTIONAL = 2
};

struct LightComponent {
    LightType  type      = LightType::POINT;

    glm::vec3  color     = glm::vec3(1.0f);   // RGB light colour
    float      intensity = 1.0f;               // multiplier
    

    // Attenuation (point + spot)
    float      range     = 10.0f;             // world-units
    float      constant  = 1.0f;
    float      linear    = 0.09f;
    float      quadratic = 0.032f;

    // Spot only
    float      innerCutoff = 12.5f;           // degrees
    float      outerCutoff = 17.5f;           // degrees

    float lightSize = 1.0f; 
    

    // Shadow
    bool       castShadow  = false;

    // Runtime (set by LightingSystem each frame — don't touch)
    glm::vec3  _worldPos   = glm::vec3(0);
    glm::vec3  _worldDir   = glm::vec3(0, -1, 0);
};
