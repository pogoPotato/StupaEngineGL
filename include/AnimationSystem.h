#pragma once
#include "AnimationStateMachine.h"
#include "components.h"
#include <entt/entt.hpp>
#include <utility>  // std::pair

class AnimationSystem {
public:
    //main
    //im calling this once per frame 
    // pass false from the editor so scrubbing still applies the pose. -- yeah idk what that means sounds cool huh??
    static void Update(entt::registry& registry, float deltaTime, bool isPlayMode = true);

    //evaluates the state machine
    static void EvaluateLayer(
        AnimLayer&                    layer,
        Animator&                     animator,
        float                         deltaTime,
        const std::vector<AnimParam>& params);

    static bool EvaluateCondition(
        const TransitionCondition&    cond,
        const std::vector<AnimParam>& params);

    static bool EvaluateTransition(
        const AnimTransition&         transition,
        const AnimLayer&              layer,
        const std::vector<AnimParam>& params);

    //blending system idk hwo it works it is just there
    static AnimationKeyframe BlendKeyframes(
        const AnimationKeyframe& a,
        const AnimationKeyframe& b,
        float                    alpha);

    //to combine aniamtions use this 
    static int Resolve1DBlendTree(
        const AnimState&              state,
        const std::vector<AnimParam>& params);

    static std::pair<int,int> Resolve2DBlendTree(
        const AnimState&              state,
        const std::vector<AnimParam>& params,
        float&                        outAlpha);

    //this is bone application
    static void ApplyPose(
        entt::registry& registry,
        entt::entity    rootEntity,
        const Animation& clip,
        float            time);

    static void ApplyBlendedPose(
        entt::registry& registry,
        entt::entity    rootEntity,
        const Animation& clipA, float timeA,
        const Animation& clipB, float timeB,
        float            alpha);

private:
    // it finds bone entity under the parent like human fbx serch for neck bone head bone bone under bone type shit
    static entt::entity FindBoneEntity(
        entt::registry& registry,
        entt::entity    parent,
        const std::string& boneName,
        int depth = 0);
};