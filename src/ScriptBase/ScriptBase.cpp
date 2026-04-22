#include "ScriptBase.h"
#include "bulletPhysics.h"
#include "components.h"
#include "inputManager.h"
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <glm/gtc/quaternion.hpp>

//entire engine shovelled into ScriptBase for easy script access. not the best design but it works and it's simple to use in scripts.

void ScriptBase::SetPosition(const glm::vec3& pos) const {
    if (registry->all_of<Transform>(entity)) {
        auto& t = registry->get<Transform>(entity);
        t.pos = pos;
    }
}

glm::vec3 ScriptBase::GetPosition() const {
    if (registry->all_of<Transform>(entity)) {
        return registry->get<Transform>(entity).pos;
    }
    return glm::vec3(0);
}

void ScriptBase::Move(const glm::vec3& offset) const {
    if (registry->all_of<Transform>(entity)) {
        auto& t = registry->get<Transform>(entity);
        t.pos += offset;
    }
}

void ScriptBase::SetRotation(const glm::quat& rot) const {
    if (registry->all_of<Transform>(entity)) {
        auto& t = registry->get<Transform>(entity);
        t.rot = rot;
    }
}

glm::quat ScriptBase::GetRotation() const {
    if (registry->all_of<Transform>(entity)) {
        return registry->get<Transform>(entity).rot;
    }
    return glm::quat(1, 0, 0, 0);
}

void ScriptBase::Rotate(const glm::vec3& axis, float angle) const {
    if (registry->all_of<Transform>(entity)) {
        auto& t = registry->get<Transform>(entity);
        // Create rotation quaternion and apply it
        glm::quat rotation = glm::angleAxis(glm::radians(angle), glm::normalize(axis));
        t.rot = rotation * t.rot;
    }
}

void ScriptBase::SetScale(const glm::vec3& scale) const {
    if (registry->all_of<Transform>(entity)) {
        auto& t = registry->get<Transform>(entity);
        t.scale = scale;
    }
}

glm::vec3 ScriptBase::GetScale() const {
    if (registry->all_of<Transform>(entity)) {
        return registry->get<Transform>(entity).scale;
    }
    return glm::vec3(1);
}

//physics helpers

glm::vec3 ScriptBase::GetVelocity() const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) {
        std::cerr << "[WARNING] Physics engine not initialized!" << std::endl;
        return glm::vec3(0);
    }
    return physicsEngine->getVelocity(entity);
}

void ScriptBase::SetVelocity(const glm::vec3& vel) const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) {
        std::cerr << "[WARNING] Physics engine not initialized!" << std::endl;
        return;
    }
    physicsEngine->setVelocity(entity, vel);
}

void ScriptBase::AddVelocity(const glm::vec3& vel) const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return;
    
    auto currentVel = physicsEngine->getVelocity(entity);
    physicsEngine->setVelocity(entity, currentVel + vel);
}

void ScriptBase::ApplyForce(const glm::vec3& force) const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return;
    
    physicsEngine->applyForce(entity, force);
}

void ScriptBase::ApplyImpulse(const glm::vec3& impulse) const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return;
    
    physicsEngine->applyImpulse(entity, impulse);
}

float ScriptBase::GetMass() const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return 0.0f;
    
    auto body = physicsEngine->getRigidBody(entity);
    if (!body) return 0.0f;
    
    return 1.0f / body->getInvMass();
}

void ScriptBase::SetMass(float mass) const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return;
    
    auto body = physicsEngine->getRigidBody(entity);
    if (!body) return;
    
    // Update mass and recalculate inertia
    if (mass > 0.0f) {
        body->setMassProps(mass, btVector3(1, 1, 1));
    }
}

glm::vec3 ScriptBase::GetPhysicsPosition() const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return glm::vec3(0);
    
    return physicsEngine->getPosition(entity);
}

void ScriptBase::SetPhysicsPosition(const glm::vec3& pos) const {
    auto physicsEngine = BulletPhysics::Instance();
    if (!physicsEngine) return;
    
    auto body = physicsEngine->getRigidBody(entity);
    if (!body) return;
    
    btTransform transform = body->getWorldTransform();
    transform.setOrigin(btVector3(pos.x, pos.y, pos.z));
    body->setWorldTransform(transform);
}

//entitty query helpers

entt::entity ScriptBase::FindEntityByName(const std::string& name) const {
    if (!registry) return entt::null;
    
    auto view = registry->view<Name>();
    for (auto entity : view) {
        if (registry->get<Name>(entity).value == name) {
            return entity;
        }
    }
    return entt::null;
}

template<typename T>
std::vector<entt::entity> ScriptBase::FindAllEntitiesWithComponent() const {
    std::vector<entt::entity> result;
    if (!registry) return result;
    
    auto view = registry->view<T>();
    for (auto entity : view) {
        result.push_back(entity);
    }
    return result;
}

std::vector<entt::entity> ScriptBase::FindAllEntities() const {
    std::vector<entt::entity> result;
    if (!registry) return result;
    
    for (auto entity : registry->storage<entt::entity>()) {
        if (registry->valid(entity)) {
            result.push_back(entity);
        }
    }
    return result;
}


//helpers

entt::entity ScriptBase::GetParent() const {
    if (registry->all_of<Parent>(entity)) {
        return registry->get<Parent>(entity).entity;
    }
    return entt::null;
}

void ScriptBase::SetParent(entt::entity newParent) {
    if (!registry || !registry->valid(newParent)) return;
    if (!registry->valid(entity)) return;
    
    // Remove from old parent if exists
    if (registry->all_of<Parent>(entity)) {
        entt::entity oldParent = registry->get<Parent>(entity).entity;
        if (registry->valid(oldParent) && registry->all_of<Children>(oldParent)) {
            auto& children = registry->get<Children>(oldParent).list;
            auto it = std::find(children.begin(), children.end(), entity);
            if (it != children.end()) {
                children.erase(it);
            }
        }
    }
    
    // Add to new parent
    registry->emplace_or_replace<Parent>(entity, newParent);
    if (!registry->all_of<Children>(newParent)) {
        registry->emplace<Children>(newParent);
    }
    auto& newChildren = registry->get<Children>(newParent).list;
    if (std::find(newChildren.begin(), newChildren.end(), entity) == newChildren.end()) {
        newChildren.push_back(entity);
    }
    
    // Initialize local offset if not present
    if (!registry->all_of<LocalOffset>(entity)) {
        registry->emplace<LocalOffset>(entity);
    }
}

void ScriptBase::DetachFromParent() {
    if (!registry->all_of<Parent>(entity)) return;
    
    entt::entity parent = registry->get<Parent>(entity).entity;
    if (registry->valid(parent) && registry->all_of<Children>(parent)) {
        auto& children = registry->get<Children>(parent).list;
        auto it = std::find(children.begin(), children.end(), entity);
        if (it != children.end()) {
            children.erase(it);
        }
    }
    
    registry->erase<Parent>(entity);
}

std::vector<entt::entity> ScriptBase::GetChildren() const {
    std::vector<entt::entity> result;
    if (registry->all_of<Children>(entity)) {
        result = registry->get<Children>(entity).list;
    }
    return result;
}

entt::entity ScriptBase::GetChild(size_t index) const {
    if (registry->all_of<Children>(entity)) {
        auto& children = registry->get<Children>(entity).list;
        if (index < children.size()) {
            return children[index];
        }
    }
    return entt::null;
}

size_t ScriptBase::GetChildCount() const {
    if (registry->all_of<Children>(entity)) {
        return registry->get<Children>(entity).list.size();
    }
    return 0;
}

//implmentation of input helpers

bool ScriptBase::IsMouseLeftDown() const {
    return gInput.IsMouseLeftDown();
}

bool ScriptBase::IsMouseLeftClicked() const {
    return gInput.IsMouseLeftClicked();
}

bool ScriptBase::IsMouseRightDown() const {
    return gInput.IsMouseRightDown();
}

bool ScriptBase::IsMouseRightClicked() const {
    return gInput.IsMouseRightClicked();
}

glm::vec2 ScriptBase::GetMousePosition() const {
    return gInput.GetMousePosition();
}

glm::vec2 ScriptBase::GetMouseDelta() const {
    return gInput.GetMouseDelta();
}

bool ScriptBase::IsKeyPressed(int key) const {
    return gInput.isKeyPressed(key);
}

//aniamtion helpers

void ScriptBase::PlayAnimation(const std::string& animationName, bool loop) {
    if (!registry || !registry->all_of<Animator>(entity)) return;
    
    auto& animator = registry->get<Animator>(entity);
    
    // Find animation by name
    for (int i = 0; i < static_cast<int>(animator.animations.size()); i++) {
        if (animator.animations[i].name == animationName) {
            animator.currentAnimationIndex = i;
            animator.currentTime = 0.0f;
            animator.isPlaying = true;
            animator.looping = loop;
            return;
        }
    }
    
    std::cerr << "[WARNING] Animation '" << animationName << "' not found on entity" << std::endl;
}

void ScriptBase::StopAnimation() {
    if (!registry || !registry->all_of<Animator>(entity)) return;
    
    auto& animator = registry->get<Animator>(entity);
    animator.isPlaying = false;
    animator.currentTime = 0.0f;
    animator.currentAnimationIndex = -1;
}

void ScriptBase::PauseAnimation() {
    if (!registry || !registry->all_of<Animator>(entity)) return;
    
    auto& animator = registry->get<Animator>(entity);
    animator.isPlaying = false;
}

void ScriptBase::ResumeAnimation() {
    if (!registry || !registry->all_of<Animator>(entity)) return;
    
    auto& animator = registry->get<Animator>(entity);
    if (animator.currentAnimationIndex >= 0) {
        animator.isPlaying = true;
    }
}

void ScriptBase::SetAnimationSpeed(float speed) {
    if (!registry || !registry->all_of<Animator>(entity)) return;
    
    auto& animator = registry->get<Animator>(entity);
    animator.speed = glm::max(0.0f, speed);
}

//entity validity helper

bool ScriptBase::IsEntityValid(entt::entity ent) const {
    if (!registry) return false;
    return registry->valid(ent);
}

int ScriptBase::GetAnimationCount() const {
    if (!registry || !registry->all_of<Animator>(entity)) return 0;
    
    return static_cast<int>(registry->get<Animator>(entity).animations.size());
}

std::string ScriptBase::GetCurrentAnimationName() const {
    if (!registry || !registry->all_of<Animator>(entity)) return "";
    
    const auto& animator = registry->get<Animator>(entity);
    if (animator.currentAnimationIndex < 0 || 
        animator.currentAnimationIndex >= static_cast<int>(animator.animations.size())) {
        return "";
    }
    
    return animator.animations[animator.currentAnimationIndex].name;
}


