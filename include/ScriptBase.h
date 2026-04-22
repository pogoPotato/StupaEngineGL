#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <vector>
#include <string>

class ScriptBase {
protected:
    entt::entity entity;
    entt::registry* registry;
    
public:
    virtual ~ScriptBase() = default;
    
    void SetEntity(entt::entity ent, entt::registry* reg) {
        entity = ent;
        registry = reg;
    }
    
    // Lifecycle methods
    virtual void OnCreate() {}
    virtual void OnUpdate(float deltaTime) {}
    virtual void OnDestroy() {}
    virtual void OnCollisionEnter(entt::entity other) {}
    virtual void OnCollisionExit(entt::entity other) {}
    
    // Helper methods
    template<typename T>
    T& GetComponent() {
        return registry->get<T>(entity);
    }
    
    template<typename T>
    bool HasComponent() {
        return registry->all_of<T>(entity);
    }
    
    //transfrom helpers
    
    void SetPosition(const glm::vec3& pos) const;
    glm::vec3 GetPosition() const;
    void Move(const glm::vec3& offset) const;
    
    void SetRotation(const glm::quat& rot) const;
    glm::quat GetRotation() const;
    void Rotate(const glm::vec3& axis, float angle) const;
    
    void SetScale(const glm::vec3& scale) const;
    glm::vec3 GetScale() const;
    
   //physics helpers
    
    glm::vec3 GetVelocity() const;
    void SetVelocity(const glm::vec3& vel) const;
    void AddVelocity(const glm::vec3& vel) const;
    
    void ApplyForce(const glm::vec3& force) const;
    void ApplyImpulse(const glm::vec3& impulse) const;
    
    float GetMass() const;
    void SetMass(float mass) const;
    
    glm::vec3 GetPhysicsPosition() const;
    void SetPhysicsPosition(const glm::vec3& pos) const;
    
    // AI helped for remaining methods, not fully tested, may contain errors. use with caution.
    
    // ────────────────────────────────────────────────────────────
    // ENTITY QUERY HELPERS
    // ────────────────────────────────────────────────────────────
    
    entt::entity FindEntityByName(const std::string& name) const;
    
    template<typename T>
    std::vector<entt::entity> FindAllEntitiesWithComponent() const;
    
    std::vector<entt::entity> FindAllEntities() const;
    
    bool IsEntityValid(entt::entity e) const;
    
    // ────────────────────────────────────────────────────────────
    // COMPONENT ADD/REMOVE HELPERS
    // ────────────────────────────────────────────────────────────
    
    template<typename T, typename... Args>
    T& AddComponent(Args&&... args) {
        return registry->emplace<T>(entity, std::forward<Args>(args)...);
    }
    
    template<typename T>
    bool RemoveComponent() {
        if (registry->all_of<T>(entity)) {
            registry->erase<T>(entity);
            return true;
        }
        return false;
    }
    
    template<typename T>
    void AddComponentToEntity(entt::entity e, T&& component) {
        if (registry && registry->valid(e)) {
            registry->emplace_or_replace<T>(e, std::forward<T>(component));
        }
    }
    
    template<typename T>
    bool RemoveComponentFromEntity(entt::entity e) {
        if (registry && registry->valid(e) && registry->all_of<T>(e)) {
            registry->erase<T>(e);
            return true;
        }
        return false;
    }
    
    // ────────────────────────────────────────────────────────────
    // HIERARCHY NAVIGATION HELPERS
    // ────────────────────────────────────────────────────────────
    
    entt::entity GetParent() const;
    void SetParent(entt::entity newParent);
    void DetachFromParent();
    
    std::vector<entt::entity> GetChildren() const;
    entt::entity GetChild(size_t index) const;
    size_t GetChildCount() const;
    
    // ────────────────────────────────────────────────────────────
    // INPUT HELPERS
    // ────────────────────────────────────────────────────────────
    
    bool IsMouseLeftDown() const;
    bool IsMouseLeftClicked() const;
    bool IsMouseRightDown() const;
    bool IsMouseRightClicked() const;
    
    glm::vec2 GetMousePosition() const;
    glm::vec2 GetMouseDelta() const;
    
    bool IsKeyPressed(int key) const;
    
    // ────────────────────────────────────────────────────────────
    // ANIMATION CONTROL HELPERS
    // ────────────────────────────────────────────────────────────
    
    void PlayAnimation(const std::string& animationName, bool loop = true);
    void StopAnimation();
    void PauseAnimation();
    void ResumeAnimation();
    
    void SetAnimationSpeed(float speed);
    int GetAnimationCount() const;
    std::string GetCurrentAnimationName() const;
};
