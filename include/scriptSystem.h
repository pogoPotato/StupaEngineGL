#pragma once
#include <entt/entt.hpp>
#include "components.h"
#include "ScriptBase.h"  // Need full definition for method calls

class ScriptSystem {
public:
    // Update all scripts (only in play mode, respects lifecycle)
    static void Update(entt::registry& registry, float deltaTime, bool isPlaying) {
        auto view = registry.view<ScriptComponent>();
        for (auto entity : view) {
            auto& scriptComp = view.get<ScriptComponent>(entity);
            
            // Call OnCreate once per script (first time we see it)
            if (!scriptComp.initialized) {
                for (auto& script : scriptComp.scripts) {
                    if (script) {
                        script->OnCreate();
                    }
                }
                scriptComp.initialized = true;
            }
            
            // Call OnUpdate only in play mode
            if (isPlaying) {
                for (auto& script : scriptComp.scripts) {
                    if (script) {
                        script->OnUpdate(deltaTime);
                    }
                }
            }
        }
    }
    
    // Handle collision events
    static void OnCollision(entt::registry& registry, entt::entity e1, entt::entity e2) {
        if (registry.all_of<ScriptComponent>(e1)) {
            auto& scriptComp = registry.get<ScriptComponent>(e1);
            for (auto& script : scriptComp.scripts) {
                if (script) {
                    script->OnCollisionEnter(e2);
                }
            }
        }
    }
    
    static void OnCollisionExit(entt::registry& registry, entt::entity e1, entt::entity e2) {
        if (registry.all_of<ScriptComponent>(e1)) {
            auto& scriptComp = registry.get<ScriptComponent>(e1);
            for (auto& script : scriptComp.scripts) {
                if (script) {
                    script->OnCollisionExit(e2);
                }
            }
        }
    }
    
    // Clean up all scripts (call OnDestroy)
    static void Cleanup(entt::registry& registry) {
        auto view = registry.view<ScriptComponent>();
        for (auto entity : view) {
            auto& scriptComp = view.get<ScriptComponent>(entity);
            for (auto& script : scriptComp.scripts) {
                if (script) {
                    script->OnDestroy();
                }
            }
            scriptComp.scripts.clear();
            scriptComp.initialized = false;
        }
    }
};
