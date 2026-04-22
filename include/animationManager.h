#pragma once

#include <entt/entt.hpp>
#include <string>

// AnimationManager - UI thing that doesn't really work in the editor but whatever
// AI written - complex UI shit dont touch pls
class AnimationManager {
public:
    // renders the animation manager UI panel. so you can see animations probably
    static void RenderAnimationManager(entt::registry& registry, entt::entity entity);
    
    // tries to control animations from editor. sometimes it works. sometimes it doesn't. magic.
    static void PlayAnimation(entt::registry& registry, entt::entity entity, const std::string& animName);
    static void StopAnimation(entt::registry& registry, entt::entity entity);
    static void SetAnimationSpeed(entt::registry& registry, entt::entity entity, float speed);
};
