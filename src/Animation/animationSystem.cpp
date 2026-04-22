//animationSystem.cpp - applies animation clips to entities with Animator component, updates bone matrices for skinning
#define GLM_ENABLE_EXPERIMENTAL
#include "AnimationSystem.h"
#include "components.h"
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <iostream>

// Maximum bones per mesh - must match shader constant
static constexpr int MAX_BONES = 100;

// SampleTrack - interpolate keyframes at time t
static AnimationKeyframe SampleTrack(const AnimationTrack& track, float time)
{
    AnimationKeyframe result;
    result.position = glm::vec3(0.f);
    result.rotation = glm::quat(1.f, 0.f, 0.f, 0.f);
    result.scale    = glm::vec3(1.f);

    if (track.keyframes.empty()) return result;
    if (track.keyframes.size() == 1) return track.keyframes[0];

    // Find surrounding keyframes
    const AnimationKeyframe* prev = &track.keyframes[0];
    const AnimationKeyframe* next = &track.keyframes[0];

    for (size_t i = 0; i + 1 < track.keyframes.size(); i++)
    {
        if (time >= track.keyframes[i].time && time <= track.keyframes[i + 1].time)
        {
            prev = &track.keyframes[i];
            next = &track.keyframes[i + 1];
            break;
        }
        prev = &track.keyframes[i + 1];
        next = &track.keyframes[i + 1];
    }

    float duration = next->time - prev->time;
    float t = (duration > 0.0001f) ? (time - prev->time) / duration : 0.f;
    t = glm::clamp(t, 0.f, 1.f);

    result.position = glm::mix(prev->position, next->position, t);
    result.rotation = glm::slerp(prev->rotation, next->rotation, t);
    result.scale    = glm::mix(prev->scale,    next->scale,    t);
    return result;
}

// BuildBoneMap - walks entity hierarchy building boneName to index map
// returns boneName -> (entity, boneIndex, offsetMatrix)
struct BoneInfo { entt::entity entity; int index; glm::mat4 offsetMatrix; };

static void CollectBones(
    entt::registry&            registry,
    entt::entity               e,
    std::unordered_map<std::string, BoneInfo>& out)
{
    if (!registry.valid(e)) return;

    if (registry.all_of<Bone>(e))
    {
        auto& b = registry.get<Bone>(e);
        out[b.name] = { e, b.boneIndex, b.offset };
    }

    if (registry.all_of<Children>(e))
        for (auto child : registry.get<Children>(e).list)
            CollectBones(registry, child, out);
}


// ApplyPose - the main function that makes bones actually work
// builds boneTransforms matrix palette in Animator.boneTransforms
// does NOT touch entity Transform.pos/rot/scale - that stays where user put it
//
// If no bone hierarchy exists (flat imported fbx), palette stays empty
// and shader falls back to uHasBones=false, mesh renders static.
// Entity STILL stays in place though.
void AnimationSystem::ApplyPose(
    entt::registry&  registry,
    entt::entity     rootEntity,
    const Animation& clip,
    float            time)
{
    if (!registry.valid(rootEntity)) return;
    auto& anim = registry.get<Animator>(rootEntity);

    // Path A: bone palette from stored boneIndexMap (GPU skinning baby)
    if (!anim.boneIndexMap.empty())
    {
        int boneCount = std::min((int)anim.boneOffsets.size(), MAX_BONES);
        anim.boneTransforms.assign(boneCount, glm::mat4(1.f));

        for (const auto& track : clip.tracks)
        {
            auto it = anim.boneIndexMap.find(track.boneName);
            if (it == anim.boneIndexMap.end()) continue;

            int boneIndex = it->second;
            if (boneIndex < 0 || boneIndex >= boneCount) continue;

            AnimationKeyframe kf = SampleTrack(track, time);

            glm::mat4 boneLocal =
                glm::translate(glm::mat4(1.f), kf.position)
                * glm::mat4_cast(kf.rotation)
                * glm::scale(glm::mat4(1.f), kf.scale);

            anim.boneTransforms[boneIndex] = boneLocal * anim.boneOffsets[boneIndex];
        }
        return;
    }

    // Path B: child Bone entity hierarchy - old way from 8 years old redit post but still works
    std::unordered_map<std::string, BoneInfo> boneMap;
    CollectBones(registry, rootEntity, boneMap);

    if (!boneMap.empty())
    {
        int boneCount = 0;
        for (auto& [name, info] : boneMap)
            boneCount = std::max(boneCount, info.index + 1);
        boneCount = std::min(boneCount, MAX_BONES);
        anim.boneTransforms.assign(boneCount, glm::mat4(1.f));

        for (const auto& track : clip.tracks)
        {
            auto it = boneMap.find(track.boneName);
            if (it == boneMap.end()) continue;
            entt::entity boneEnt = it->second.entity;
            if (!registry.valid(boneEnt)) continue;
            AnimationKeyframe kf = SampleTrack(track, time);
            auto& t = registry.get<Transform>(boneEnt);
            t.pos = kf.position; t.rot = kf.rotation; t.scale = kf.scale;
        }

        std::function<glm::mat4(entt::entity)> computeGlobal;
        computeGlobal = [&](entt::entity e) -> glm::mat4 {
            if (!registry.valid(e)) return glm::mat4(1.f);
            glm::mat4 local = registry.all_of<Transform>(e)
                ? registry.get<Transform>(e).getMatrix() : glm::mat4(1.f);
            if (registry.all_of<Parent>(e))
                return computeGlobal(registry.get<Parent>(e).entity) * local;
            return local;
        };

        for (auto& [name, info] : boneMap)
        {
            if (info.index >= MAX_BONES) continue;
            anim.boneTransforms[info.index] =
                computeGlobal(info.entity) * info.offsetMatrix;
        }
        return;
    }

    // Path C: flat entity, no bones at all. just for rotation tweens
    anim.boneTransforms.clear();

    // single track animation (door opening, platform moving) - rotation only
    if (clip.tracks.size() == 1
        && !clip.tracks[0].keyframes.empty()
        && clip.tracks[0].keyframes.size() > 1)
    {
        AnimationKeyframe kf = SampleTrack(clip.tracks[0], time);
        auto& t = registry.get<Transform>(rootEntity);
        t.rot = kf.rotation;   // position intentionally NOT touched
    }
}

// Update - called every frame. isPlayMode = editor preview or game running
void AnimationSystem::Update(entt::registry& registry, float deltaTime, bool isPlayMode)
{
    auto view = registry.view<Animator, Transform>();

    for (auto entity : view)
    {
        auto& anim = view.get<Animator>(entity);

        // validate the animation index is actually valid
        if (anim.animations.empty()) continue;

        if (anim.currentAnimationIndex < 0 ||
            anim.currentAnimationIndex >= (int)anim.animations.size())
            continue;

        // if not playing, still apply current frame so editor doesn't freeze
        if (!anim.isPlaying) 
        {
            const auto& clip = anim.animations[anim.currentAnimationIndex];
            if (clip.duration > 0.f)
                ApplyPose(registry, entity, clip, anim.currentTime);
            continue;
        }

        const auto& clip = anim.animations[anim.currentAnimationIndex];
        if (clip.duration <= 0.f) continue;

        // advance time by delta * speed
        anim.currentTime += deltaTime * anim.speed;

        if (anim.currentTime > clip.duration)
        {
            if (anim.looping)
                anim.currentTime = fmod(anim.currentTime, clip.duration);
            else
            {
                anim.currentTime = clip.duration;
                anim.isPlaying   = false;
            }
        }

        // blending support - lerp between two animation poses
        // if a blend is active, apply it (lerp the bone matrices)
        if (anim.blendWeight > 0.f &&
            anim.blendClipIndex >= 0 &&
            anim.blendClipIndex < (int)anim.animations.size())
        {
            // apply primary pose first
            ApplyPose(registry, entity, clip, anim.currentTime);
            std::vector<glm::mat4> primaryBones = anim.boneTransforms;

            // Apply secondary pose
            const auto& blendClip = anim.animations[anim.blendClipIndex];
            float blendTime = fmod(anim.currentTime * anim.speed, blendClip.duration);
            ApplyPose(registry, entity, blendClip, blendTime);
            std::vector<glm::mat4>& secondaryBones = anim.boneTransforms;

            // Lerp between them
            float w = glm::clamp(anim.blendWeight, 0.f, 1.f);
            size_t n = std::min(primaryBones.size(), secondaryBones.size());
            for (size_t i = 0; i < n; i++)
            {
                // Decompose, lerp, recompose (simple lerp of mat4 elements works
                // well enough for blending between similar poses)
                anim.boneTransforms[i] = glm::mat4(
                    glm::mix(glm::vec4(primaryBones[i][0]), glm::vec4(secondaryBones[i][0]), w),
                    glm::mix(glm::vec4(primaryBones[i][1]), glm::vec4(secondaryBones[i][1]), w),
                    glm::mix(glm::vec4(primaryBones[i][2]), glm::vec4(secondaryBones[i][2]), w),
                    glm::mix(glm::vec4(primaryBones[i][3]), glm::vec4(secondaryBones[i][3]), w)
                );
            }
        }
        else
        {
            ApplyPose(registry, entity, clip, anim.currentTime);
        }
    }
}