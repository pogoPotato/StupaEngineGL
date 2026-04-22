#pragma once
// animation state machine 
#include "imgui.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <entt/entt.hpp>

//conditions and values 
enum class AnimParamType { Float, Int, Bool, Trigger };

struct AnimParam {
    std::string   name;
    AnimParamType type  = AnimParamType::Float;
    float         fVal  = 0.0f;
    int           iVal  = 0;
    bool          bVal  = false;
    bool          triggered = false;  
};

// animation transition shit idk man nothing from animation is working rn its 3am and im about to cry
enum class ConditionMode { Greater, Less, Equals, NotEqual, True, False };

struct TransitionCondition {
    std::string   paramName;
    ConditionMode mode      = ConditionMode::Greater;
    float         threshold = 0.0f;
};

//this makes a transition state between clips 
struct AnimTransition {
    int    fromState       = -1;  // -1 = Any State
    int    toState         = -1;
    float  duration        = 0.25f;   // blend duration in seconds
    float  exitTime        = -1.0f;   // if >= 0, exit only after this normalised time
    bool   hasExitTime     = false;
    bool   canTransitionToSelf = false;
    std::vector<TransitionCondition> conditions;

    //visual positions (for node editor) ---- this shit is fun to watch in editor 
    float srcPortX = 0.0f, srcPortY = 0.0f;
    float dstPortX = 0.0f, dstPortY = 0.0f;
};

//aniamiton state like it is node u can say of aniamtion those orange/green/white dots -- colour keep on changing so fuck it 
enum class StateType { Normal, BlendTree, SubStateMachine };

struct AnimState {
    std::string name;
    int         clipIndex  = -1;   // index into Animator::animations
    float       speed      = 1.0f;
    bool        loop       = true;
    StateType   type       = StateType::Normal;

    // Blend tree (1D or 2D)
    struct BlendTreeEntry {
        int   clipIndex  = -1;
        float threshold  = 0.0f;  // 1D
        float threshX    = 0.0f;  // 2D
        float threshY    = 0.0f;
    };
    std::vector<BlendTreeEntry> blendEntries;
    std::string blendParamX;   // parameter driving blend
    std::string blendParamY;   // 2D only
    bool        is2DBlend = false;

    //Ui position
    float nodeX = 100.0f;
    float nodeY = 100.0f;
    float nodeW = 140.0f;
    float nodeH =  42.0f;

    bool  isEntry  = false;
    bool  isAny    = false;
    bool  isExit   = false;
    ImU32 nodeColor = IM_COL32(40,80,140,255);   // overridden by editor
};

//layers of animaiton like u can move and rotate the cube on same animation 
struct AnimLayer {
    std::string name          = "Base Layer";
    float       weight        = 1.0f;
    bool        additive      = false;  // additive vs override blending
    std::string avatarMask;             // bone mask name (empty = full body)

    std::vector<AnimState>      states;
    std::vector<AnimTransition> transitions;

    int   currentState    = 0;
    int   nextState       = -1;
    float blendTime       = 0.0f;    // elapsed blend time
    float blendDuration   = 0.0f;    // target blend duration
    float normalizedTime  = 0.0f;    // [0,1] within current state clip
};

//this just attch a animation controler component on entt..
struct AnimatorController {
    std::string name = "New Controller";

    std::vector<AnimLayer>  layers;
    std::vector<AnimParam>  parameters;

    //quick access
    AnimParam* GetParam(const std::string& nm) {
        for (auto& p : parameters) if (p.name == nm) return &p;
        return nullptr;
    }
    void SetFloat  (const std::string& nm, float v)  { if (auto* p = GetParam(nm)) p->fVal = v; }
    void SetInt    (const std::string& nm, int   v)  { if (auto* p = GetParam(nm)) p->iVal = v; }
    void SetBool   (const std::string& nm, bool  v)  { if (auto* p = GetParam(nm)) p->bVal = v; }
    void SetTrigger(const std::string& nm)            { if (auto* p = GetParam(nm)) p->triggered = true; }

    //returns the pointer value to first later the initial one 
    AnimLayer* BaseLayer() { return layers.empty() ? nullptr : &layers[0]; }

    //this create a default stste for controller with entry exit and any state
    //+state is there but doenst work properly 
    static AnimatorController CreateDefault() {
        AnimatorController c;
        c.name = "New Controller";

        AnimLayer base;
        base.name = "Base Layer";

        AnimState entry; entry.name="Entry"; entry.isEntry=true;
        entry.nodeX=20;  entry.nodeY=120; entry.nodeColor=IM_COL32(56,188,80,255);

        AnimState anyState; anyState.name="Any State"; anyState.isAny=true;
        anyState.nodeX=20; anyState.nodeY=220; anyState.nodeColor=IM_COL32(44,188,216,255);

        AnimState exitState; exitState.name="Exit"; exitState.isExit=true;
        exitState.nodeX=400; exitState.nodeY=120; exitState.nodeColor=IM_COL32(218,56,56,255);

        base.states.push_back(entry);
        base.states.push_back(anyState);
        base.states.push_back(exitState);

        c.layers.push_back(base);
        return c;
    }
};

//bonemask - avoid shit from hapening
struct AvatarMask {
    std::string name;
    std::vector<std::string> includedBones;  // empty = all bones
};

//fbx animation 
struct FbxImportResult {
    bool        success       = false;
    std::string error;
    std::string sourceFile;

    struct ImportedClip {
        std::string name;
        float       duration  = 0.0f;
        float       fps       = 30.0f;
        std::vector<std::string> boneNames;
        //raw Animation is added directly to Animator::animations by the importer
        int         animIndex = -1;   // index in Animator::animations after adding
    };
    std::vector<ImportedClip> clips;
    std::vector<std::string>  skeletonBones;
};
