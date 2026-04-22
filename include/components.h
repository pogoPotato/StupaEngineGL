#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include "audioSystem.h"
#include <memory>
#include <vector>
#include <set>
#include <algorithm>

// Forward declare ScriptBase
class ScriptBase;

// Script component: holds all scripts attached to an entity
struct ScriptComponent {
    std::vector<std::shared_ptr<ScriptBase>> scripts;
    std::vector<std::string> scriptPaths;  // Track script types for serialization
    bool initialized = false;  // Track if OnCreate was called
};

// core components - the bread and butter
struct Transform {
    glm::vec3 pos   = glm::vec3(0);
    glm::quat rot   = glm::quat(1, 0, 0, 0);
    glm::vec3 scale = glm::vec3(1);

    glm::mat4 getMatrix() const {
        glm::mat4 m(1.0f);
        m = glm::translate(m, pos);
        m = m * glm::mat4_cast(rot);
        m = glm::scale(m, scale);
        return m;
    }
};

struct Name { std::string value = "Entity"; };

struct Mesh {
    unsigned int VAO;
    int vertexCount;
    bool useIndices = false;
    bool isCustom   = false;
};

struct Material {
    // PBR Base Properties
    glm::vec3    color        = glm::vec3(0.8f, 0.8f, 0.8f);
    float        roughness    = 0.5f;
    float        metalness    = 0.0f;
    float        emissive     = 0.0f;
    
    // Shader
    unsigned int shader        = 0;
    
    // Textures
    unsigned int diffuseTex    = 0;
    unsigned int normalTex     = 0;
    unsigned int roughMetTex   = 0;  // Roughness-Metalness combined
    unsigned int emissiveTex   = 0;
    
    // File paths for editor
    std::string  diffusePath;
    std::string  normalPath;
    std::string  roughMetPath;
    std::string  emissivePath;
};

struct Collider {
    glm::vec3 offset  = glm::vec3(0.0f);
    glm::vec3 extents = glm::vec3(0.5f);
    bool isTrigger    = false;
};

struct Rigidbody {
    glm::vec3 velocity         = glm::vec3(0.0f);
    glm::vec3 acceleration     = glm::vec3(0.0f);
    float mass                 = 1.0f;
    bool  useGravity           = true;
    bool  isKinematic          = false;
    bool  freezeRotationX      = false;
    bool  freezeRotationY      = false;
    bool  freezeRotationZ      = false;
};

struct Staticbody {
    glm::vec3 velocity     = glm::vec3(0.0f);
    glm::vec3 acceleration = glm::vec3(0.0f);
    bool useGravity  = false;
    bool isKinematic = true;
};

struct MovementCommand {
    glm::vec3 desiredVelocity = glm::vec3(0.0f);
    bool  applyJump = false;
    float jumpForce = 0.0f;
};

struct ModelPath {
    std::string path;
    float scale = 1.0f;
};

struct CameraComponent {
    float fov       = 45.0f;
    float nearPlane = 0.1f;
    float farPlane  = 100.0f;
    bool  isActive  = true;
};

struct CollisionState {
    std::set<entt::entity> activeCollisions;
};

// parent-child relationships for hierarchy. yes we still do this.
struct Parent   { entt::entity entity = entt::null; };
struct Children { std::vector<entt::entity> list; };

struct LocalOffset {
    glm::vec3 pos   = glm::vec3(0);
    glm::quat rot   = glm::quat(1, 0, 0, 0);
    glm::vec3 scale = glm::vec3(1);
};

// skeletal animation components - bone and keyframe data
struct Bone {
    std::string name;
    glm::mat4   offset     = glm::mat4(1.0f);
    int         boneIndex  = 0;
};

struct AnimationKeyframe {
    float     time     = 0.0f;
    glm::vec3 position = glm::vec3(0);
    glm::quat rotation = glm::quat(1, 0, 0, 0);
    glm::vec3 scale    = glm::vec3(1);
};

struct AnimationTrack {
    std::string                    boneName;
    std::vector<AnimationKeyframe> keyframes;
};

struct Animation {
    std::string                  name;
    float                        duration = 0.0f;
    std::vector<AnimationTrack>  tracks;
};

//animator component that holds all the animations and state for an entity
struct Animator {
    std::vector<Animation>   animations;
    int                      currentAnimationIndex = -1;
    float                    currentTime           = 0.0f;
    bool                     isPlaying             = false;
    bool                     looping               = true;
    float                    speed                 = 1.0f;
    std::vector<glm::mat4>                       boneTransforms;
    std::vector<glm::mat4>                       boneOffsets;
    std::unordered_map<std::string, int>         boneIndexMap;;

    //blend state for smooth transitions between animations --- this doenst work on editor for some reason idk why ?? i mean nothing from aniamtion and audio works
    // The renderer samples both clips and mixes by blendWeight.
    // blendWeight == 0  →  only currentAnimationIndex plays  (no blend)
    // blendWeight == 1  →  transition complete, switch to blendClipIndex
    float blendWeight    = 0.0f; 
    int   blendClipIndex = -1;    
    float blendTime      = 0.0f;   
};

//compatibility struct to keep old animation manager code working without changes, since it uses AnimationClip instead of Animation
// Keeps old scenemanager.cpp code compiling without changes.
using Keyframe = AnimationKeyframe;

struct AnimationClip {
    std::string          name;
    float                duration = 0.0f;
    std::vector<Keyframe> keyframes;
};

// Conversion helper: Animation → AnimationClip
inline AnimationClip AnimationToClip(const Animation& anim) {
    AnimationClip clip;
    clip.name     = anim.name;
    clip.duration = anim.duration;
    for (auto& track : anim.tracks)
        clip.keyframes.insert(clip.keyframes.end(),
                              track.keyframes.begin(), track.keyframes.end());
    return clip;
}

// Conversion helper: AnimationClip → Animation
inline Animation ClipToAnimation(const AnimationClip& clip) {
    Animation anim;
    anim.name     = clip.name;
    anim.duration = clip.duration;
    AnimationTrack track;
    track.boneName  = "root";
    track.keyframes = clip.keyframes;
    anim.tracks.push_back(track);
    return anim;
}

extern Mesh global_mesh;