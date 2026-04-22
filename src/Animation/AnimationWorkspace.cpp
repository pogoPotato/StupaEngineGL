
#include "AnimationWorkspace.h"
#include "AnimationImporter.h"
#include "AnimationSystem.h"
#include "imgui.h"
#include "logger.h"
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <string>

// static state instance
AnimWorkspaceState AnimationWorkspace::s_state;

// Global flag so SceneManager debug draw can read it
bool g_showBoneVisualization = false;

//yeah theme i went for theme that sucks but is easy for eyes kkk
#define WS_BG_BASE    IM_COL32( 10, 10, 12,255)
#define WS_BG_PANEL   IM_COL32( 16, 16, 18,255)
#define WS_BG_RAISED  IM_COL32( 24, 24, 27,255)
#define WS_BG_CANVAS  IM_COL32(  6,  6,  8,255)
#define WS_BORDER     IM_COL32( 48, 48, 54,255)
#define WS_BORDER_HI  IM_COL32( 72, 72, 82,255)
#define WS_ACCENT     IM_COL32(199, 82, 42,255)
#define WS_ACCENT_LIT IM_COL32(220,105, 62,255)
#define WS_TEAL       IM_COL32(116,168,146,255)
#define WS_TEAL_DIM   IM_COL32(116,168,146, 40)
#define WS_GREEN      IM_COL32( 56,188, 80,255)
#define WS_GREEN_DIM  IM_COL32( 56,188, 80, 40)
#define WS_RED        IM_COL32(218, 56, 56,255)
#define WS_RED_DIM    IM_COL32(218, 56, 56, 40)
#define WS_CYAN       IM_COL32( 44,188,216,255)
#define WS_CYAN_DIM   IM_COL32( 44,188,216, 40)
#define WS_GOLD       IM_COL32(229,193,133,255)
#define WS_GOLD_DIM   IM_COL32(229,193,133, 40)
#define WS_TEXT0      IM_COL32(251,242,196,255)
#define WS_TEXT1      IM_COL32(198,190,172,255)
#define WS_TEXT2      IM_COL32(112,106, 94,255)
#define WS_TEXT3      IM_COL32( 52, 50, 46,255)


static const ImU32 kAccent  = IM_COL32(199, 82, 42,255);
static const ImU32 kPurple  = IM_COL32(148, 88,218,255);
static const ImU32 kTeal    = IM_COL32(116,168,146,255);
static const ImU32 kGreen   = IM_COL32( 56,188, 80,255);
static const ImU32 kRed     = IM_COL32(218, 56, 56,255);
static const ImU32 kCyan    = IM_COL32( 44,188,216,255);
static const ImU32 kText2   = IM_COL32(112,106, 94,255);

entt::registry* s_registry = nullptr;

const ImU32 kTrackPalette[9] = {
    IM_COL32(220, 80, 80,255), IM_COL32( 80,200, 80,255), IM_COL32( 80,130,255,255),
    IM_COL32(220,150, 60,255), IM_COL32(160,220, 80,255), IM_COL32( 80,210,210,255),
    IM_COL32(200, 80,200,255), IM_COL32(190,190, 60,255), IM_COL32( 80,180,180,255),
};

// ui helpers   
static void WSHRule(float a = 0.22f)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    float  w = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y),
        IM_COL32(48, 48, 54, (int)(255 * a)), 1.f);
    ImGui::Dummy(ImVec2(0, 1.f));
}

static bool WSBtn(const char* lbl, ImU32 col, ImVec2 sz = ImVec2(0, 0))
{
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(c.x, c.y, c.z, 0.15f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(c.x, c.y, c.z, 0.28f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(c.x, c.y, c.z, 0.45f));
    ImGui::PushStyleColor(ImGuiCol_Text,          c);
    bool r = ImGui::Button(lbl, sz);
    ImGui::PopStyleColor(4);
    return r;
}

static void WSLabel(const char* text, ImU32 col)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(col));
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}

//public helpers for consistent styling of text and buttons in the workspace
void TextAccent(const char* text, ImU32 col) { WSLabel(text, col); }
bool BtnSmall(const char* label, ImU32 col, ImVec2 size) { return WSBtn(label, col, size); }

//helper to resolve the Animator from the registry and current edit entity, used by multiple panels
Animator* AnimationWorkspace::ResolveAnimator(entt::registry* registry)
{
    auto& st = s_state;
    if (!registry || st.editEntity == entt::null) return nullptr;
    if (!registry->valid(st.editEntity))          return nullptr;
    if (!registry->all_of<Animator>(st.editEntity)) return nullptr;
    return &registry->get<Animator>(st.editEntity);
}

AnimatorController* AnimationWorkspace::ResolveController(entt::registry* registry)
{
    auto& st = s_state;
    if (!registry || st.editEntity == entt::null) return nullptr;
    if (!registry->valid(st.editEntity))          return nullptr;
    if (!registry->all_of<AnimatorController>(st.editEntity)) return nullptr;
    return &registry->get<AnimatorController>(st.editEntity);
}

std::string AnimationWorkspace::EntityName(entt::registry* registry, entt::entity e)
{
    if (!registry || !registry->valid(e)) return "None";
    if (registry->all_of<Name>(e)) return registry->get<Name>(e).value;
    return "Entity";
}

void AnimationWorkspace::EnsureController(entt::registry* registry, entt::entity e)
{
    if (!registry || !registry->valid(e)) return;
    if (!registry->all_of<AnimatorController>(e))
    {
        registry->emplace<AnimatorController>(e, AnimatorController::CreateDefault());
        LOG_SUCCESS("Created AnimatorController on: " + EntityName(registry, e));
    }
}

// get the transform of the edit entity, used for scrubbing and previewing in the timeline and graph panels
static bool GetEditEntityTransform(glm::vec3& outPos, glm::quat& outRot, glm::vec3& outScale)
{
    auto& st = AnimationWorkspace::s_state;
    if (!s_registry || !s_registry->valid(st.editEntity)) return false;
    if (!s_registry->all_of<Transform>(st.editEntity))    return false;
    auto& tf = s_registry->get<Transform>(st.editEntity);
    outPos   = tf.pos;
    outRot   = tf.rot;
    outScale = tf.scale;
    return true;
}

//open entity in the workspace, called from SceneManager when user clicks "Edit Animation" button on an entity with AnimatorController
void AnimationWorkspace::OpenForEntity(entt::entity e, int clipIndex)
{
    s_state.editEntity   = e;
    s_state.isOpen       = true;
    s_state.selectedClip = clipIndex;
    if (clipIndex >= 0) s_state.activeTab = 0;
}

//actual draw calls for the workspace, called from SceneManager when workspace is open
void AnimationWorkspace::Draw(
    entt::registry* registry,
    Renderer*        /*renderer*/,
    bool             isPlayMode,
    float px, float py, float pw, float ph)
{
    auto& st = s_state;
    if (!st.isOpen) return;

    s_registry = registry;

    Animator*           anim = ResolveAnimator(registry);
    AnimatorController* ctrl = ResolveController(registry);

    const float TBH  = 28.f;
    const float LIBW = 180.f;

    // ── Top toolbar ──────────────────────────────────────────────────────────
    {
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 4.f);
        ImGui::SetCursorPosX(8.f);
        WSLabel("Entity:", WS_TEXT2);
        ImGui::SameLine(0, 4);
        std::string ename = EntityName(registry, st.editEntity);
        WSLabel(ename.c_str(), WS_TEXT0);
        ImGui::SameLine(0, 12);

        if (WSBtn(g_showBoneVisualization ? "Bones ON##bv" : "Bones OFF##bv", WS_TEAL, ImVec2(76, 18)))
            g_showBoneVisualization = !g_showBoneVisualization;
        ImGui::SameLine(0, 4);

        if (!ctrl)
        {
            if (WSBtn("+ Controller##ac", WS_ACCENT, ImVec2(90, 18)))
                EnsureController(registry, st.editEntity);
            ImGui::SameLine(0, 4);
        }

        if (WSBtn("Import FBX##imp", WS_GOLD, ImVec2(82, 18)))
        {
            st.activeTab = 0;
            ImGui::OpenPopup("##AnimImportPopup");
        }
        ImGui::SameLine(0, 4);

        if (anim)
        {
            if (!isPlayMode)
            {
                if (anim->isPlaying)
                {
                    if (WSBtn("■ Stop##ws", WS_RED, ImVec2(60, 18))) anim->isPlaying = false;
                }
                else
                {
                    if (WSBtn("▶ Play##ws", WS_GREEN, ImVec2(60, 18)))
            {
                if (anim->currentAnimationIndex < 0 && !anim->animations.empty())
                    anim->currentAnimationIndex = 0;
                if (st.selectedClip < 0 && anim->currentAnimationIndex >= 0)
                    st.selectedClip = anim->currentAnimationIndex;
                anim->isPlaying = true;
            }
                }
            }
            else
            {
                ImGui::BeginDisabled();
                ImGui::Button("▶ Play##wsd", ImVec2(60, 18));
                ImGui::EndDisabled();
            }
        }
    }

    WSHRule();
    DrawImportPanel(anim, ctrl);

    // tabs
    float tabH = ImGui::GetTextLineHeight() + 10.f;
    ImGui::PushStyleColor(ImGuiCol_Tab,                ImGui::ColorConvertU32ToFloat4(WS_BG_BASE));
    ImGui::PushStyleColor(ImGuiCol_TabHovered,         ImGui::ColorConvertU32ToFloat4(WS_BG_RAISED));
    ImGui::PushStyleColor(ImGuiCol_TabActive,          ImGui::ColorConvertU32ToFloat4(IM_COL32(199,82,42,40)));
    ImGui::PushStyleColor(ImGuiCol_TabUnfocused,       ImGui::ColorConvertU32ToFloat4(WS_BG_BASE));
    ImGui::PushStyleColor(ImGuiCol_TabUnfocusedActive, ImGui::ColorConvertU32ToFloat4(WS_BG_RAISED));

    if (ImGui::BeginTabBar("##wstabs"))
    {
        if (ImGui::BeginTabItem("Timeline")) { st.activeTab = 0; ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Graph"))    { st.activeTab = 1; ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Layers"))   { st.activeTab = 2; ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Params"))   { st.activeTab = 3; ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::PopStyleColor(5);

    float contentH = ph - TBH - tabH - 36.f;
    if (contentH < 40.f) contentH = 40.f;
    float contentW = pw;

    //tabs content -- i dont know how to make this cleaner tbh, maybe should be split into separate functions or something, but it works for now and is pretty straightforward sooooo
    switch (st.activeTab)
    {
        case 0:
        {
            ImGui::BeginChild("##wslib", ImVec2(LIBW, contentH), false);
            DrawClipLibrary(anim, LIBW, contentH);
            ImGui::EndChild();

            ImGui::SameLine(0, 0);

            float tlW = contentW - LIBW;
            ImGui::BeginChild("##wstl", ImVec2(tlW, contentH), false,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            DrawTimeline(anim, 0.f, 0.f, tlW, contentH);
            ImGui::EndChild();
            break;
        }
        case 1:
        {
            // FIX 2 (same): Graph editor also uses GetWindowPos() internally
            ImGui::BeginChild("##wsgraph", ImVec2(contentW, contentH), false,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            DrawGraphEditor(ctrl, 0.f, 0.f, contentW, contentH);
            ImGui::EndChild();
            break;
        }
        case 2:
        {
            ImGui::BeginChild("##wslayers", ImVec2(contentW, contentH), false);
            DrawLayerEditor(ctrl, contentW, contentH);
            ImGui::EndChild();
            break;
        }
        case 3:
        {
            ImGui::BeginChild("##wsparams", ImVec2(contentW, contentH), false);
            DrawParameterEditor(ctrl, contentW, contentH);
            ImGui::EndChild();
            break;
        }
    }
    ModalNewClip(anim);
    ModalTrimClip(anim);
    ModalLoopClip(anim);
    ModalResampleClip(anim);
}
//clip lib
void AnimationWorkspace::DrawClipLibrary(Animator* anim, float w, float h)
{
    auto& st  = s_state;
    auto* dl  = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();

    float hH = ImGui::GetTextLineHeight() + 8.f;
    dl->AddRectFilled(wp, ImVec2(wp.x + w, wp.y + hH), WS_BG_BASE);
    dl->AddLine(ImVec2(wp.x, wp.y + hH), ImVec2(wp.x + w, wp.y + hH), WS_BORDER, 1.f);
    ImGui::SetCursorPosX(6.f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.f);
    WSLabel("Clips", WS_TEXT0);
    ImGui::SameLine(w - 24.f);
    if (WSBtn("+##nc", WS_TEAL, ImVec2(16, 16))) st.showNewClipModal = true;
    ImGui::Dummy(ImVec2(0, 2.f));

    if (!anim)
    {
        ImGui::SetCursorPosX(6.f);
        WSLabel("No animator", WS_TEXT3);
        return;
    }

    for (int i = 0; i < (int)anim->animations.size(); i++)
    {
        auto& clip     = anim->animations[i];
        bool  selected = (st.selectedClip == i);
        bool  playing  = (anim->currentAnimationIndex == i);

        float rowH = 36.f;
        ImVec2 rMin = ImGui::GetCursorScreenPos();
        ImVec2 rMax = ImVec2(rMin.x + w, rMin.y + rowH);

        if (selected)
            dl->AddRectFilled(rMin, rMax, IM_COL32(199, 82, 42, 22));
        else if (ImGui::IsMouseHoveringRect(rMin, rMax))
            dl->AddRectFilled(rMin, rMax, IM_COL32(255, 255, 255, 8));

        if (selected)
            dl->AddRectFilled(rMin, ImVec2(rMin.x + 2.f, rMax.y), WS_ACCENT);

        if (playing)
            dl->AddCircleFilled(ImVec2(rMin.x + 10.f, rMin.y + rowH * 0.5f), 3.5f, WS_GREEN);
        else
            dl->AddCircleFilled(ImVec2(rMin.x + 10.f, rMin.y + rowH * 0.5f), 3.5f, WS_BORDER);

        ImGui::SetCursorScreenPos(ImVec2(rMin.x + 18.f, rMin.y + 4.f));
        if (st.renamingTrack == i)
        {
            ImGui::SetNextItemWidth(w - 22.f);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(12, 12, 15, 255));
            if (ImGui::InputText("##cren", st.renameTrackBuf, 128,
                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll))
            {
                clip.name = st.renameTrackBuf;
                st.renamingTrack = -1;
            }
            ImGui::PopStyleColor();
            if (!ImGui::IsItemActive() && !ImGui::IsItemHovered())
                st.renamingTrack = -1;
        }
        else
        {
            std::string dn = clip.name.size() > 16 ? clip.name.substr(0, 13) + "..." : clip.name;
            ImGui::PushStyleColor(ImGuiCol_Text, selected
                ? ImGui::ColorConvertU32ToFloat4(WS_TEXT0)
                : ImGui::ColorConvertU32ToFloat4(WS_TEXT1));
            ImGui::TextUnformatted(dn.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::SetCursorScreenPos(ImVec2(rMin.x + 18.f, rMin.y + 20.f));
        char dbuf[32];
        snprintf(dbuf, 32, "%.2fs  %d trk", clip.duration, (int)clip.tracks.size());
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(WS_TEXT3));
        ImGui::TextUnformatted(dbuf);
        ImGui::PopStyleColor();

        ImGui::SetCursorScreenPos(rMin);
        ImGui::InvisibleButton(("##cls" + std::to_string(i)).c_str(), ImVec2(w, rowH));

        if (ImGui::IsItemClicked())
        {
            st.selectedClip = i;
            if (anim) anim->currentAnimationIndex = i;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
        {
            st.renamingTrack = i;
            strncpy(st.renameTrackBuf, clip.name.c_str(), 127);
        }

        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
        {
            st.dndClipIndex = i;
            ImGui::SetDragDropPayload("ANIM_CLIP", &i, sizeof(int));
            WSLabel(("  Clip: " + clip.name).c_str(), WS_ACCENT);
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginPopupContextItem(("##clctx" + std::to_string(i)).c_str()))
        {
            WSLabel(clip.name.c_str(), WS_ACCENT); WSHRule(0.4f);
            if (ImGui::MenuItem("Play"))
            {
                anim->currentAnimationIndex = i;
                anim->currentTime           = 0.f;
                anim->isPlaying             = true;
            }
            if (ImGui::MenuItem("Rename"))
            {
                st.renamingTrack = i;
                strncpy(st.renameTrackBuf, clip.name.c_str(), 127);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Trim..."))     { st.selectedClip = i; st.trimStart = 0.f; st.trimEnd = clip.duration; st.showTrimModal = true; }
            if (ImGui::MenuItem("Loop x2..."))  { st.selectedClip = i; st.showLoopModal = true; }
            if (ImGui::MenuItem("Resample...")) { st.selectedClip = i; st.showResampleModal = true; }
            ImGui::Separator();
            if (ImGui::MenuItem("Export JSON"))
            {
                std::string path = clip.name + ".anim.json";
                if (AnimationImporter::ExportClipToJson(clip, path))
                    LOG_SUCCESS("Exported: " + path);
                else
                    LOG_ERROR("Export failed: " + path);
            }
            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(WS_RED));
            if (ImGui::MenuItem("Delete"))
            {
                anim->animations.erase(anim->animations.begin() + i);
                if (st.selectedClip >= (int)anim->animations.size())
                    st.selectedClip = (int)anim->animations.size() - 1;
                if (anim->currentAnimationIndex >= (int)anim->animations.size())
                    anim->currentAnimationIndex = -1;
                ImGui::PopStyleColor();
                ImGui::EndPopup();
                dl->AddLine(ImVec2(rMin.x, rMax.y - 1), ImVec2(rMax.x, rMax.y - 1), WS_BORDER, 1.f);
                break;
            }
            ImGui::PopStyleColor();
            ImGui::EndPopup();
        }

        dl->AddLine(ImVec2(rMin.x, rMax.y - 1), ImVec2(rMax.x, rMax.y - 1), WS_BORDER, 1.f);
    }
}


void AnimationWorkspace::DrawTimeline(
    Animator* anim,
    float x, float y, float w, float h)
{
    auto& st = s_state;
    auto* dl = ImGui::GetWindowDrawList();
    // wPos is the child window's top-left in screen space — correct
    ImVec2 wPos = ImGui::GetWindowPos();

    const float PROP_COL = 140.0f;
    const float RULER_H  = 22.0f;
    const float FOOTER   = 16.0f;

    //empty state
    if (!anim || st.selectedClip < 0 || st.selectedClip >= (int)anim->animations.size())
    {
        float cx = w * 0.5f - 130.f;
        float cy = h * 0.5f - 30.f;
        ImGui::SetCursorPos(ImVec2(cx, cy));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.24f,0.24f,0.27f,1.f));
        ImGui::TextUnformatted("No clip selected.");
        ImGui::Dummy(ImVec2(0, 6));
        ImGui::SetCursorPos(ImVec2(w * 0.5f - 80.f, h * 0.5f));
        ImGui::PopStyleColor();
        if (anim)
        {
            if (BtnSmall("+ New Clip##tlempty", kPurple, ImVec2(160.f, 24.f)))
                st.showNewClipModal = true;
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.24f,0.24f,0.27f,1.f));
            ImGui::TextUnformatted("Select an entity with an Animator component.");
            ImGui::PopStyleColor();
        }
        return;
    }

    Animation& clip   = anim->animations[st.selectedClip];
    float pxPerSec    = 80.0f * st.zoom;
    float clipDur     = std::max(0.001f, clip.duration);
    float visStart    = st.scrollX;

    float visW  = (w - PROP_COL) / pxPerSec;
    float maxSc = std::max(0.f, clipDur - visW);

    //ruler background
    ImVec2 rMin = ImVec2(wPos.x + x, wPos.y + y);
    ImVec2 rMax = ImVec2(rMin.x + w, rMin.y + RULER_H);
    dl->AddRectFilled(rMin, rMax, IM_COL32(7,7,9,255));
    dl->AddLine(ImVec2(rMin.x, rMax.y), ImVec2(rMax.x, rMax.y), IM_COL32(48,48,54,255), 1.f);

    float cEndX = rMin.x + PROP_COL + (clipDur - visStart) * pxPerSec;
    dl->AddRectFilled(
        ImVec2(rMin.x + PROP_COL, rMin.y),
        ImVec2(std::min(cEndX, rMax.x), rMax.y),
        IM_COL32(148,88,218,20));

    float tickStep = 0.5f / st.zoom;
    if      (tickStep >= 2.f)   tickStep = floorf(tickStep);
    else if (tickStep >= 1.f)   tickStep = 1.f;
    else if (tickStep >= 0.5f)  tickStep = 0.5f;
    else if (tickStep >= 0.25f) tickStep = 0.25f;
    else if (tickStep >= 0.1f)  tickStep = 0.1f;
    else                        tickStep = 0.05f;
    if (tickStep < 0.05f)       tickStep = 0.05f;

    for (float t = 0.f; t <= clipDur + tickStep; t += tickStep)
    {
        float ppx = rMin.x + PROP_COL + (t - visStart) * pxPerSec;
        if (ppx < rMin.x + PROP_COL || ppx > rMax.x) continue;
        bool major = (fmodf(t, tickStep * 4.f) < 0.001f || t == 0.f);
        dl->AddLine(
            ImVec2(ppx, rMax.y - (major ? RULER_H * .55f : RULER_H * .28f)),
            ImVec2(ppx, rMax.y),
            major ? IM_COL32(66,66,74,255) : IM_COL32(34,34,38,255), 1.f);
        if (major)
        {
            char tb[16]; snprintf(tb, 16, "%.2f", t);
            dl->AddText(ImVec2(ppx + 2.f, rMin.y + 3.f), IM_COL32(62,62,68,255), tb);
        }
    }

    // Property column header (clip name editor)
    {
        ImVec2 pMin = ImVec2(wPos.x + x, wPos.y + y);
        dl->AddRectFilled(pMin, ImVec2(pMin.x + PROP_COL, pMin.y + RULER_H), IM_COL32(11,11,13,255));
        dl->AddLine(ImVec2(pMin.x + PROP_COL, pMin.y),
                    ImVec2(pMin.x + PROP_COL, pMin.y + RULER_H), IM_COL32(48,48,54,255), 1.f);

        if (st.lastEditedClip != st.selectedClip)
        {
            strncpy(st.clipNameBuf, clip.name.c_str(), 127);
            st.lastEditedClip = st.selectedClip;
        }
        ImGui::SetCursorPos(ImVec2(x + 2.f, y + 2.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg,  IM_COL32(12,12,14,255));
        ImGui::PushStyleColor(ImGuiCol_Text,      ImVec4(0.58f,0.34f,0.85f,1.f));
        ImGui::PushStyleColor(ImGuiCol_Border,    IM_COL32(148,88,218,80));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
        ImGui::SetNextItemWidth(PROP_COL - 4.f);
        if (ImGui::InputText("##cnm2", st.clipNameBuf, 128, ImGuiInputTextFlags_EnterReturnsTrue))
            clip.name = st.clipNameBuf;
        ImGui::PopStyleColor(3); ImGui::PopStyleVar();
    }

  
    float trackStartY = y + RULER_H;
    float trackAreaH  = h - RULER_H - FOOTER;

    ImVec2 pcMin = ImVec2(wPos.x + x, wPos.y + trackStartY);
    ImVec2 pcMax = ImVec2(pcMin.x + PROP_COL, pcMin.y + trackAreaH);
    dl->AddRectFilled(pcMin, pcMax, IM_COL32(11,11,13,255));
    dl->AddLine(ImVec2(pcMax.x, pcMin.y), ImVec2(pcMax.x, pcMax.y), IM_COL32(48,48,54,255), 1.f);

    // Duration drag
    ImGui::SetCursorPos(ImVec2(x + 2.f, trackStartY + 2.f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.047f,0.047f,0.055f,1.f));
    ImGui::SetNextItemWidth(PROP_COL - 4.f);
    if (ImGui::DragFloat("##cdur2", &clip.duration, 0.01f, 0.01f, 600.f, "dur %.2fs"))
        clip.duration = std::max(0.01f, clip.duration);
    ImGui::PopStyleColor();

    ImGui::SetCursorPos(ImVec2(x, trackStartY + 24.f));
    ImGui::BeginChild("##trkscrl2",
        ImVec2(w, trackAreaH - 24.f - 18.f),
        false, ImGuiWindowFlags_HorizontalScrollbar);

    int numTracks = (int)clip.tracks.size();
    for (int ti = 0; ti < numTracks; ti++)
    {
        AnimationTrack& track = clip.tracks[ti];
        ImU32 tCol = kTrackPalette[ti % 9];
        float rowY = (float)ti * st.trackH;

        ImGui::SetCursorPosY(rowY);
        // GetCursorScreenPos() inside the child child is always correct
        ImVec2 trMin = ImGui::GetCursorScreenPos();
        float  trW   = ImGui::GetContentRegionAvail().x;

        bool rowHov = ImGui::IsMouseHoveringRect(trMin, ImVec2(trMin.x + trW, trMin.y + st.trackH));

        auto* tdl = ImGui::GetWindowDrawList();
        tdl->AddRectFilled(trMin, ImVec2(trMin.x + trW, trMin.y + st.trackH),
            rowHov ? IM_COL32(22,22,25,255) : IM_COL32(16,16,19,255));
        tdl->AddLine(ImVec2(trMin.x, trMin.y + st.trackH - 1),
                     ImVec2(trMin.x + trW, trMin.y + st.trackH - 1),
                     IM_COL32(24,24,27,255), 1.f);
        tdl->AddRectFilled(ImVec2(trMin.x, trMin.y + 2.f),
                           ImVec2(trMin.x + 3.f, trMin.y + st.trackH - 2.f), tCol);

        float textY = trMin.y + (st.trackH - ImGui::GetTextLineHeight()) * 0.5f;

        if (st.renamingTrack == ti)
        {
            ImGui::SetCursorScreenPos(ImVec2(trMin.x + 7.f, trMin.y + 2.f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.047f,0.047f,0.055f,1.f));
            ImGui::SetNextItemWidth(PROP_COL - 12.f);
            bool done = ImGui::InputText(("##brn2_" + std::to_string(ti)).c_str(),
                st.renameTrackBuf, 128, ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::PopStyleColor();
            if (done || (!ImGui::IsItemActive() && ImGui::IsMouseClicked(0) &&
                !ImGui::IsMouseHoveringRect(trMin, ImVec2(trMin.x + PROP_COL, trMin.y + st.trackH))))
            {
                track.boneName   = st.renameTrackBuf;
                st.renamingTrack = -1;
            }
        }
        else
        {
            tdl->AddText(ImVec2(trMin.x + 9.f, textY),
                (st.selectedTrack == ti) ? kAccent : kText2,
                track.boneName.c_str());
        }

        ImGui::SetCursorScreenPos(trMin);
        ImGui::InvisibleButton(("##ts2_" + std::to_string(ti)).c_str(), ImVec2(PROP_COL, st.trackH));
        if (ImGui::IsItemClicked()) st.selectedTrack = ti;
        if (ImGui::IsMouseDoubleClicked(0) && ImGui::IsItemHovered())
        {
            st.renamingTrack = ti;
            strncpy(st.renameTrackBuf, track.boneName.c_str(), 127);
        }

        float laneX = trMin.x + PROP_COL;
        float laneW = trW - PROP_COL;

        // Grid lines
        for (float t2 = 0.f; t2 <= clipDur + tickStep; t2 += tickStep)
        {
            float ppx = laneX + (t2 - visStart) * pxPerSec;
            if (ppx < laneX || ppx > laneX + laneW) continue;
            bool major2 = (fmodf(t2, tickStep * 4.f) < 0.001f || t2 == 0.f);
            tdl->AddLine(ImVec2(ppx, trMin.y), ImVec2(ppx, trMin.y + st.trackH),
                major2 ? IM_COL32(34,34,38,255) : IM_COL32(24,24,27,255), 1.f);
        }

        // Keyframe diamonds
        for (int ki = 0; ki < (int)track.keyframes.size(); ki++)
        {
            AnimationKeyframe& kf = track.keyframes[ki];
            float kpx = laneX + (kf.time - visStart) * pxPerSec;
            if (kpx < laneX - 8 || kpx > laneX + laneW + 8) continue;
            float cy2  = trMin.y + st.trackH * 0.5f;
            float ds   = std::max(4.f, st.trackH * 0.18f);
            bool  kfSel = (st.selectedTrack == ti && st.selectedKeyframe == ki);

            ImVec2 diamond[4] = {
                ImVec2(kpx, cy2 - ds), ImVec2(kpx + ds, cy2),
                ImVec2(kpx, cy2 + ds), ImVec2(kpx - ds, cy2),
            };
            tdl->AddConvexPolyFilled(diamond, 4, kfSel ? kAccent : tCol);
            tdl->AddPolyline(diamond, 4, IM_COL32(0,0,0,160), true, 1.f);
            if (kfSel) tdl->AddPolyline(diamond, 4, kAccent, true, 2.f);

            ImVec2 hitMin = ImVec2(kpx - 8, cy2 - 8), hitMax = ImVec2(kpx + 8, cy2 + 8);
            if (ImGui::IsMouseHoveringRect(hitMin, hitMax))
            {
                tdl->AddConvexPolyFilled(diamond, 4, IM_COL32(255,157,64,255));
                ImGui::BeginTooltip();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.88f,0.47f,0.13f,1.f));
                ImGui::Text("Key %d  [%s]", ki, track.boneName.c_str());
                ImGui::PopStyleColor();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.46f,0.46f,0.49f,1.f));
                ImGui::Text("t=%.4fs", kf.time);
                ImGui::Text("pos  %.3f %.3f %.3f", kf.position.x, kf.position.y, kf.position.z);
                ImGui::Text("rot  %.3f %.3f %.3f %.3f",
                    kf.rotation.x, kf.rotation.y, kf.rotation.z, kf.rotation.w);
                ImGui::Text("scl  %.3f %.3f %.3f", kf.scale.x, kf.scale.y, kf.scale.z);
                ImGui::PopStyleColor();
                ImGui::EndTooltip();
                if (ImGui::IsMouseClicked(0)) { st.selectedTrack = ti; st.selectedKeyframe = ki; }
                if (ImGui::IsMouseClicked(1))
                {
                    track.keyframes.erase(track.keyframes.begin() + ki);
                    if (st.selectedKeyframe == ki) st.selectedKeyframe = -1;
                    break;
                }
            }
        }

        // Click lane → insert keyframe
        if (rowHov
            && ImGui::IsMouseHoveringRect(ImVec2(laneX, trMin.y), ImVec2(laneX + laneW, trMin.y + st.trackH))
            && ImGui::IsMouseClicked(0)
            && !ImGui::IsAnyItemActive())
        {
            float clickT = (ImGui::GetMousePos().x - laneX) / pxPerSec + visStart;
            if (st.snapToFrame) clickT = roundf(clickT * 24.f) / 24.f;
            if (clickT >= 0.f && clickT <= clipDur)
            {
                AnimationKeyframe nkf;
                nkf.time  = clickT;
                nkf.scale = {1.f, 1.f, 1.f};
                GetEditEntityTransform(nkf.position, nkf.rotation, nkf.scale);

                auto it = std::lower_bound(track.keyframes.begin(), track.keyframes.end(), nkf,
                    [](const AnimationKeyframe& a, const AnimationKeyframe& b){ return a.time < b.time; });
                int idx = (int)(it - track.keyframes.begin());
                track.keyframes.insert(it, nkf);
                st.selectedTrack    = ti;
                st.selectedKeyframe = idx;
            }
        }

        ImGui::SetCursorScreenPos(ImVec2(trMin.x, trMin.y + st.trackH));
        ImGui::Dummy(ImVec2(trW, 0.f));
    }

    // + Track / - Track buttons
    ImVec2 addPos = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(addPos.x + 4.f, addPos.y + 4.f));
    if (BtnSmall("+ Track##atr2", kPurple, ImVec2(PROP_COL - 8.f, 18.f)))
    {
        AnimationTrack nt;
        if (s_registry && s_registry->valid(st.editEntity) && s_registry->all_of<Name>(st.editEntity))
            nt.boneName = s_registry->get<Name>(st.editEntity).value + "_" + std::to_string(numTracks);
        else
            nt.boneName = "bone_" + std::to_string(numTracks);
        clip.tracks.push_back(nt);
        st.selectedTrack = (int)clip.tracks.size() - 1;
    }
    if (numTracks > 0 && st.selectedTrack >= 0 && st.selectedTrack < numTracks)
    {
        ImGui::SameLine(0, 4);
        if (BtnSmall("-##rtr2", kRed, ImVec2(18.f, 18.f)))
        {
            clip.tracks.erase(clip.tracks.begin() + st.selectedTrack);
            st.selectedTrack    = std::min(st.selectedTrack, (int)clip.tracks.size() - 1);
            st.selectedKeyframe = -1;
        }
    }

    ImGui::EndChild(); // ##trkscrl2

    //keyframe editor
    if (st.selectedTrack >= 0 && st.selectedTrack < (int)clip.tracks.size()
        && st.selectedKeyframe >= 0
        && st.selectedKeyframe < (int)clip.tracks[st.selectedTrack].keyframes.size())
    {
        AnimationKeyframe& skf = clip.tracks[st.selectedTrack].keyframes[st.selectedKeyframe];
        float edW = 212.f, edH = 168.f;
        // Position relative to the child window (wPos + local offset)
        float edX = glm::clamp(w - edW - 6.f, PROP_COL + 4.f, w - edW - 2.f);
        float edY = glm::clamp(RULER_H + 6.f,  2.f, h - edH - FOOTER - 4.f);
        ImVec2 e0 = ImVec2(wPos.x + edX, wPos.y + edY);
        ImVec2 e1 = ImVec2(e0.x + edW, e0.y + edH);
        dl->AddRectFilled(e0, e1, IM_COL32(8,8,11,240), 5.f);
        dl->AddRect(e0, e1, kPurple, 5.f, 0, 1.5f);

        ImGui::SetCursorPos(ImVec2(edX + 5.f, edY + 5.f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.58f,0.34f,0.85f,1.f));
        ImGui::Text("Key %d  [%s]  t=%.4fs",
            st.selectedKeyframe,
            clip.tracks[st.selectedTrack].boneName.c_str(), skf.time);
        ImGui::PopStyleColor();

        float ew = edW - 10.f;
        ImGui::SetCursorPos(ImVec2(edX + 5.f, edY + 22.f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.f, 3.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(ew);
        if (ImGui::DragFloat("##kft2", &skf.time, 0.001f, 0.f, clipDur, "t %.4f")
            && st.snapToFrame)
            skf.time = roundf(skf.time * 24.f) / 24.f;
        ImGui::SetNextItemWidth(ew);
        ImGui::DragFloat3("##kfp2", glm::value_ptr(skf.position), 0.01f, 0, 0, "p %.3f");
        glm::vec3 eu = glm::degrees(glm::eulerAngles(skf.rotation));
        ImGui::SetNextItemWidth(ew);
        if (ImGui::DragFloat3("##kfr2", glm::value_ptr(eu), 0.5f, 0, 0, "r %.1f°"))
            skf.rotation = glm::quat(glm::radians(eu));
        ImGui::SetNextItemWidth(ew);
        ImGui::DragFloat3("##kfs2", glm::value_ptr(skf.scale), 0.01f, 0, 0, "s %.3f");
        ImGui::PopStyleColor(); ImGui::PopStyleVar();

        ImGui::SetCursorPos(ImVec2(edX + 5.f, edY + edH - 48.f));
        if (BtnSmall("Overwrite from Transform##owt", kTeal, ImVec2(ew, 20.f)))
        {
            glm::vec3 p; glm::quat r; glm::vec3 s = {1,1,1};
            if (GetEditEntityTransform(p, r, s))
            {
                skf.position = p; skf.rotation = r; skf.scale = s;
                LOG_SUCCESS("Keyframe overwritten from entity transform.");
            }
            else { LOG_ERROR("No entity Transform available."); }
        }

        ImGui::SetCursorPos(ImVec2(edX + 5.f, edY + edH - 26.f));
        if (BtnSmall("Delete Key##dkf2", kRed, ImVec2(ew, 20.f)))
        {
            clip.tracks[st.selectedTrack].keyframes.erase(
                clip.tracks[st.selectedTrack].keyframes.begin() + st.selectedKeyframe);
            st.selectedKeyframe = -1;
        }
    }

    // play head
    if (anim)
    {
        float phX = rMin.x + PROP_COL + (anim->currentTime - visStart) * pxPerSec;
        if (phX >= rMin.x + PROP_COL && phX <= rMin.x + w)
        {
            float bottomY = wPos.y + h - FOOTER - 18.f;
            dl->AddLine(ImVec2(phX, rMin.y), ImVec2(phX, bottomY), IM_COL32(255,157,64,255), 1.5f);
            ImVec2 tri[3] = {
                ImVec2(phX, rMin.y + RULER_H),
                ImVec2(phX - 6, rMin.y + 4),
                ImVec2(phX + 6, rMin.y + 4)
            };
            dl->AddConvexPolyFilled(tri, 3, kAccent);
            if (ImGui::IsMouseHoveringRect(ImVec2(phX - 6, rMin.y), ImVec2(phX + 6, rMin.y + RULER_H))
                && ImGui::IsMouseDown(0))
                st.isScrubbing = true;
        }
        if (st.isScrubbing)
        {
            float nt = (ImGui::GetMousePos().x - (rMin.x + PROP_COL)) / pxPerSec + visStart;
            if (st.snapToFrame) nt = roundf(nt * 24.f) / 24.f;
            anim->currentTime = glm::clamp(nt, 0.f, clipDur);
            if (!ImGui::IsMouseDown(0)) st.isScrubbing = false;
        }
    }

    //zoom and scroll shit
    {
        float sbY   = y + h - FOOTER - 14.f;
        ImVec2 sbMin = ImVec2(wPos.x + x + PROP_COL, wPos.y + sbY);
        ImVec2 sbMax = ImVec2(wPos.x + x + w,        wPos.y + sbY + 12.f);
        dl->AddRectFilled(sbMin, sbMax, IM_COL32(8,8,10,255));

        if (maxSc > 0.f)
        {
            float tw2 = (visW / clipDur) * (sbMax.x - sbMin.x);
            float tx2 = sbMin.x + (st.scrollX / clipDur) * (sbMax.x - sbMin.x);
            dl->AddRectFilled(ImVec2(tx2, sbMin.y + 2), ImVec2(tx2 + tw2, sbMax.y - 2),
                IM_COL32(66,66,74,255), 2.f);
            if (ImGui::IsMouseHoveringRect(sbMin, sbMax) && ImGui::IsMouseDragging(0))
            {
                float dx = ImGui::GetIO().MouseDelta.x;
                st.scrollX += dx / (sbMax.x - sbMin.x) * clipDur;
                st.scrollX = glm::clamp(st.scrollX, 0.f, maxSc);
            }
        }

        if (ImGui::IsMouseHoveringRect(
            ImVec2(wPos.x + x, wPos.y + y),
            ImVec2(wPos.x + x + w, wPos.y + y + h)))
        {
            float wheel = ImGui::GetIO().MouseWheel;
            if (ImGui::GetIO().KeyCtrl)
                st.zoom = glm::clamp(st.zoom + wheel * 0.25f, 0.1f, 10.f);
            else
                st.scrollX = glm::clamp(st.scrollX - wheel * 0.12f, 0.f, maxSc);
        }

        float snapX = x + PROP_COL + 4.f;
        ImGui::SetCursorPos(ImVec2(snapX, y + h - FOOTER + 1.f));
        ImGui::PushStyleColor(ImGuiCol_Text, st.snapToFrame
            ? ImGui::ColorConvertU32ToFloat4(kAccent)
            : ImVec4(0.46f, 0.46f, 0.49f, 1.f));
        ImGui::Checkbox("##snp2", &st.snapToFrame);
        ImGui::PopStyleColor();
        ImGui::SameLine(0, 3);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.46f, 0.46f, 0.49f, 1.f));
        ImGui::TextUnformatted("Snap  |  Ctrl+Scroll=zoom  |  Click lane=insert  |  RMB diamond=delete");
        ImGui::PopStyleColor();
    }
}