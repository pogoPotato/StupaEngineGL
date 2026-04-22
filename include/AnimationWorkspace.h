#pragma once
#include "AnimationStateMachine.h"
#include "AnimationImporter.h"
#include "components.h"
#include "imgui.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>
#include <functional>

struct Renderer;

//glb var
extern entt::registry* s_registry;
extern bool g_showBoneVisualization;

//keep the track of ui state not track like maintain it 
struct AnimWorkspaceState
{
    bool  isOpen   = true;
    bool  isDocked = true;
    float floatX = 200.0f;
    float floatY = 100.0f;
    float floatW = 900.0f;
    float floatH = 600.0f;

    entt::entity editEntity = entt::null;

    int activeTab = 0;

    int   selectedClip     = -1;
    int   selectedTrack    = -1;
    int   selectedKeyframe = -1;
    float zoom             = 1.0f;
    float scrollX          = 0.0f;
    float trackH           = 30.0f;
    bool  snapToFrame      = true;
    bool  isScrubbing      = false;
    float scrubTime        = 0.0f;

    bool  showTrimModal     = false;
    float trimStart         = 0.0f;
    float trimEnd           = 1.0f;

    bool  showLoopModal     = false;
    int   loopCount         = 2;

    bool  showResampleModal = false;
    float resampleFPS       = 30.0f;

    char        importPath[512] = "";
    float       importScale     = 1.0f;
    bool        importAddCtrl   = true;
    bool        importBusy      = false;
    std::string importStatus;
    bool        importOK        = false;
    FbxImportResult lastImport;

    bool  showNewClipModal = false;
    char  newClipName[64]  = "NewAnim";
    float newClipDuration  = 1.0f;

    int  renamingTrack       = -1;
    char renameTrackBuf[128] = "";
    char clipNameBuf[128]    = "";
    int  lastEditedClip      = -1;

    int dndClipIndex = -1;

    int  selectedLayer      = 0;
    int  selectedState      = -1;
    int  selectedTransition = -1;

    int   connectingFrom = -1;
    bool  isConnecting   = false;
    float canvasScrollX  = 0.0f;
    float canvasScrollY  = 0.0f;
    float canvasZoom     = 1.0f;

    bool showNewStateModal = false;
    char newStateName[64]  = "New State";
    int  newStateType      = 0;

    bool showTransModal = false;

    char newParamName[64] = "NewParam";
    int  newParamType     = 0;

    char newLayerName[64]  = "New Layer";
    bool showNewLayerModal = false;
};

//this tracks all ocurs used 
extern const ImU32 kTrackPalette[9];

//workspace class
class AnimationWorkspace
{
public:
    static AnimWorkspaceState  s_state;
    static AnimWorkspaceState& State() { return s_state; }

    // GetEditEntityTransform — rotation stored as glm::quat in keyframes
    static bool GetEditEntityTransform(glm::vec3& pos, glm::quat& rot, glm::vec3& scale)
    {
        if (!s_registry || !s_registry->valid(s_state.editEntity)) return false;
        if (!s_registry->all_of<Transform>(s_state.editEntity))    return false;
        auto& t = s_registry->get<Transform>(s_state.editEntity);
        pos   = t.pos;
        rot   = t.rot;       // quaternion directly
        scale = t.scale;
        return true;
    }
   // for other cpp to use them this is just public thing they can see and use 
    static void Draw(entt::registry* registry, Renderer* renderer, bool isPlayMode,
                     float px, float py, float pw, float ph);
    static void OpenForEntity(entt::entity e, int clipIndex = -1);

    static Animator*            ResolveAnimator   (entt::registry* registry);
    static AnimatorController*  ResolveController (entt::registry* registry);
    static std::string          EntityName        (entt::registry* registry, entt::entity e);
    static void                 EnsureController  (entt::registry* registry, entt::entity e);

    // Colour constants
    static constexpr ImU32 kAccent    = IM_COL32(224,120, 32,255);
    static constexpr ImU32 kPurple    = IM_COL32(148, 88,218,255);
    static constexpr ImU32 kTeal      = IM_COL32( 32,180,160,255);
    static constexpr ImU32 kGreen     = IM_COL32( 56,188, 80,255);
    static constexpr ImU32 kRed       = IM_COL32(218, 56, 56,255);
    static constexpr ImU32 kCyan      = IM_COL32( 44,188,216,255);
    static constexpr ImU32 kBgBase    = IM_COL32(  8,  8,  8,255);
    static constexpr ImU32 kBgPanel   = IM_COL32( 16, 16, 18,255);
    static constexpr ImU32 kBgRaised  = IM_COL32( 24, 24, 27,255);
    static constexpr ImU32 kBorderMid = IM_COL32( 48, 48, 54,255);
    static constexpr ImU32 kText1     = IM_COL32(205,205,210,255);
    static constexpr ImU32 kText2     = IM_COL32(118,118,126,255);
    static constexpr ImU32 kText3     = IM_COL32( 62, 62, 68,255);

private:
    static void DrawToolbar        (Animator* anim, float w);
    static void DrawClipLibrary    (Animator* anim, float w, float h);
    static void DrawTimeline       (Animator* anim, float x, float y, float w, float h);
    static void DrawGraphEditor    (AnimatorController* ctrl, float x, float y, float w, float h);
    static void DrawParameterEditor(AnimatorController* ctrl, float w, float h);
    static void DrawLayerEditor    (AnimatorController* ctrl, float w, float h);
    static void DrawTransitionInspector(
        AnimatorController* ctrl, AnimLayer* layer,
        float panelW, float h,
        float startX = 0.f, float startY = 0.f);
    static void DrawImportPanel(Animator* anim, AnimatorController* ctrl);

    static void ModalNewClip      (Animator* anim);
    static void ModalTrimClip     (Animator* anim);
    static void ModalLoopClip     (Animator* anim);
    static void ModalResampleClip (Animator* anim);
    static void ModalNewState     (AnimLayer* layer);
    static void DrawStateNode(AnimLayer* layer, int stateIdx,
                              float canvasOriginX, float canvasOriginY, float zoom);
    static void DrawTransitionArrow(float x0, float y0, float x1, float y1,
                                    bool selected, bool isCurrent, ImU32 col);

    static ImVec2 CanvasToScreen(float cx, float cy, float originX, float originY, float zoom);
    static ImVec2 ScreenToCanvas(float sx, float sy, float originX, float originY, float zoom);
};


//helpers -- they are in workspace cpp 
void HRule(float alpha = 0.22f);
void TextAccent(const char* text, ImU32 col);
bool BtnSmall(const char* label, ImU32 col, ImVec2 size = ImVec2(0,0));