#pragma once
#include <btBulletDynamicsCommon.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <entt/entt.hpp>
#include <map>

class BulletPhysics {
public:
    BulletPhysics();
    ~BulletPhysics();

    // Static accessor
    static BulletPhysics* Instance() { return instance; }
    static void SetInstance(BulletPhysics* ptr) { instance = ptr; }

    void init();
    void step(float deltaTime);
    void cleanup();

    // Add bodies (NOW SUPPORTS ROTATION)
    void addRigidBody(entt::entity e,
                      const glm::vec3& pos,
                      const glm::vec3& extents,
                      float mass,
                      bool useGravity = true,
                      const glm::quat& rotation = glm::quat(1,0,0,0));

    void addStaticBody(entt::entity e,
                       const glm::vec3& pos,
                       const glm::vec3& extents);

    void addTrigger(entt::entity e,
                    const glm::vec3& pos,
                    const glm::vec3& extents);

    // Get/set
    btRigidBody* getRigidBody(entt::entity e);
    glm::vec3 getPosition(entt::entity e);
    glm::vec3 getVelocity(entt::entity e);
    void setVelocity(entt::entity e, const glm::vec3& vel);
    void applyForce(entt::entity e, const glm::vec3& force);
    void applyImpulse(entt::entity e, const glm::vec3& impulse);

    // NEW — rotation + full transform
    glm::quat getRotation(entt::entity e);
    glm::mat4 getTransform(entt::entity e);

    // Rotation constraints (freeze axes)
    void setRotationConstraints(entt::entity e, bool freezeX, bool freezeY, bool freezeZ);

    // Raycast
    struct RayHit {
        bool hit = false;
        glm::vec3 point;
        glm::vec3 normal;
        entt::entity entity = entt::null;
        float distance = 0.0f;
    };
    RayHit raycast(const glm::vec3& from, const glm::vec3& to);

    // Check collisions and trigger script callbacks
    void checkCollisions(entt::registry& registry);

    // ECS sync
    std::map<entt::entity, btRigidBody*>& getBodies() { return bodies; }

private:
    btDefaultCollisionConfiguration* collisionConfig;
    btCollisionDispatcher* dispatcher;
    btBroadphaseInterface* broadphase;
    btSequentialImpulseConstraintSolver* solver;
    btDiscreteDynamicsWorld* dynamicsWorld;

    std::map<entt::entity, btRigidBody*> bodies;
    std::map<btRigidBody*, entt::entity> bodyToEntity;
    std::map<entt::entity, btCollisionShape*> shapes;

    static BulletPhysics* instance;
};