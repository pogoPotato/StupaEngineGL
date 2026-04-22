#include "bulletPhysics.h"
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <set>
#include "scriptSystem.h"

// Static instance initialization
BulletPhysics* BulletPhysics::instance = nullptr;

BulletPhysics::BulletPhysics() 
    : collisionConfig(nullptr), dispatcher(nullptr), broadphase(nullptr), 
      solver(nullptr), dynamicsWorld(nullptr) {
}

BulletPhysics::~BulletPhysics() {
    cleanup();
}

void BulletPhysics::init() {
    collisionConfig = new btDefaultCollisionConfiguration();
    dispatcher = new btCollisionDispatcher(collisionConfig);
    broadphase = new btDbvtBroadphase();
    solver = new btSequentialImpulseConstraintSolver();
    dynamicsWorld = new btDiscreteDynamicsWorld(dispatcher, broadphase, solver, collisionConfig);
    dynamicsWorld->setGravity(btVector3(0, -9.81f, 0));
    
    // Set global instance for script access
    BulletPhysics::SetInstance(this);
}

void BulletPhysics::cleanup() {
    for (auto& [e, body] : bodies) {
        dynamicsWorld->removeRigidBody(body);
        delete body->getMotionState();
        delete body;
    }
    bodies.clear();
    bodyToEntity.clear();

    for (auto& [e, shape] : shapes) {
        delete shape;
    }
    shapes.clear();

    if (dynamicsWorld) delete dynamicsWorld;
    if (solver) delete solver;
    if (broadphase) delete broadphase;
    if (dispatcher) delete dispatcher;
    if (collisionConfig) delete collisionConfig;
    
    // Clear instance reference
    if (BulletPhysics::Instance() == this) {
        BulletPhysics::SetInstance(nullptr);
    }
}

void BulletPhysics::step(float deltaTime) {
    if (dynamicsWorld) {
        dynamicsWorld->stepSimulation(deltaTime, 10);
    }
}

void BulletPhysics::addRigidBody(
        entt::entity e,
        const glm::vec3& pos,
        const glm::vec3& extents,
        float mass,
        bool useGravity,
        const glm::quat& rotation)
{
    btCollisionShape* shape = new btBoxShape(btVector3(extents.x, extents.y, extents.z));
    shapes[e] = shape;

    btTransform transform;
    transform.setIdentity();
    transform.setOrigin(btVector3(pos.x, pos.y, pos.z));
    btQuaternion q(rotation.x, rotation.y, rotation.z, rotation.w);
    transform.setRotation(q);

    btDefaultMotionState* motionState = new btDefaultMotionState(transform);

    btVector3 inertia(0, 0, 0);
    if (mass > 0.0f)
        shape->calculateLocalInertia(mass, inertia);

    btRigidBody::btRigidBodyConstructionInfo rbInfo(mass, motionState, shape, inertia);
    rbInfo.m_restitution = 0.5f;
    rbInfo.m_friction = 0.7f;
    rbInfo.m_linearDamping = 0.04f;
    rbInfo.m_angularDamping = 0.04f;

    btRigidBody* body = new btRigidBody(rbInfo);

    if (!useGravity)
        body->setGravity(btVector3(0, 0, 0));

    if (mass > 0.0f) {
       body->setActivationState(DISABLE_DEACTIVATION);
     }

    dynamicsWorld->addRigidBody(body);
    bodies[e] = body;
    bodyToEntity[body] = e;
}

void BulletPhysics::addStaticBody(entt::entity e, const glm::vec3& pos, 
                                  const glm::vec3& extents) {
    addRigidBody(e, pos, extents, 0.0f, false, glm::quat(1,0,0,0));
}

void BulletPhysics::addTrigger(entt::entity e, const glm::vec3& pos, 
                               const glm::vec3& extents) {
    btCollisionShape* shape = new btBoxShape(btVector3(extents.x, extents.y, extents.z));
    shapes[e] = shape;

    btTransform transform;
    transform.setIdentity();
    transform.setOrigin(btVector3(pos.x, pos.y, pos.z));

    btDefaultMotionState* motionState = new btDefaultMotionState(transform);
    btRigidBody::btRigidBodyConstructionInfo rbInfo(0.0f, motionState, shape, btVector3(0, 0, 0));
    btRigidBody* body = new btRigidBody(rbInfo);
    body->setCollisionFlags(body->getCollisionFlags() | btRigidBody::CF_NO_CONTACT_RESPONSE);

    dynamicsWorld->addRigidBody(body);
    bodies[e] = body;
    bodyToEntity[body] = e;
}

btRigidBody* BulletPhysics::getRigidBody(entt::entity e) {
    auto it = bodies.find(e);
    return it != bodies.end() ? it->second : nullptr;
}

glm::vec3 BulletPhysics::getPosition(entt::entity e) {
    auto body = getRigidBody(e);
    if (!body) return glm::vec3(0);

    btVector3 pos = body->getWorldTransform().getOrigin();
    return glm::vec3(pos.x(), pos.y(), pos.z());
}

//gets rotation as quaternion
glm::quat BulletPhysics::getRotation(entt::entity e) {
    auto body = getRigidBody(e);
    if (!body) return glm::quat(1,0,0,0);

    btQuaternion q = body->getWorldTransform().getRotation();
    return glm::quat(q.w(), q.x(), q.y(), q.z());
}
//full transform (pos + rot) -- updated to use btTransform's getOpenGLMatrix for accurate conversion
glm::mat4 BulletPhysics::getTransform(entt::entity e) {
    auto body = getRigidBody(e);
    if (!body) return glm::mat4(1.0f);

    btTransform t;
    body->getMotionState()->getWorldTransform(t);

    float m[16];
    t.getOpenGLMatrix(m);

    return glm::make_mat4(m);
}

glm::vec3 BulletPhysics::getVelocity(entt::entity e) {
    auto body = getRigidBody(e);
    if (!body) return glm::vec3(0);
    btVector3 vel = body->getLinearVelocity();
    return glm::vec3(vel.x(), vel.y(), vel.z());
}

void BulletPhysics::setVelocity(entt::entity e, const glm::vec3& vel) {
    auto body = getRigidBody(e);
    if (body) {
        body->activate(true);
        body->setLinearVelocity(btVector3(vel.x, vel.y, vel.z));
    }
}

void BulletPhysics::applyForce(entt::entity e, const glm::vec3& force) {
    auto body = getRigidBody(e);
    if (body) {
        body->activate(true);
        body->applyForce(btVector3(force.x, force.y, force.z), body->getWorldTransform().getOrigin());
    }
}

void BulletPhysics::applyImpulse(entt::entity e, const glm::vec3& impulse) {
    auto body = getRigidBody(e);
    if (body) {
        body->activate(true);
        body->applyCentralImpulse(btVector3(impulse.x, impulse.y, impulse.z));
    }
}

BulletPhysics::RayHit BulletPhysics::raycast(const glm::vec3& from, const glm::vec3& to) {
    RayHit result;
    if (!dynamicsWorld) return result;

    btVector3 rayFrom(from.x, from.y, from.z);
    btVector3 rayTo(to.x, to.y, to.z);

    btCollisionWorld::ClosestRayResultCallback rayCallback(rayFrom, rayTo);
    dynamicsWorld->rayTest(rayFrom, rayTo, rayCallback);

    if (rayCallback.hasHit()) {
        result.hit = true;
        result.point = glm::vec3(rayCallback.m_hitPointWorld.x(), 
                                 rayCallback.m_hitPointWorld.y(), 
                                 rayCallback.m_hitPointWorld.z());
        result.normal = glm::vec3(rayCallback.m_hitNormalWorld.x(), 
                                  rayCallback.m_hitNormalWorld.y(), 
                                  rayCallback.m_hitNormalWorld.z());
        result.distance = glm::distance(result.point, from);

        auto it = bodyToEntity.find((btRigidBody*)rayCallback.m_collisionObject);
        if (it != bodyToEntity.end()) {
            result.entity = it->second;
        }
    }

    return result;
}

// Check collisions and trigger script callbacks
void BulletPhysics::checkCollisions(entt::registry& registry) {
    if (!dynamicsWorld) return;
    
    // Temporary set to track current frame's collisions
    std::set<std::pair<entt::entity, entt::entity>> currentCollisions;
    
    int numManifolds = dispatcher->getNumManifolds();
    for (int i = 0; i < numManifolds; i++) {
        btPersistentManifold* contactManifold = dispatcher->getManifoldByIndexInternal(i);
        
        const btCollisionObject* obA = contactManifold->getBody0();
        const btCollisionObject* obB = contactManifold->getBody1();
        
        int numContacts = contactManifold->getNumContacts();
        if (numContacts > 0) {
            // Get entities from collision objects
            auto itA = bodyToEntity.find((btRigidBody*)obA);
            auto itB = bodyToEntity.find((btRigidBody*)obB);
            
            if (itA != bodyToEntity.end() && itB != bodyToEntity.end()) {
                entt::entity entityA = itA->second;
                entt::entity entityB = itB->second;
                
                // Normalize pair to avoid duplicates
                auto pair = entityA < entityB ? 
                    std::make_pair(entityA, entityB) : 
                    std::make_pair(entityB, entityA);
                currentCollisions.insert(pair);
                
                // Add CollisionState if not present
                if (!registry.all_of<CollisionState>(entityA)) {
                    registry.emplace<CollisionState>(entityA);
                }
                if (!registry.all_of<CollisionState>(entityB)) {
                    registry.emplace<CollisionState>(entityB);
                }
                
                auto& stateA = registry.get<CollisionState>(entityA);
                auto& stateB = registry.get<CollisionState>(entityB);
                
                // Check if this is a NEW collision
                bool isNewCollision = stateA.activeCollisions.find(entityB) == stateA.activeCollisions.end();
                
                if (isNewCollision) {
                    // Call OnCollisionEnter
                    ScriptSystem::OnCollision(registry, entityA, entityB);
                    ScriptSystem::OnCollision(registry, entityB, entityA);
                }
                
                // Add to active collisions
                stateA.activeCollisions.insert(entityB);
                stateB.activeCollisions.insert(entityA);
            }
        }
    }
    
    // Handle collision exits
    auto stateView = registry.view<CollisionState>();
    for (auto entity : stateView) {
        auto& state = stateView.get<CollisionState>(entity);
        std::vector<entt::entity> toRemove;
        
        for (auto other : state.activeCollisions) {
            // Check if collision still exists
            bool stillColliding = false;
            
            auto pair = entity < other ? 
                std::make_pair(entity, other) : 
                std::make_pair(other, entity);
            
            if (currentCollisions.find(pair) != currentCollisions.end()) {
                stillColliding = true;
            }
            
            if (!stillColliding) {
                toRemove.push_back(other);
                // Call OnCollisionExit for both entities
                ScriptSystem::OnCollisionExit(registry, entity, other);
                ScriptSystem::OnCollisionExit(registry, other, entity);
            }
        }
        
        for (auto other : toRemove) {
            state.activeCollisions.erase(other);
        }
    }
}

// Rotation constraints — freeze rotation on specified axes
void BulletPhysics::setRotationConstraints(entt::entity e, bool freezeX, bool freezeY, bool freezeZ) {
    auto body = getRigidBody(e);
    if (!body) return;

    // Set angular factor (0 = freeze, 1 = allow rotation)
    body->setAngularFactor(btVector3(
        freezeX ? 0.0f : 1.0f,
        freezeY ? 0.0f : 1.0f,
        freezeZ ? 0.0f : 1.0f
    ));
}