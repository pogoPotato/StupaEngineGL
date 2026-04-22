//compleetly written by ai ----- i suck at ui design, i dont do ui ux well except few parts and those parts are nightmare 
//but guess what ai are helpful
// also dont ask how i managed to make them write 2000+ lines of code in 1 file
//thats a seperate story but basically i just kept asking it to write more and more code and it did without complaining and it was actually pretty good at it so yeah
// i have to inslave them ---
#include "scenemanager.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include "components.h"
#include "LightComponent.h"
#include "resources.h"
#include "imgui.h"
#include "inputManager.h"
#include "modelloader.h"
#include "sceneserializer.h"
#include "bulletPhysics.h"
#include "scriptManager.h"
#include "scriptSystem.h"
#include "logger.h"
#include "AnimationSystem.h"   
#include "AnimationWorkspace.h"
#include "guizmoManager.h"
#include <gusmo/ImGuizmo.h>
#include "DebugOverlay.h"
#include "gamebuilder.h"
#include "audioSystem.h"
#include "sceneserializer.h"

// =============================================================================
//  COLOUR PALETTE
// =============================================================================
#define C_BG_VOID      IM_COL32(  6,  6,  8,255)
#define C_BG_BASE      IM_COL32( 10, 10, 12,255)
#define C_BG_PANEL     IM_COL32( 15, 15, 18,255)
#define C_BG_RAISED    IM_COL32( 22, 21, 26,255)
#define C_BG_INPUT     IM_COL32( 12, 12, 15,255)
#define C_BG_HOVER     IM_COL32(255,255,255,  8)
#define C_BG_SEL       IM_COL32(199, 82, 42, 20)
#define C_BORDER_DIM   IM_COL32( 28, 26, 31,255)
#define C_BORDER_MID   IM_COL32( 42, 40, 46,255)
#define C_BORDER_ACT   IM_COL32( 62, 58, 68,255)
#define C_RUST         IM_COL32(199, 82, 42,255)
#define C_RUST_LIT     IM_COL32(220,105, 62,255)
#define C_RUST_HOT     IM_COL32(240,128, 80,255)
#define C_RUST_DIM     IM_COL32(199, 82, 42, 26)
#define C_RUST_MED     IM_COL32(199, 82, 42, 65)
#define C_GOLD         IM_COL32(229,193,133,255)
#define C_GOLD_DIM     IM_COL32(229,193,133, 28)
#define C_CREAM        IM_COL32(251,242,196,255)
#define C_TEAL         IM_COL32(116,168,146,255)
#define C_TEAL_LIT     IM_COL32(140,192,168,255)
#define C_TEAL_DIM     IM_COL32(116,168,146, 28)
#define C_TEAL_MED     IM_COL32(116,168,146, 65)
#define C_DTEAL        IM_COL32(  0,133,133,255)
#define C_DTEAL_LIT    IM_COL32( 18,158,158,255)
#define C_DTEAL_DIM    IM_COL32(  0,133,133, 28)
#define C_GREEN        IM_COL32( 80,185,108,255)
#define C_GREEN_DIM    IM_COL32( 80,185,108, 28)
#define C_RED          IM_COL32(200, 58, 58,255)
#define C_RED_DIM      IM_COL32(200, 58, 58, 28)
#define C_YELLOW       IM_COL32(210,178, 58,255)
#define C_TEXT_0       IM_COL32(251,242,196,255)
#define C_TEXT_1       IM_COL32(198,190,172,255)
#define C_TEXT_2       IM_COL32(112,106, 94,255)
#define C_TEXT_3       IM_COL32( 52, 50, 46,255)

// ImVec4 versions
#define V_BG_VOID      ImVec4(0.024f,0.024f,0.031f,1.00f)
#define V_BG_BASE      ImVec4(0.039f,0.039f,0.047f,1.00f)
#define V_BG_PANEL     ImVec4(0.059f,0.059f,0.071f,1.00f)
#define V_BG_RAISED    ImVec4(0.086f,0.082f,0.102f,1.00f)
#define V_BG_INPUT     ImVec4(0.047f,0.047f,0.059f,1.00f)
#define V_BORDER_DIM   ImVec4(0.110f,0.102f,0.122f,1.00f)
#define V_BORDER_MID   ImVec4(0.165f,0.157f,0.180f,1.00f)
#define V_BORDER_ACT   ImVec4(0.243f,0.227f,0.267f,1.00f)
#define V_RUST         ImVec4(0.780f,0.322f,0.165f,1.00f)
#define V_RUST_LIT     ImVec4(0.863f,0.412f,0.243f,1.00f)
#define V_RUST_HOT     ImVec4(0.941f,0.502f,0.314f,1.00f)
#define V_RUST_018     ImVec4(0.780f,0.322f,0.165f,0.18f)
#define V_RUST_034     ImVec4(0.780f,0.322f,0.165f,0.34f)
#define V_GOLD         ImVec4(0.898f,0.757f,0.522f,1.00f)
#define V_GOLD_DIM     ImVec4(0.898f,0.757f,0.522f,0.11f)
#define V_CREAM        ImVec4(0.984f,0.949f,0.769f,1.00f)
#define V_TEAL         ImVec4(0.455f,0.659f,0.573f,1.00f)
#define V_TEAL_LIT     ImVec4(0.549f,0.753f,0.659f,1.00f)
#define V_TEAL_DIM     ImVec4(0.455f,0.659f,0.573f,0.11f)
#define V_DTEAL        ImVec4(0.000f,0.522f,0.522f,1.00f)
#define V_DTEAL_LIT    ImVec4(0.071f,0.620f,0.620f,1.00f)
#define V_DTEAL_DIM    ImVec4(0.000f,0.522f,0.522f,0.11f)
#define V_GREEN        ImVec4(0.314f,0.725f,0.424f,1.00f)
#define V_GREEN_DIM    ImVec4(0.314f,0.725f,0.424f,0.11f)
#define V_RED          ImVec4(0.784f,0.227f,0.227f,1.00f)
#define V_RED_DIM      ImVec4(0.784f,0.227f,0.227f,0.11f)
#define V_YELLOW       ImVec4(0.824f,0.698f,0.227f,1.00f)
#define V_TEXT_0       ImVec4(0.984f,0.949f,0.769f,1.00f)
#define V_TEXT_1       ImVec4(0.776f,0.745f,0.675f,1.00f)
#define V_TEXT_2       ImVec4(0.439f,0.416f,0.369f,1.00f)
#define V_TEXT_3       ImVec4(0.204f,0.196f,0.180f,1.00f)
#define V_ZERO         ImVec4(0.000f,0.000f,0.000f,0.00f)


//Animation definations
extern bool g_showBoneVisualization; // defined in AnimationWorkspace.cpp
// =============================================================================
//  Panel visibility state
// =============================================================================
static bool g_showAnimPanel = false;
static bool g_showMatPanel  = false;
static bool g_showAudioPanel = false;

// Build state
static bool  g_buildSuccess   = false;
static char  g_lastBuildStatus[256] = "";

// =============================================================================
//  THEME
// =============================================================================
static void PushTheme()
{
    ImGui::PushStyleColor(ImGuiCol_WindowBg,              V_BG_PANEL);
    ImGui::PushStyleColor(ImGuiCol_ChildBg,               V_BG_BASE);
    ImGui::PushStyleColor(ImGuiCol_PopupBg,               V_BG_RAISED);
    ImGui::PushStyleColor(ImGuiCol_Border,                V_BORDER_MID);
    ImGui::PushStyleColor(ImGuiCol_BorderShadow,          V_ZERO);
    ImGui::PushStyleColor(ImGuiCol_TitleBg,               V_BG_BASE);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,         V_BG_PANEL);
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed,      V_BG_BASE);
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg,             V_BG_VOID);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg,           V_BG_VOID);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab,         V_BORDER_ACT);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered,  V_RUST_LIT);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive,   V_RUST_HOT);
    ImGui::PushStyleColor(ImGuiCol_CheckMark,             V_TEAL_LIT);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,            V_RUST);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,      V_RUST_HOT);
    ImGui::PushStyleColor(ImGuiCol_Button,                V_BG_RAISED);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,         V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,          V_RUST_034);
    ImGui::PushStyleColor(ImGuiCol_Header,                V_BG_RAISED);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,         V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,          V_RUST_034);
    ImGui::PushStyleColor(ImGuiCol_Separator,             V_BORDER_DIM);
    ImGui::PushStyleColor(ImGuiCol_SeparatorHovered,      V_RUST);
    ImGui::PushStyleColor(ImGuiCol_SeparatorActive,       V_RUST_HOT);
    ImGui::PushStyleColor(ImGuiCol_ResizeGrip,            V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_ResizeGripHovered,     V_RUST);
    ImGui::PushStyleColor(ImGuiCol_ResizeGripActive,      V_RUST_HOT);
    ImGui::PushStyleColor(ImGuiCol_Tab,                   V_BG_BASE);
    ImGui::PushStyleColor(ImGuiCol_TabHovered,            V_BG_RAISED);
    ImGui::PushStyleColor(ImGuiCol_TabActive,             V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_TabUnfocused,          V_BG_BASE);
    ImGui::PushStyleColor(ImGuiCol_TabUnfocusedActive,    V_BG_RAISED);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,               V_BG_INPUT);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,        V_BG_RAISED);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,         V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_Text,                  V_TEXT_1);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,          V_TEXT_3);
    ImGui::PushStyleColor(ImGuiCol_PlotLines,             V_TEAL);
    ImGui::PushStyleColor(ImGuiCol_PlotLinesHovered,      V_TEAL_LIT);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram,         V_RUST);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogramHovered,  V_RUST_HOT);
    ImGui::PushStyleColor(ImGuiCol_DragDropTarget,        V_GOLD);
    ImGui::PushStyleColor(ImGuiCol_NavHighlight,          V_RUST_LIT);
    ImGui::PushStyleColor(ImGuiCol_NavWindowingHighlight, V_TEXT_0);
    ImGui::PushStyleColor(ImGuiCol_NavWindowingDimBg,     ImVec4(0,0,0,.50f));
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg,      ImVec4(0,0,0,.65f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,    0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,     3.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,     2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,     4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding,      2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_TabRounding,       3.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,  1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,   0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,       ImVec2(5.f,3.f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,      ImVec2(5.f,3.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,     ImVec2(0.f,0.f));
}

static void PopTheme() { ImGui::PopStyleVar(12); ImGui::PopStyleColor(47); }

// =============================================================================
//  Shared drawing helpers
// =============================================================================
void HRule(float a)
{
    ImVec2 p=ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(p,ImVec2(p.x+ImGui::GetWindowWidth(),p.y),
        IM_COL32(42,40,46,(int)(255*a)),1.f);
    ImGui::Dummy(ImVec2(0,1.f));
}

static void PanelHeader(const char* title, float width,
                         ImU32 accentCol=C_RUST, const char* badge=nullptr)
{
    float  hH  = ImGui::GetTextLineHeight()+10.f;
    ImVec2 hMn = ImVec2(ImGui::GetWindowPos().x, ImGui::GetCursorScreenPos().y);
    ImVec2 hMx = ImVec2(hMn.x+width, hMn.y+hH);
    auto*  dl  = ImGui::GetWindowDrawList();
    dl->AddRectFilled(hMn, hMx, C_BG_BASE);
    dl->AddLine(ImVec2(hMn.x,hMx.y),ImVec2(hMx.x,hMx.y), C_BORDER_MID, 1.f);
    float aw=ImGui::CalcTextSize(title).x+18.f;
    dl->AddRectFilled(ImVec2(hMn.x,hMx.y-2.f),ImVec2(hMn.x+aw,hMx.y), accentCol);
    ImGui::Dummy(ImVec2(0,4.f));
    ImGui::SetCursorPosX(10.f);
    ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_0); ImGui::TextUnformatted(title); ImGui::PopStyleColor();
    if (badge) {
        ImGui::SameLine(0,6);
        ImVec2 bp=ImGui::GetCursorScreenPos();
        float bw=ImGui::CalcTextSize(badge).x+8.f;
        float bh=ImGui::GetTextLineHeight()+2.f;
        dl->AddRectFilled(bp,ImVec2(bp.x+bw,bp.y+bh),C_RUST_DIM,2.f);
        ImGui::PushStyleColor(ImGuiCol_Text,V_RUST); ImGui::TextUnformatted(badge); ImGui::PopStyleColor();
    }
    ImGui::Dummy(ImVec2(0,2.f));
}

static bool Section(const char* lbl, bool def=true)
{
    ImGuiTreeNodeFlags f=ImGuiTreeNodeFlags_Framed|ImGuiTreeNodeFlags_NoAutoOpenOnLog|
                         ImGuiTreeNodeFlags_SpanFullWidth|(def?ImGuiTreeNodeFlags_DefaultOpen:0);
    ImGui::PushStyleColor(ImGuiCol_Header,        ImVec4(0.086f,0.082f,0.102f,1.f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,  V_RUST_034);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_1);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,   ImVec2(8.f,4.f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.f);
    bool o=ImGui::CollapsingHeader(lbl,f);
    ImGui::PopStyleVar(2); ImGui::PopStyleColor(4);
    return o;
}

static void BeginProps(const char* id, float lf=0.38f)
{
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,ImVec2(4.f,2.f));
    ImGui::BeginTable(id,2,ImGuiTableFlags_SizingStretchProp|ImGuiTableFlags_NoClip,ImVec2(-1,0));
    ImGui::TableSetupColumn("L",ImGuiTableColumnFlags_WidthStretch,lf);
    ImGui::TableSetupColumn("R",ImGuiTableColumnFlags_WidthStretch,1.f-lf);
}
static void EndProps(){ ImGui::EndTable(); ImGui::PopStyleVar(); }

static void PropLabel(const char* t)
{
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX()+8.f);
    ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_2);
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(t);
    ImGui::PopStyleColor();
    ImGui::TableSetColumnIndex(1);
}
static void PropDrag3(const char* lbl,const char* id,float* v,float spd)
{ PropLabel(lbl); ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(-1); ImGui::DragFloat3(id,v,spd,0,0,"%.3f"); ImGui::PopStyleColor(); }
static void PropDrag1(const char* lbl,const char* id,float* v,float spd,float mn,float mx)
{ PropLabel(lbl); ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(-1); ImGui::DragFloat(id,v,spd,mn,mx,"%.3f"); ImGui::PopStyleColor(); }

// =============================================================================
//  Button helpers
// =============================================================================
static bool BtnRust(const char* lbl, ImVec2 sz=ImVec2(-1,22))
{
    ImGui::PushStyleColor(ImGuiCol_Button,        V_RUST_034);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, V_RUST_LIT);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_RUST_HOT);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_0);
    bool r=ImGui::Button(lbl,sz); ImGui::PopStyleColor(4); return r;
}
static bool BtnFlat(const char* lbl, ImVec2 sz=ImVec2(-1,20))
{
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.086f,0.082f,0.102f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f,0.13f,0.16f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_RUST_018);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_1);
    bool r=ImGui::Button(lbl,sz); ImGui::PopStyleColor(4); return r;
}
static bool BtnTeal(const char* lbl, ImVec2 sz=ImVec2(-1,20))
{
    ImGui::PushStyleColor(ImGuiCol_Button,        V_TEAL_DIM);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.455f,.659f,.573f,.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_TEAL);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_TEAL);
    bool r=ImGui::Button(lbl,sz); ImGui::PopStyleColor(4); return r;
}
static bool BtnDTeal(const char* lbl, ImVec2 sz=ImVec2(-1,20))
{
    ImGui::PushStyleColor(ImGuiCol_Button,        V_DTEAL_DIM);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.f,.522f,.522f,.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_DTEAL);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_DTEAL);
    bool r=ImGui::Button(lbl,sz); ImGui::PopStyleColor(4); return r;
}
static bool BtnRed(const char* lbl, ImVec2 sz=ImVec2(-1,20))
{
    ImGui::PushStyleColor(ImGuiCol_Button,        V_RED_DIM);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.784f,.227f,.227f,.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_RED);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_RED);
    bool r=ImGui::Button(lbl,sz); ImGui::PopStyleColor(4); return r;
}
static bool BtnGold(const char* lbl, ImVec2 sz=ImVec2(-1,20))
{
    ImGui::PushStyleColor(ImGuiCol_Button,        V_GOLD_DIM);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.898f,.757f,.522f,.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_GOLD);
    ImGui::PushStyleColor(ImGuiCol_Text,          V_GOLD);
    bool r=ImGui::Button(lbl,sz); ImGui::PopStyleColor(4); return r;
}

static bool TBToggle(const char* lbl, bool active, ImU32 col, ImVec2 sz=ImVec2(0,0))
{
    ImVec4 tc=ImGui::ColorConvertU32ToFloat4(col);
    ImGui::PushStyleColor(ImGuiCol_Button,
        active?ImVec4(tc.x,tc.y,tc.z,.20f):ImVec4(.07f,.07f,.09f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(tc.x,tc.y,tc.z,.11f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(tc.x,tc.y,tc.z,.32f));
    ImGui::PushStyleColor(ImGuiCol_Text, active?tc:ImVec4(.44f,.42f,.38f,1.f));
    bool r=ImGui::Button(lbl,sz);
    if(active){
        ImVec2 p=ImGui::GetItemRectMin(), s=ImGui::GetItemRectSize();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(p.x+2.f,p.y+s.y-2.f),ImVec2(p.x+s.x-2.f,p.y+s.y),col);
    }
    ImGui::PopStyleColor(4);
    return r;
}

// Texture slot widget
static bool TexSlot(const char* label, GLuint& texID, char* pathBuf, int pathLen, float totalW)
{
    const float TH = 32.f;
    const float GAP = 4.f;
    bool changed = false;

    PropLabel(label);

    ImVec2 cp = ImGui::GetCursorScreenPos();
    auto* dl  = ImGui::GetWindowDrawList();

    dl->AddRectFilled(cp, ImVec2(cp.x + TH, cp.y + TH), C_BG_VOID, 2.f);
    dl->AddRect(cp, ImVec2(cp.x + TH, cp.y + TH), texID ? C_RUST : C_BORDER_MID, 2.f, 0, 1.f);

    if (texID)
        ImGui::Image((void*)(intptr_t)texID, ImVec2(TH, TH), ImVec2(0,1), ImVec2(1,0));
    else {
        ImGui::Dummy(ImVec2(TH, TH));
        dl->AddText(ImVec2(cp.x + 6.f, cp.y + TH * .5f - 6.f), C_TEXT_3, "none");
    }

    ImGui::SameLine(0, GAP);
    ImGui::BeginGroup();

    ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
    ImGui::SetNextItemWidth(-1);
    ImGui::InputText((std::string("##tp_") + label).c_str(), pathBuf, pathLen);
    ImGui::PopStyleColor();

    ImGui::Spacing();

    float bw = (ImGui::GetContentRegionAvail().x - GAP) * 0.5f;

    ImGui::PushStyleColor(ImGuiCol_Button,       V_TEAL_DIM);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.455f,.659f,.573f,.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, V_TEAL);
    ImGui::PushStyleColor(ImGuiCol_Text,         V_TEAL);

    if (ImGui::Button(("Set##ts_" + std::string(label)).c_str(), ImVec2(bw, 20.f))) {
        texID = LoadTextureFromFile(pathBuf);
        changed = true;
    }
    ImGui::PopStyleColor(4);

    ImGui::SameLine(0, GAP);

    if (texID) {
        if (BtnRed(("X##tx_" + std::string(label)).c_str(), ImVec2(bw, 20.f))) {
            glDeleteTextures(1, &texID);
            texID = 0;
            changed = true;
        }
    } else {
        ImGui::Dummy(ImVec2(bw, 20.f));
    }

    ImGui::EndGroup();
    return changed;
}

// =============================================================================
//  MATERIAL MANAGER
// =============================================================================
struct MatEntry {
    std::string name;
    glm::vec3   color={0.8f,0.8f,0.8f};
    float roughness=0.5f, metalness=0.f, emissive=0.f;
    GLuint diffuseTex=0, normalTex=0, roughMetTex=0, emissiveTex=0;
    char diffusePath[512]="", normalPath[512]="", roughMetPath[512]="", emissivePath[512]="";
    int  shaderVariant=0;
    char shaderPath[256]="";
    GLuint prog=0;
};
static struct {
    std::vector<MatEntry> lib;
    int  sel=-1;
    char newName[128]="NewMaterial";
    char filter[64]="";
} g_mat;
static const char* k_shaderVars[]={"PBR Standard","Unlit","Toon","Custom GLSL"};

static bool DrawMatPanel(entt::registry* registry, Renderer* renderer, entt::entity selectedEntity, float pw, float ph)
{
    bool changed = false;
    const float PAD = 8.f;
    const float LW  = 190.f;
    const float PROPW = pw - LW;

    auto* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();

    dl->AddRectFilled(wp, ImVec2(wp.x+LW, wp.y+ph), C_BG_VOID);
    dl->AddLine(ImVec2(wp.x+LW,wp.y), ImVec2(wp.x+LW,wp.y+ph), C_BORDER_MID, 1.f);

    float hH = ImGui::GetTextLineHeight()+10.f;
    dl->AddRectFilled(wp, ImVec2(wp.x+LW, wp.y+hH), C_BG_BASE);
    dl->AddLine(ImVec2(wp.x,wp.y+hH), ImVec2(wp.x+LW,wp.y+hH), C_BORDER_MID, 1.f);
    float aw = ImGui::CalcTextSize("Materials").x+16.f;
    dl->AddRectFilled(ImVec2(wp.x,wp.y+hH-2.f), ImVec2(wp.x+aw,wp.y+hH), C_DTEAL);
    ImGui::SetCursorPos(ImVec2(9.f,4.f));
    ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_0); ImGui::TextUnformatted("Materials"); ImGui::PopStyleColor();
    ImGui::SameLine(0,6);
    char cb[8]; snprintf(cb,8,"%d",(int)g_mat.lib.size());
    ImVec2 cbp=ImGui::GetCursorScreenPos(); float cbw=ImGui::CalcTextSize(cb).x+6.f;
    dl->AddRectFilled(cbp, ImVec2(cbp.x+cbw,cbp.y+ImGui::GetTextLineHeight()), C_DTEAL_DIM, 2.f);
    ImGui::PushStyleColor(ImGuiCol_Text,V_DTEAL); ImGui::TextUnformatted(cb); ImGui::PopStyleColor();
    ImGui::SetCursorPos(ImVec2(LW-22.f,4.f));
    if(BtnTeal("+##nm",ImVec2(16,17))) ImGui::OpenPopup("##NewMat");
    if(ImGui::BeginPopup("##NewMat")){
        ImGui::PushStyleColor(ImGuiCol_Text,V_DTEAL); ImGui::TextUnformatted(" New Material"); ImGui::PopStyleColor();
        HRule();
        ImGui::SetNextItemWidth(170); ImGui::InputText("Name##nmn",g_mat.newName,128);
        if(BtnDTeal("Create##nc",ImVec2(78,20))){
            MatEntry me; me.name=g_mat.newName;
            if(renderer) me.prog=renderer->objProg;
            g_mat.lib.push_back(me); g_mat.sel=(int)g_mat.lib.size()-1;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(0,3); if(BtnFlat("Cancel##mc",ImVec2(62,20))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::SetCursorPos(ImVec2(4.f,hH+3.f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT);
    ImGui::SetNextItemWidth(LW-8.f);
    ImGui::InputTextWithHint("##mflt","filter...",g_mat.filter,64);
    ImGui::PopStyleColor();

    ImGui::SetCursorPos(ImVec2(0.f, hH+26.f));
    ImGui::BeginChild("##matlst", ImVec2(LW, ph-hH-26.f), false);
    auto* ld = ImGui::GetWindowDrawList();
    std::string flt = g_mat.filter;
    std::transform(flt.begin(),flt.end(),flt.begin(),::tolower);
    for(int i=0;i<(int)g_mat.lib.size();i++){
        MatEntry& me=g_mat.lib[i];
        if(!flt.empty()){
            std::string ln=me.name; std::transform(ln.begin(),ln.end(),ln.begin(),::tolower);
            if(ln.find(flt)==std::string::npos) continue;
        }
        bool s=(g_mat.sel==i); float rH=42.f;
        ImVec2 rm=ImGui::GetCursorScreenPos(), rx=ImVec2(rm.x+LW,rm.y+rH);
        if(s){ ld->AddRectFilled(rm,rx,C_BG_SEL); ld->AddRectFilled(rm,ImVec2(rm.x+2.f,rx.y),C_DTEAL); }
        else if(ImGui::IsMouseHoveringRect(rm,rx)) ld->AddRectFilled(rm,rx,C_BG_HOVER);
        ld->AddLine(ImVec2(rm.x,rx.y-1),ImVec2(rx.x,rx.y-1),C_BORDER_DIM,1.f);
        ImU32 sw2=IM_COL32((int)(me.color.r*255),(int)(me.color.g*255),(int)(me.color.b*255),255);
        ld->AddRectFilled(ImVec2(rm.x+5.f,rm.y+7.f),ImVec2(rm.x+21.f,rm.y+rH-7.f),sw2,2.f);
        ld->AddRect(ImVec2(rm.x+5.f,rm.y+7.f),ImVec2(rm.x+21.f,rm.y+rH-7.f),C_BORDER_ACT,2.f,0,1.f);
        ImGui::SetCursorScreenPos(ImVec2(rm.x+25.f,rm.y+6.f));
        ImGui::PushStyleColor(ImGuiCol_Text,s?V_TEXT_0:V_TEXT_1);
        std::string dn=me.name.size()>14?me.name.substr(0,11)+"...":me.name;
        ImGui::TextUnformatted(dn.c_str()); ImGui::PopStyleColor();
        ImGui::SetCursorScreenPos(ImVec2(rm.x+25.f,rm.y+22.f));
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted(k_shaderVars[me.shaderVariant]); ImGui::PopStyleColor();
        ImGui::SetCursorScreenPos(rm);
        ImGui::InvisibleButton(("##msel"+std::to_string(i)).c_str(),ImVec2(LW,rH));
        if(ImGui::IsItemClicked()) g_mat.sel=i;
        if(ImGui::BeginPopupContextItem(("##mctx"+std::to_string(i)).c_str())){
            ImGui::PushStyleColor(ImGuiCol_Text,V_DTEAL); ImGui::TextUnformatted(me.name.c_str()); ImGui::PopStyleColor(); HRule(.4f);
            if(ImGui::MenuItem("Duplicate")){ MatEntry c2=me; c2.name+="_copy"; g_mat.lib.push_back(c2); }
            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text,V_RED);
            if(ImGui::MenuItem("Delete")){
                g_mat.lib.erase(g_mat.lib.begin()+i);
                g_mat.sel=std::min(g_mat.sel,(int)g_mat.lib.size()-1);
                ImGui::PopStyleColor(); ImGui::EndPopup(); break;
            }
            ImGui::PopStyleColor(); ImGui::EndPopup();
        }
    }
    ImGui::EndChild();

    if(g_mat.sel<0||g_mat.sel>=(int)g_mat.lib.size()){
        ImGui::SetCursorPos(ImVec2(LW+PROPW*.5f-80.f, ph*.5f));
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted("Select or create a material"); ImGui::PopStyleColor();
        return false;
    }
    MatEntry& me=g_mat.lib[g_mat.sel];
    ImGui::SetCursorPos(ImVec2(LW, 0.f));
    ImGui::BeginChild("##matprop", ImVec2(PROPW, ph), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);
    {
        ImVec2 pp=ImGui::GetWindowPos(); auto* pd=ImGui::GetWindowDrawList();
        float h2=ImGui::GetTextLineHeight()+10.f;
        pd->AddRectFilled(pp, ImVec2(pp.x+PROPW,pp.y+h2), C_BG_BASE);
        pd->AddLine(ImVec2(pp.x,pp.y+h2),ImVec2(pp.x+PROPW,pp.y+h2),C_BORDER_MID,1.f);
        float aw2=ImGui::CalcTextSize("Properties").x+14.f;
        pd->AddRectFilled(ImVec2(pp.x,pp.y+h2-2.f),ImVec2(pp.x+aw2,pp.y+h2),C_DTEAL);
        ImGui::SetCursorPos(ImVec2(9.f,4.f));
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_0); ImGui::TextUnformatted("Properties"); ImGui::PopStyleColor();
        ImGui::SameLine(0,8);
        static char nb[128]=""; static int ls=-1;
        if(ls!=g_mat.sel){strncpy(nb,me.name.c_str(),127);ls=g_mat.sel;}
        ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(148.f);
        if(ImGui::InputText("##mne",nb,128,ImGuiInputTextFlags_EnterReturnsTrue)) me.name=nb;
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0,h2-ImGui::GetTextLineHeight()-2.f));
    }
    if(Section("  Surface",true)){
        BeginProps("##msurf",0.36f);
        PropLabel("Base Color"); ImGui::SetNextItemWidth(-1);
        if(ImGui::ColorEdit3("##mc",glm::value_ptr(me.color))) changed=true;
        PropLabel("Roughness"); ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(-1);
        if(ImGui::SliderFloat("##mr",&me.roughness,0.f,1.f,"%.3f")) changed=true;
        PropLabel("Metalness"); ImGui::SetNextItemWidth(-1);
        if(ImGui::SliderFloat("##mm",&me.metalness,0.f,1.f,"%.3f")) changed=true;
        PropLabel("Emissive"); ImGui::SetNextItemWidth(-1);
        if(ImGui::SliderFloat("##me",&me.emissive,0.f,5.f,"%.3f")) changed=true;
        ImGui::PopStyleColor(); EndProps(); ImGui::Dummy(ImVec2(0,3.f));
    }
    if(Section("  Textures",true)){
        float fw = ImGui::GetContentRegionAvail().x;
        BeginProps("##mtexs",0.26f);
        TexSlot("Diffuse",   me.diffuseTex,  me.diffusePath,  512, fw);
        TexSlot("Normal",    me.normalTex,   me.normalPath,   512, fw);
        TexSlot("Rough/Met", me.roughMetTex, me.roughMetPath, 512, fw);
        TexSlot("Emissive",  me.emissiveTex, me.emissivePath, 512, fw);
        EndProps(); ImGui::Dummy(ImVec2(0,3.f));
    }
    if(Section("  Shader",false)){
        BeginProps("##mshd",0.36f);
        PropLabel("Variant"); ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(-1);
        if(ImGui::Combo("##sv",&me.shaderVariant,k_shaderVars,4)) changed=true;
        ImGui::PopStyleColor();
        if(me.shaderVariant==3){
            PropLabel("GLSL Path"); ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##sp",me.shaderPath,256); ImGui::PopStyleColor();
        }
        EndProps();
        ImGui::SetCursorPosX(PAD);
        if(BtnFlat("Recompile##rcs",ImVec2(-1,20))) LOG_INFO("Recompile: "+std::string(me.shaderPath));
        ImGui::Dummy(ImVec2(0,3.f));
    }
    if(Section("  Apply",false)){
        float hw=(PROPW-PAD*2.f-3.f)*.5f;
        ImGui::SetCursorPosX(PAD);
        if(BtnDTeal("Apply to Selected##ats", ImVec2(hw, 20)) && registry)
        {
            if(selectedEntity != entt::null && registry->valid(selectedEntity))
            {
                auto& m = registry->get_or_emplace<Material>(selectedEntity);
                m.color       = me.color;
                m.roughness   = me.roughness;
                m.metalness   = me.metalness;
                m.emissive    = me.emissive;
                m.diffuseTex  = me.diffuseTex;
                m.normalTex   = me.normalTex;
                m.roughMetTex = me.roughMetTex;
                m.emissiveTex = me.emissiveTex;
                if(renderer) m.shader = renderer->objProg;
            }
            changed = true;
        }
        ImGui::SameLine(0,3);
        // ── FIX: was missing roughMetTex and emissiveTex in Apply All ─────────
        if(BtnFlat("Apply All Matching##aam",ImVec2(hw,20))&&registry){
            auto mv=registry->view<Material,Name>();
            for(auto e:mv){
                auto& m=registry->get<Material>(e);
                m.color       = me.color;
                m.roughness   = me.roughness;
                m.metalness   = me.metalness;
                m.emissive    = me.emissive;
                m.diffuseTex  = me.diffuseTex;
                m.normalTex   = me.normalTex;
                m.roughMetTex = me.roughMetTex;   // ← was missing
                m.emissiveTex = me.emissiveTex;   // ← was missing
                if(renderer) m.shader = renderer->objProg;
            }
            changed=true;
        }
        ImGui::Dummy(ImVec2(0,3.f));
    }
    ImGui::EndChild();
    return changed;
}

// =============================================================================
//  ENGINE LOGIC  (byte-identical)
// =============================================================================
void SceneManager::init(entt::registry* reg, Camera* cam, Renderer* rend)
{
    registry=reg; camera=cam; renderer=rend;
    hasSelection=false; isPlayMode=false;
    physicsEngine=new BulletPhysics(); physicsEngine->init();
    guizmoManager=new GuizmoManager(); guizmoManager->Init();
}
void SceneManager::physicsReset()
{ if(physicsEngine){physicsEngine->cleanup();physicsEngine->init();} }
void SceneManager::handleCameraInput(GLFWwindow* window,float deltaTime)
{
    if(isPlayMode)return;
    if(!viewportRightMouse){camera->firstMouse=true;return;}
    bool shift=glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS||glfwGetKey(window,GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS;
    float vel=5.0f*(shift?3.0f:1.0f)*deltaTime;
    if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS) camera->pos+=camera->front*vel;
    if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS) camera->pos-=camera->front*vel;
    glm::vec3 right=glm::normalize(glm::cross(camera->front,camera->up));
    if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS) camera->pos-=right*vel;
    if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS) camera->pos+=right*vel;
    if(camera->firstMouse){camera->lastX=gInput.mouseX;camera->lastY=gInput.mouseY;camera->firstMouse=false;}
    float xoff=gInput.mouseX-camera->lastX,yoff=camera->lastY-gInput.mouseY;
    camera->lastX=gInput.mouseX;camera->lastY=gInput.mouseY;
    camera->yaw+=xoff*0.1f;
    camera->pitch=glm::clamp(camera->pitch+yoff*0.1f,-89.0f,89.0f);
    camera->updateFront();
}


void SceneManager::handleSceneLogic(float deltaTime)
{
    // ============================================================
    // 🧠 SCRIPT SYSTEM (SAFE VERSION — NO EnTT ITERATION CRASHES)
    // ============================================================
    if (!isPlayMode) {
        auto sv = registry->view<ScriptComponent>();

        std::vector<std::pair<entt::entity, std::shared_ptr<ScriptBase>>> toCreate;
        std::vector<std::pair<entt::entity, std::shared_ptr<ScriptBase>>> toUpdate;

        // -------- Collect scripts safely --------
        for (auto e : sv) {
            auto& sc = sv.get<ScriptComponent>(e);

            if (!sc.initialized) {
                for (auto& s : sc.scripts) {
                    if (!s) continue;

                    // DEBUG
                    if (!registry->valid(e)) {
                        std::cout << "[SCRIPT DEBUG] Invalid entity during OnCreate queue\n";
                        continue;
                    }

                    toCreate.emplace_back(e, s);
                }
            }

            for (auto& s : sc.scripts) {
                if (!s) continue;
                toUpdate.emplace_back(e, s);
            }
        }

        // -------- Run OnCreate OUTSIDE registry view --------
        for (auto& [e, s] : toCreate) {
            if (!registry->valid(e)) {
                std::cout << "[SCRIPT DEBUG] Skipping OnCreate (entity dead)\n";
                continue;
            }

            try {
                s->OnCreate();
            } catch (...) {
                std::cout << "[SCRIPT ERROR] Exception in OnCreate\n";
            }
        }

        // Mark initialized AFTER creation
        for (auto e : sv) {
    if (auto* sc = registry->try_get<ScriptComponent>(e)) {
        sc->initialized = true;
    }
}

        // -------- Run OnUpdate safely --------
        for (auto& [e, s] : toUpdate) {
            if (!registry->valid(e)) {
                std::cout << "[SCRIPT DEBUG] Skipping OnUpdate (entity dead)\n";
                continue;
            }

            try {
                s->OnUpdate(deltaTime);
            } catch (...) {
                std::cout << "[SCRIPT ERROR] Exception in OnUpdate\n";
            }
        }

        AnimationSystem::Update(*registry, deltaTime, false);

        // Hierarchy sync must also run in editor mode
        auto cv2e = registry->view<Transform, Parent, LocalOffset>();
        for (auto e : cv2e) {
            auto& par = registry->get<Parent>(e);
            if (!registry->valid(par.entity)) continue;
            if (!registry->all_of<Transform>(par.entity)) continue;
            auto& pt  = registry->get<Transform>(par.entity);
            auto& ct  = registry->get<Transform>(e);
            auto& loc = registry->get<LocalOffset>(e);
            ct.pos   = pt.pos + pt.rot * loc.pos;
            ct.rot   = pt.rot * loc.rot;
            ct.scale = loc.scale;
        }
        return;
    }

    // ============================================================
    // 🧱 1️⃣ Ensure physics bodies exist
    // ============================================================
    auto view = registry->view<Transform, Collider>();
    for (auto e : view) {
        if (!physicsEngine->getRigidBody(e)) {
            auto& t   = registry->get<Transform>(e);
            auto& col = registry->get<Collider>(e);

            if (registry->all_of<Rigidbody>(e)) {
                auto& rb = registry->get<Rigidbody>(e);
                addPhysicsBody(e, t.pos, col.extents, rb.mass, rb.isKinematic, col.isTrigger);
            } else {
                if (col.isTrigger) physicsEngine->addTrigger(e, t.pos, col.extents);
                else               physicsEngine->addStaticBody(e, t.pos, col.extents);
            }
        }
    }

    // ============================================================
    // 🏃 3️⃣ Apply MovementCommands
    // ============================================================
    auto cv = registry->view<MovementCommand, Rigidbody, Transform, Collider>();
    for (auto e : cv) {
        auto& cmd  = cv.get<MovementCommand>(e);
        auto  body = physicsEngine->getRigidBody(e);

        if (body) {
            body->activate(true);
            auto vel = physicsEngine->getVelocity(e);

            vel.x = cmd.desiredVelocity.x;
            vel.z = cmd.desiredVelocity.z;

            if (cmd.applyJump) {
                vel.y = cmd.jumpForce;
                cmd.applyJump = false;
            }

            physicsEngine->setVelocity(e, vel);
        }

        cmd.desiredVelocity = glm::vec3(0.f);
    }

    // ============================================================
    // ⚙️ 4️⃣ Physics step
    // ============================================================
    physicsEngine->step(deltaTime);
    physicsEngine->checkCollisions(*registry);
    syncPhysicsToECS();

    // ============================================================
    // 🧬 5️⃣ Hierarchy sync
    // ============================================================
    auto cv2 = registry->view<Transform, Parent, LocalOffset>();
    for (auto e : cv2) {
        auto& par = registry->get<Parent>(e);

        if (!registry->valid(par.entity)) continue;
        if (!registry->all_of<Transform>(par.entity)) continue;

        auto& pt  = registry->get<Transform>(par.entity);
        auto& ct  = registry->get<Transform>(e);
        auto& loc = registry->get<LocalOffset>(e);

        ct.pos   = pt.pos + pt.rot * loc.pos;
        ct.rot   = pt.rot * loc.rot;
        ct.scale = loc.scale;
    }

    // ============================================================
    // 🎞️ 6️⃣ Animations
    // ============================================================
    AnimationSystem::Update(*registry, deltaTime, true);

    // ============================================================
    // 🧪 7️⃣ Debug overlay
    // ============================================================
    {
        auto colv = registry->view<Transform, Collider>();
        for (auto e : colv) {
            auto& t   = colv.get<Transform>(e);
            auto& col = colv.get<Collider>(e);

            DebugOverlay::Get().AddColliderBox(
                t.pos,
                col.extents * t.scale,
                col.offset  * t.scale,
                col.isTrigger
            );
        }

        auto rbv = registry->view<Transform, Rigidbody>();
        for (auto e : rbv) {
            auto& t  = rbv.get<Transform>(e);
            auto& rb = rbv.get<Rigidbody>(e);

            if (!rb.isKinematic && physicsEngine->getRigidBody(e)) {
                glm::vec3 vel = physicsEngine->getVelocity(e);
                if (glm::length(vel) > 0.05f)
                    DebugOverlay::Get().AddVelocityVector(t.pos, vel);
            }
        }
    }
}


void SceneManager::syncPhysicsToECS()
{
    for(auto& [e,body]:physicsEngine->getBodies())
        if(registry->valid(e)&&registry->all_of<Transform>(e))
            {auto& t=registry->get<Transform>(e);t.pos=physicsEngine->getPosition(e);t.rot=physicsEngine->getRotation(e);}
}
void SceneManager::addPhysicsBody(entt::entity e,const glm::vec3& pos,const glm::vec3& ext,float mass,bool isStatic,bool isTrigger)
{
    if(isTrigger) physicsEngine->addTrigger(e,pos,ext);
    else if(isStatic||mass==0.f) physicsEngine->addStaticBody(e,pos,ext);
    else{glm::quat rot(1,0,0,0);if(registry->all_of<Transform>(e))rot=registry->get<Transform>(e).rot;physicsEngine->addRigidBody(e,pos,ext,mass,true,rot);}
    if(registry->all_of<Rigidbody>(e)){auto& rb=registry->get<Rigidbody>(e);physicsEngine->setRotationConstraints(e,rb.freezeRotationX,rb.freezeRotationY,rb.freezeRotationZ);}
}
void SceneManager::cleanup()
{
    if(physicsEngine){physicsEngine->cleanup();delete physicsEngine;physicsEngine=nullptr;}
    if(guizmoManager){delete guizmoManager;guizmoManager=nullptr;}
}
void SceneManager::Cleanup(entt::registry& reg){ScriptSystem::Cleanup(reg);}

// =============================================================================
//  handleImGui — full UI
// =============================================================================
void SceneManager::handleImGui(GLFWwindow* window,char* texPath,char* normPath)
{
    if(!renderer)return;
    PushTheme();

    static entt::entity sEE=entt::null;
    static glm::vec3    sEuler=glm::vec3(0);
    if(hasSelection&&registry->valid(selectedEntity)){
        if(sEE!=selectedEntity){
            sEuler=glm::degrees(glm::eulerAngles(registry->get<Transform>(selectedEntity).rot));
            sEE=selectedEntity;
        }
    } else { sEE=entt::null; }

    const float MB    = 15.0f;
    const float TBH   = 65.0f;
    const float LW    = layoutLeftW;
    const float RW    = layoutRightW;
    const float BH    = layoutBottomH;
    const float SW    = layoutSW;
    const float SH    = layoutSH;
    const float VPY   = MB + TBH;
    const float MID_X = LW;
    const float MID_W = SW - LW - RW;
    const float MID_H = SH - VPY - BH;
    const float BOT_Y = VPY + MID_H;
    const float PAD   = 8.0f;

    // ── Overlay panel geometry ────────────────────────────────────────────────
    // Both panels use the SAME footprint — they cover the right portion of the
    // viewport and sit above the inspector column. When both open they split
    // vertically. Neither overlaps the scene graph on the left.
    const float OV_W  = std::min(RW + MID_W * 0.42f, MID_W);
    const float OV_X  = SW - OV_W;

    // Count how many overlay panels are open to split height evenly
    int openPanelCount = (g_showAnimPanel ? 1 : 0)
                       + (g_showMatPanel  ? 1 : 0)
                       + (g_showAudioPanel? 1 : 0);
    if (openPanelCount < 1) openPanelCount = 1;
    const float OV_H_EACH = MID_H / (float)openPanelCount;

    // Each open panel stacks below the previous one
    int animSlot  = 0;
    int matSlot   = g_showAnimPanel ? 1 : 0;
    int audioSlot = (g_showAnimPanel ? 1 : 0) + (g_showMatPanel ? 1 : 0);

    const float ANIM_Y  = VPY + OV_H_EACH * animSlot;
    const float MAT_Y   = VPY + OV_H_EACH * matSlot;
    const float AUDIO_Y = VPY + OV_H_EACH * audioSlot;

    static char  scenePath[256]  = "../Scenes/scene.json";
    static bool  showSaveMsg     = false;
    static bool  saveOK          = false;
    static double saveMsgTime    = 0.0;
    static char  modelPath[512]  = "../models/";
    static float mScale          = 1.0f;
    static bool  addPhys         = true;
    static char  impStatus[128]  = "";
    static bool  impOK           = false;

    // =========================================================================
    //  MENUBAR
    // =========================================================================
    ImGui::SetNextWindowPos(ImVec2(0,0),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(SW,MB),ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,  V_BG_VOID);
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg, V_BG_VOID);
    ImGui::PushStyleColor(ImGuiCol_PopupBg,   V_BG_RAISED);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(6,4));
    ImGui::Begin("##menubar_host",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoBringToFrontOnFocus|
        ImGuiWindowFlags_MenuBar);
    ImGui::PopStyleColor(3); ImGui::PopStyleVar(2);

    if(ImGui::BeginMenuBar())
    {
        ImGui::PushStyleColor(ImGuiCol_Text,V_RUST_LIT); ImGui::TextUnformatted("STUPA"); ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3);   ImGui::TextUnformatted(" v0.2.3  "); ImGui::PopStyleColor();
        ImGui::Separator();

        if(ImGui::BeginMenu("File")){
            if(ImGui::MenuItem("New Scene","Ctrl+N")){
                registry->clear(); renderer->entities.clear();
                selectedEntity=entt::null; hasSelection=false; LOG_INFO("New scene");
            }
            ImGui::Separator();
            if(ImGui::MenuItem("Save","Ctrl+S")){
    SceneSerializer::SaveScene(scenePath,registry,renderer);
    {
        std::string base = std::string(scenePath);
        size_t d = base.find_last_of('.'); if(d!=std::string::npos) base=base.substr(0,d);
        SceneSerializer::SaveEditorCamera(base+".editorcam.json", *camera);
        std::vector<SerializedMatEntry> slib;
        for(auto& me : g_mat.lib){
            SerializedMatEntry se;
            se.name=me.name; se.color=me.color;
            se.roughness=me.roughness; se.metalness=me.metalness; se.emissive=me.emissive;
            se.diffusePath=me.diffusePath;   se.diffuseTex=me.diffuseTex;
            se.normalPath=me.normalPath;     se.normalTex=me.normalTex;
            se.roughMetPath=me.roughMetPath; se.roughMetTex=me.roughMetTex;
            se.emissivePath=me.emissivePath; se.emissiveTex=me.emissiveTex;
            se.shaderVariant=me.shaderVariant;
            se.shaderPath=me.shaderPath; se.prog=me.prog;
            slib.push_back(se);
        }
        SceneSerializer::SaveMatLib(base+".matlib.json", slib);
    }
    saveOK=true; showSaveMsg=true; saveMsgTime=ImGui::GetTime();
    LOG_SUCCESS(std::string("Saved: ")+scenePath);
}
            if(ImGui::MenuItem("Save As...")) ImGui::OpenPopup("##SaveAs");
            if(ImGui::MenuItem("Load...","Ctrl+O")){
    SceneSerializer::LoadScene(scenePath,registry,renderer);
    {
        std::string base = std::string(scenePath);
        size_t d = base.find_last_of('.'); if(d!=std::string::npos) base=base.substr(0,d);
        SceneSerializer::LoadEditorCamera(base+".editorcam.json", *camera);
        std::vector<SerializedMatEntry> slib;
        SceneSerializer::LoadMatLib(base+".matlib.json", slib, renderer);
        g_mat.lib.clear();
        for(auto& se : slib){
            MatEntry me;
            me.name=se.name; me.color=se.color;
            me.roughness=se.roughness; me.metalness=se.metalness; me.emissive=se.emissive;
            strncpy(me.diffusePath,  se.diffusePath.c_str(),  511);
            strncpy(me.normalPath,   se.normalPath.c_str(),   511);
            strncpy(me.roughMetPath, se.roughMetPath.c_str(), 511);
            strncpy(me.emissivePath, se.emissivePath.c_str(), 511);
            me.diffuseTex=se.diffuseTex; me.normalTex=se.normalTex;
            me.roughMetTex=se.roughMetTex; me.emissiveTex=se.emissiveTex;
            me.shaderVariant=se.shaderVariant;
            strncpy(me.shaderPath, se.shaderPath.c_str(), 255);
            me.prog=se.prog;
            g_mat.lib.push_back(me);
        }
    }
    selectedEntity=entt::null; hasSelection=false;
    LOG_SUCCESS(std::string("Loaded: ")+scenePath);
}
            ImGui::Separator();
            if(ImGui::MenuItem("Build","F5")) LOG_INFO("Build triggered");
            if(ImGui::MenuItem("Launch","F6")) LOG_INFO("Launch triggered");
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("Edit")){
            if(ImGui::MenuItem("Select All")){
                if(!renderer->entities.empty()){selectedEntity=renderer->entities[0];hasSelection=true;}
            }
            if(ImGui::MenuItem("Deselect")){ selectedEntity=entt::null; hasSelection=false; }
            ImGui::Separator();
            if(ImGui::MenuItem("Duplicate","Ctrl+D")&&hasSelection&&registry->valid(selectedEntity)){
                auto ne=registry->create();
                if(registry->all_of<Transform>(selectedEntity)) registry->emplace<Transform>(ne,registry->get<Transform>(selectedEntity));
                if(registry->all_of<Mesh>(selectedEntity))      registry->emplace<Mesh>(ne,registry->get<Mesh>(selectedEntity));
                if(registry->all_of<Material>(selectedEntity))  registry->emplace<Material>(ne,registry->get<Material>(selectedEntity));
                if(registry->all_of<Collider>(selectedEntity))  registry->emplace<Collider>(ne,registry->get<Collider>(selectedEntity));
                if(registry->all_of<Rigidbody>(selectedEntity)) registry->emplace<Rigidbody>(ne,registry->get<Rigidbody>(selectedEntity));
                std::string bn=registry->all_of<Name>(selectedEntity)?registry->get<Name>(selectedEntity).value:"node";
                registry->emplace<Name>(ne,Name{bn+"_copy"});
                renderer->entities.push_back(ne); selectedEntity=ne; hasSelection=true;
            }
            if(ImGui::MenuItem("Delete","Del")&&hasSelection&&registry->valid(selectedEntity)){
                renderer->entities.erase(std::remove(renderer->entities.begin(),renderer->entities.end(),selectedEntity),renderer->entities.end());
                registry->destroy(selectedEntity); selectedEntity=entt::null; hasSelection=false;
            }
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("Add")){
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_2); ImGui::TextUnformatted("  Primitives"); ImGui::PopStyleColor();
            ImGui::Separator();
            if(ImGui::MenuItem("  Mesh Cube"))   spawnCube();
            if(ImGui::MenuItem("  Floor Plane")) spawnPlane();
            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_2); ImGui::TextUnformatted("  Lights"); ImGui::PopStyleColor();
            ImGui::Separator();
            if(ImGui::MenuItem("  Point Light")) spawnPointLight();
            if(ImGui::MenuItem("  Spot Light"))  spawnSpotLight();
            if(ImGui::MenuItem("  Dir Light"))   spawnDirLight();
            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_2); ImGui::TextUnformatted("  Scene"); ImGui::PopStyleColor();
            ImGui::Separator();
            if(ImGui::MenuItem("  Camera"))      spawnCamera();
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("View")){
            ImGui::MenuItem("Grid",             nullptr,&showGrid);
            ImGui::MenuItem("Physics Debug",    nullptr,&showPhysicsDebug);
            ImGui::MenuItem("Wireframe",        nullptr,&showWireframe);
            ImGui::Separator();
            ImGui::MenuItem("Animation Editor", nullptr,&g_showAnimPanel);
            ImGui::MenuItem("Material Editor",  nullptr,&g_showMatPanel);
            ImGui::MenuItem("Audio Mixer",       nullptr,&g_showAudioPanel);
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("Build")){
            if(ImGui::MenuItem("Build","F5"))  LOG_INFO("Build started");
            if(ImGui::MenuItem("Launch","F6")) LOG_INFO("Launch started");
            if(ImGui::MenuItem("Clean"))       buildMessages.clear();
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("Help")){
            if(ImGui::MenuItem("About")) ImGui::OpenPopup("##About");
            ImGui::EndMenu();
        }

        char sbuf[64]; snprintf(sbuf,64,"%d nodes    ",(int)renderer->entities.size());
        ImGui::SetCursorPosX(SW-ImGui::CalcTextSize(sbuf).x-4.f);
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted(sbuf); ImGui::PopStyleColor();

        ImGui::EndMenuBar();
    }
    if(ImGui::BeginPopup("##SaveAs")){
        ImGui::PushStyleColor(ImGuiCol_Text,V_RUST); ImGui::TextUnformatted("Save Scene As"); ImGui::PopStyleColor(); HRule();
        ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(240.f);
        ImGui::InputText("##sap",scenePath,256); ImGui::PopStyleColor();
        if(BtnRust("Save##sa",ImVec2(80,20))){
    SceneSerializer::SaveScene(scenePath,registry,renderer);
    {
        std::string base = std::string(scenePath);
        size_t d = base.find_last_of('.'); if(d!=std::string::npos) base=base.substr(0,d);
        SceneSerializer::SaveEditorCamera(base+".editorcam.json", *camera);
        std::vector<SerializedMatEntry> slib;
        for(auto& me : g_mat.lib){
            SerializedMatEntry se;
            se.name=me.name; se.color=me.color;
            se.roughness=me.roughness; se.metalness=me.metalness; se.emissive=me.emissive;
            se.diffusePath=me.diffusePath;   se.diffuseTex=me.diffuseTex;
            se.normalPath=me.normalPath;     se.normalTex=me.normalTex;
            se.roughMetPath=me.roughMetPath; se.roughMetTex=me.roughMetTex;
            se.emissivePath=me.emissivePath; se.emissiveTex=me.emissiveTex;
            se.shaderVariant=me.shaderVariant;
            se.shaderPath=me.shaderPath; se.prog=me.prog;
            slib.push_back(se);
        }
        SceneSerializer::SaveMatLib(base+".matlib.json", slib);
    }
    saveOK=true; showSaveMsg=true; saveMsgTime=ImGui::GetTime();
    ImGui::CloseCurrentPopup();
}
        ImGui::SameLine(0,4); if(BtnFlat("Cancel##sac",ImVec2(70,20))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if(ImGui::BeginPopup("##About")){
        ImGui::PushStyleColor(ImGuiCol_Text,V_RUST_LIT); ImGui::TextUnformatted("STUPA ENGINE v2.0"); ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_2);   ImGui::TextUnformatted("Real-time 3D game engine"); ImGui::PopStyleColor();
        ImGui::EndPopup();
    }
    ImGui::End();

    // =========================================================================
    //  TOOLBAR
    // =========================================================================
    ImGui::SetNextWindowPos(ImVec2(0,MB),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(SW,TBH),ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(6,0));
    ImGui::PushStyleColor(ImGuiCol_WindowBg,V_BG_BASE);
    ImGui::Begin("##toolbar",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor(); ImGui::PopStyleVar();
    {
        auto* dl=ImGui::GetWindowDrawList();
        ImVec2 wp=ImGui::GetWindowPos();
        dl->AddLine(ImVec2(wp.x,wp.y+TBH-1),ImVec2(wp.x+SW,wp.y+TBH-1),C_BORDER_MID,1.f);

        float cy  = (TBH-24.f)*0.5f;
        float bx  = 8.f;

        auto sep=[&](){
            dl->AddLine(ImVec2(wp.x+bx,wp.y+5),ImVec2(wp.x+bx,wp.y+TBH-5),C_BORDER_MID,1.f);
            bx+=9.f;
        };

        struct { const char* lbl; int mode; GuizmoManager::Operation gop; }
        gBtns[]={
            {" T ",0,GuizmoManager::Operation::TRANSLATE},
            {" R ",1,GuizmoManager::Operation::ROTATE   },
            {" S ",2,GuizmoManager::Operation::SCALE    },
        };
        for(auto& g:gBtns){
            if(isPlayMode) ImGui::BeginDisabled();
            ImGui::SetCursorPos(ImVec2(bx,cy));
            if(TBToggle((std::string(g.lbl)+"##gm").c_str(), gizmoMode==g.mode, C_RUST, ImVec2(28,24))){
                gizmoMode=g.mode;
                if(guizmoManager) guizmoManager->SetOperation(g.gop);
            }
            if(isPlayMode) ImGui::EndDisabled();
            bx+=30.f;
        }
        if(isPlayMode) ImGui::BeginDisabled();
        {
            static bool worldMode=true;
            ImGui::SetCursorPos(ImVec2(bx,cy));
            if(TBToggle(worldMode?"Wld##gm":"Loc##gm", true, C_GOLD, ImVec2(32,24))){
                worldMode=!worldMode;
                if(guizmoManager) guizmoManager->SetMode(worldMode?GuizmoManager::Mode::WORLD:GuizmoManager::Mode::LOCAL);
            }
            bx+=34.f;
        }
        if(isPlayMode) ImGui::EndDisabled();
        sep();

        struct { const char* lbl; bool* flag; ImU32 col; } vBtns[]={
            {"Grid", &showGrid,         C_TEAL  },
            {"Wire", &showWireframe,    C_GOLD  },
            {"Phys", &showPhysicsDebug, C_YELLOW},
        };
        for(auto& v:vBtns){
            ImGui::SetCursorPos(ImVec2(bx,cy));
            float bw=ImGui::CalcTextSize(v.lbl).x+14.f;
            if(TBToggle((std::string(v.lbl)+"##vb").c_str(),*v.flag,v.col,ImVec2(bw,24))) *v.flag=!*v.flag;
            bx+=bw+2.f;
        }
        sep();

        ImGui::SetCursorPos(ImVec2(bx,cy));
        if(BtnFlat("Focus##tb",ImVec2(44,24))){
            if(hasSelection&&registry->valid(selectedEntity))
                if(auto* t=registry->try_get<Transform>(selectedEntity)){
                    camera->pos=t->pos+glm::vec3(3,3,3);
                    camera->front=glm::normalize(t->pos-camera->pos); camera->updateFront();
                }
        }
        bx+=46.f;
        ImGui::SetCursorPos(ImVec2(bx,cy));
        if(BtnFlat("Reset##tb",ImVec2(44,24))){
            camera->pos=glm::vec3(10,10,10);
            camera->front=glm::normalize(glm::vec3(0)-camera->pos); camera->updateFront();
        }
        bx+=46.f; sep();

        ImGui::SetCursorPos(ImVec2(bx,cy));
        if(TBToggle("Anim##tab",g_showAnimPanel,C_TEAL,ImVec2(40,24))) g_showAnimPanel=!g_showAnimPanel;
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("Animation Editor");
        bx+=42.f;
        
        ImGui::SetCursorPos(ImVec2(bx,cy));
        if(TBToggle("Mat##tab",g_showMatPanel,C_DTEAL,ImVec2(36,24))) g_showMatPanel=!g_showMatPanel;
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("Material Editor");
        bx+=38.f;

        ImGui::SetCursorPos(ImVec2(bx,cy));
        if(TBToggle("Audio##tab",g_showAudioPanel,C_GREEN,ImVec2(46,24))) g_showAudioPanel=!g_showAudioPanel;
        if(ImGui::IsItemHovered()) ImGui::SetTooltip("Audio Mixer");
        bx+=48.f; sep();

        dl->AddCircleFilled(ImVec2(wp.x+bx+5.f, wp.y+TBH*0.5f), 4.f,
            isPlayMode ? C_GREEN : C_BORDER_ACT);
        ImGui::SetCursorPos(ImVec2(bx+13.f, (TBH-ImGui::GetTextLineHeight())*0.5f));
        ImGui::PushStyleColor(ImGuiCol_Text, isPlayMode?V_GREEN:V_TEXT_3);
        ImGui::TextUnformatted(isPlayMode?"PLAY":"EDIT");
        ImGui::PopStyleColor();
        bx+=50.f;

        if(!isPlayMode){
            ImGui::SetCursorPos(ImVec2(bx,cy));
            ImGui::PushStyleColor(ImGuiCol_Button,        IM_COL32(16,60,22,255));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(24,88,32,255));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  IM_COL32(36,118,48,255));
            ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_0);
            if(ImGui::Button("▶  Play##pb",ImVec2(80,24))){
                playSnapshot.clear();
                auto sn=registry->view<Transform>();
                for(auto e:sn) playSnapshot[e]=registry->get<Transform>(e);
                isPlayMode=true;
                {
                        auto animView2 = registry->view<Animator>();
                        for (auto ae : animView2)
                        {
                            auto& anim2 = animView2.get<Animator>(ae);
                            if (anim2.currentAnimationIndex < 0 && !anim2.animations.empty())
                                anim2.currentAnimationIndex = 0;
                            if (anim2.currentAnimationIndex >= 0)
                            {
                                anim2.isPlaying  = true;
                                anim2.currentTime = 0.f;
                            }
                        }
                    }
                physicsReset();
                auto sv2=registry->view<ScriptComponent>();
                for(auto e:sv2) registry->get<ScriptComponent>(e).initialized=false;
                DebugOverlay::Get().isEditorPlayMode = true;
                DebugOverlay::Get().showDebugOverlay  = true;
            }
            ImGui::PopStyleColor(4);
        } else {
            ImGui::SetCursorPos(ImVec2(bx,cy));
            ImGui::PushStyleColor(ImGuiCol_Button,        IM_COL32(78,14,14,255));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(112,22,22,255));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  IM_COL32(152,30,30,255));
            ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_0);
            if(ImGui::Button("■  Stop##sb",ImVec2(80,24))){
                isPlayMode=false;
                {
                        auto animView3 = registry->view<Animator>();
                        for (auto ae : animView3)
                        {
                            auto& anim3 = animView3.get<Animator>(ae);
                            anim3.isPlaying  = false;
                            anim3.currentTime = 0.f;
                            anim3.blendWeight = 0.f;
                            anim3.blendClipIndex = -1;
                        }
                    }
                physicsReset();
                for(auto& [e,st]:playSnapshot)
                    if(registry->valid(e)&&registry->all_of<Transform>(e)) registry->get<Transform>(e)=st;
                playSnapshot.clear();
                auto sv2=registry->view<ScriptComponent>();
                for(auto e:sv2) registry->get<ScriptComponent>(e).initialized=false;
                DebugOverlay::Get().isEditorPlayMode = false;
                DebugOverlay::Get().showDebugOverlay  = false;
            }
            ImGui::PopStyleColor(4);
            float pulse=0.55f+0.45f*sinf((float)glfwGetTime()*4.f);
            ImGui::SameLine(0,10);
            ImGui::SetCursorPosY((TBH-ImGui::GetTextLineHeight())*0.5f);
            ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.2f,1.f,0.2f,pulse));
            ImGui::TextUnformatted("● PLAY MODE");
            ImGui::PopStyleColor();
        }
        bx+=84.f; sep();

        if(isPlayMode) ImGui::BeginDisabled();
        ImGui::SetCursorPos(ImVec2(bx,cy));
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.12f,0.12f,0.15f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f,0.18f,0.22f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_RUST_018);
        ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_1);
        if(ImGui::Button("Build##tb",ImVec2(56,24))){
            buildMessages.clear(); isBuilding=true;
            if(SceneSerializer::SaveScene("Scenes/build_game.json",registry,renderer)){
                g_buildSuccess=GameBuilder::BuildGame("Scenes/build_game.json","game",&buildMessages);
                snprintf(g_lastBuildStatus,256,g_buildSuccess?"✓ Build OK":"✗ Build failed");
                buildSuccess=g_buildSuccess;
            }
            isBuilding=false;
        }
        ImGui::PopStyleColor(4);
        bx+=58.f;

        ImGui::SetCursorPos(ImVec2(bx,cy));
        if(!g_buildSuccess) ImGui::BeginDisabled();
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.08f,0.16f,0.12f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.12f,0.24f,0.18f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_TEAL_DIM);
        ImGui::PushStyleColor(ImGuiCol_Text,          V_TEAL);
        if(ImGui::Button("Launch##tb",ImVec2(58,24)))
            GameBuilder::LaunchGameExe("game","Scenes/build_game.json");
        ImGui::PopStyleColor(4);
        if(!g_buildSuccess) ImGui::EndDisabled();
        bx+=60.f;

        if(strlen(g_lastBuildStatus)>0){
            ImGui::SetCursorPos(ImVec2(bx,(TBH-ImGui::GetTextLineHeight())*0.5f));
            ImGui::PushStyleColor(ImGuiCol_Text,
                g_buildSuccess?ImVec4(0.3f,1.f,0.3f,1.f):ImVec4(1.f,0.4f,0.4f,1.f));
            ImGui::TextUnformatted(g_lastBuildStatus);
            ImGui::PopStyleColor();
            bx+=ImGui::CalcTextSize(g_lastBuildStatus).x+12.f;
        }
        if(isPlayMode) ImGui::EndDisabled();
        sep();

        {
            auto& dbg=DebugOverlay::Get();
            bool dbgOn=dbg.showHUD;
            ImGui::SetCursorPos(ImVec2(bx,cy));
            if(TBToggle("F3 Debug##tb",dbgOn,C_DTEAL,ImVec2(72,24))){
                bool next=!dbgOn;
                dbg.showHUD=dbg.showLines=dbg.showBoxes=dbg.showLabels=dbg.showEntityInfo=next;
            }
        }
    }
    ImGui::End();

    // =========================================================================
    //  VIEWPORT
    // =========================================================================
    {
        float vpW = MID_W;
        bool  anyOverlay = g_showAnimPanel || g_showMatPanel || g_showAudioPanel;
        if(anyOverlay) vpW = OV_X - LW;
        if(vpW < 64.f) vpW = 64.f;

        ImGui::SetNextWindowPos(ImVec2(MID_X,VPY),ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(vpW,MID_H),ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
        ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(0,0,0,1));
        ImGui::Begin("##vp",nullptr,
            ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
            ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleColor(); ImGui::PopStyleVar();

        ImVec2 vpsz=ImGui::GetContentRegionAvail();
        if(vpsz.x<1)vpsz.x=1; if(vpsz.y<1)vpsz.y=1;
        if((int)vpsz.x!=renderer->viewportW||(int)vpsz.y!=renderer->viewportH)
            renderer->resizeViewport((int)vpsz.x,(int)vpsz.y);
        ImGui::Image((void*)(intptr_t)renderer->viewportTex,vpsz,ImVec2(0,1),ImVec2(1,0));

        if(!isPlayMode&&hasSelection&&registry->valid(selectedEntity)&&guizmoManager)
            if(registry->all_of<Transform>(selectedEntity)){
                auto& t=registry->get<Transform>(selectedEntity);
                ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
                ImVec2 im=ImGui::GetItemRectMin(), is=ImGui::GetItemRectSize();
                ImGuizmo::SetRect(im.x,im.y,is.x,is.y);
                if(guizmoManager->Manipulate(t.pos,sEuler,t.scale)) t.rot=glm::quat(glm::radians(sEuler));
            }

        bool gz=guizmoManager&&guizmoManager->IsUsing();
        viewportFocused=ImGui::IsItemHovered();
        viewportRightMouse=viewportFocused&&!gz&&glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_RIGHT);

        {
            auto* dl=ImGui::GetWindowDrawList();
            ImVec2 wp2=ImGui::GetWindowPos();
            const char* ms=isPlayMode?"SIMULATION":"PERSPECTIVE";
            float mw=ImGui::CalcTextSize(ms).x+14.f;
            float mx=wp2.x+8.f, my=wp2.y+8.f;
            dl->AddRectFilled({mx,my},{mx+mw,my+19.f},isPlayMode?IM_COL32(8,30,10,215):IM_COL32(0,0,0,160),3.f);
            dl->AddRect({mx,my},{mx+mw,my+19.f},isPlayMode?C_GREEN:C_BORDER_ACT,3.f,0,1.f);
            ImGui::SetCursorPos(ImVec2(mx-wp2.x+7.f,my-wp2.y+2.f));
            ImGui::PushStyleColor(ImGuiCol_Text,isPlayMode?V_GREEN:V_TEXT_2);
            ImGui::TextUnformatted(ms); ImGui::PopStyleColor();
            char ci[96]; snprintf(ci,96,"%.1f  %.1f  %.1f  |  Y%.0f P%.0f",
                camera->pos.x,camera->pos.y,camera->pos.z,camera->yaw,camera->pitch);
            float cw2=ImGui::CalcTextSize(ci).x+10.f;
            float cx2=wp2.x+vpW-cw2-8.f, cy2=wp2.y+8.f;
            dl->AddRectFilled({cx2,cy2},{cx2+cw2,cy2+18.f},IM_COL32(0,0,0,130),3.f);
            ImGui::SetCursorPos(ImVec2(cx2-wp2.x+5.f,cy2-wp2.y+2.f));
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted(ci); ImGui::PopStyleColor();
            if(hasSelection&&registry->valid(selectedEntity)){
                std::string sn=registry->all_of<Name>(selectedEntity)?registry->get<Name>(selectedEntity).value:"node";
                char sf[128]; snprintf(sf,128,"  %s  ",sn.c_str());
                float slw=ImGui::CalcTextSize(sf).x+4.f;
                float slx=wp2.x+vpW*0.5f-slw*0.5f, sly=wp2.y+MID_H-26.f;
                dl->AddRectFilled({slx,sly},{slx+slw,sly+15.f},IM_COL32(0,0,0,150),3.f);
                dl->AddRect({slx,sly},{slx+slw,sly+15.f},C_RUST_MED,3.f,0,1.f);
                ImGui::SetCursorPos(ImVec2(slx-wp2.x,sly-wp2.y+1.f));
                ImGui::PushStyleColor(ImGuiCol_Text,V_RUST_LIT); ImGui::TextUnformatted(sf); ImGui::PopStyleColor();
            }
            if(!isPlayMode){
                ImGui::SetCursorPos(ImVec2(8.f,MID_H-15.f));
                ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3);
                ImGui::TextUnformatted("RMB+WASD Navigate   Shift Sprint   T/R/S Gizmo");
                ImGui::PopStyleColor();
            }
        }
        ImGui::End();
    }

    // =========================================================================
    //  INSPECTOR
    // =========================================================================
    {
        float inspH=MID_H*0.62f;
        ImGui::SetNextWindowPos(ImVec2(SW-RW,VPY),ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(RW,inspH),ImGuiCond_Always);
        ImGui::Begin("##inspector",nullptr,
            ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
            ImGuiWindowFlags_NoBringToFrontOnFocus);

        if(hasSelection&&registry->valid(selectedEntity)){
            std::string eName=registry->all_of<Name>(selectedEntity)?registry->get<Name>(selectedEntity).value:"node";
            PanelHeader("Inspector",RW);
            {
                static char nb[256]=""; static entt::entity ls=entt::null;
                if(ls!=selectedEntity){strncpy(nb,eName.c_str(),255);ls=selectedEntity;}
                ImGui::SetCursorPosX(PAD);
                ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);
                ImGui::PushStyleColor(ImGuiCol_Border,V_BORDER_MID);
                ImGui::SetNextItemWidth(RW-PAD*2.f);
                if(ImGui::InputText("##nn",nb,256,ImGuiInputTextFlags_EnterReturnsTrue))
                    if(strlen(nb)>0){
                        if(!registry->all_of<Name>(selectedEntity)) registry->emplace<Name>(selectedEntity,Name{std::string(nb)});
                        else registry->get<Name>(selectedEntity).value=std::string(nb);
                    }
                ImGui::PopStyleColor(2); ImGui::PopStyleVar();
                ImGui::Dummy(ImVec2(0,3.f));
            }
            auto& t=registry->get<Transform>(selectedEntity);
            if(Section("  Transform")){
                BeginProps("##tf");
                PropDrag3("Location","##pos",glm::value_ptr(t.pos),0.05f);
                PropDrag3("Rotation","##rot",glm::value_ptr(sEuler),0.3f);
                t.rot=glm::quat(glm::radians(sEuler));
                PropDrag3("Scale",   "##scl",glm::value_ptr(t.scale),0.01f);
                EndProps();
                if(registry->all_of<Parent>(selectedEntity)){
                    auto& par=registry->get<Parent>(selectedEntity);
                    std::string pn=registry->valid(par.entity)&&registry->all_of<Name>(par.entity)?registry->get<Name>(par.entity).value:"?";
                    ImGui::SetCursorPosX(PAD);
                    ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted("parent:"); ImGui::PopStyleColor();
                    ImGui::SameLine(0,4); ImGui::PushStyleColor(ImGuiCol_Text,V_RUST); ImGui::TextUnformatted(pn.c_str()); ImGui::PopStyleColor();
                    ImGui::SameLine(0,5);
                    if(BtnFlat("Unparent##insp",ImVec2(56,15))){
                        entt::entity op=par.entity;
                        if(registry->valid(op)&&registry->all_of<Children>(op)){auto& ok=registry->get<Children>(op).list;ok.erase(std::remove(ok.begin(),ok.end(),selectedEntity),ok.end());}
                        registry->remove<Parent>(selectedEntity);
                        if(registry->all_of<LocalOffset>(selectedEntity)) registry->remove<LocalOffset>(selectedEntity);
                    }
                }
                ImGui::Dummy(ImVec2(0,2.f));
            }

            // ── Material section — reads/writes directly from entity Material ──
            // ── FIX: no longer reads from g_mat.lib for tex slots (was broken) ─
            if(registry->all_of<Material>(selectedEntity))
            {
                if(Section("  Material"))
                {
                    auto& m = registry->get<Material>(selectedEntity);

                    // Per-material path buffers — keyed by entity id
                    static std::unordered_map<uint32_t, std::array<char[512],4>> s_matPaths;
                    uint32_t eid = (uint32_t)(entt::to_integral(selectedEntity));
                    if(s_matPaths.find(eid)==s_matPaths.end()){
                        auto& p=s_matPaths[eid];
                        p[0][0]=p[1][0]=p[2][0]=p[3][0]='\0';
                    }
                    auto& mp = s_matPaths[eid];

                    BeginProps("##imat");

                    PropLabel("Base Color");
                    ImGui::SetNextItemWidth(-1);
                    ImGui::ColorEdit3("##alb", glm::value_ptr(m.color));

                    PropLabel("Roughness");
                    ImGui::SetNextItemWidth(-1);
                    ImGui::SliderFloat("##rough", &m.roughness, 0.f, 1.f, "%.3f");

                    PropLabel("Metalness");
                    ImGui::SetNextItemWidth(-1);
                    ImGui::SliderFloat("##metal", &m.metalness, 0.f, 1.f, "%.3f");

                    PropLabel("Emissive");
                    ImGui::SetNextItemWidth(-1);
                    ImGui::SliderFloat("##emis", &m.emissive, 0.f, 5.f, "%.3f");

                    // Texture slots bound directly to Material component
                    float fw = RW - PAD * 2.f - 12.f;
                    TexSlot("Diffuse",   m.diffuseTex,  mp[0], 512, fw);
                    TexSlot("Normal",    m.normalTex,   mp[1], 512, fw);
                    TexSlot("Rough/Met", m.roughMetTex, mp[2], 512, fw);
                    TexSlot("Emissive",  m.emissiveTex, mp[3], 512, fw);

                    EndProps();
                    ImGui::Dummy(ImVec2(0, 2.f));
                }
            }

            if(Section("  Physics",false)){
                bool hC=registry->all_of<Collider>(selectedEntity);
                if(hC){
                    auto& col=registry->get<Collider>(selectedEntity);
                    BeginProps("##col");
                    PropDrag3("Offset", "##co",glm::value_ptr(col.offset), 0.02f);
                    PropDrag3("Extents","##ce",glm::value_ptr(col.extents),0.02f);
                    PropLabel("Trigger"); ImGui::Checkbox("##ct",&col.isTrigger);
                    EndProps();
                    ImGui::SetCursorPosX(PAD);
                    if(BtnRed("Remove Collider##rc",ImVec2(-1,18))) registry->remove<Collider>(selectedEntity);
                } else {
                    ImGui::SetCursorPosX(PAD);
                    if(BtnRust("+ Add Collider##ac",ImVec2(-1,20))) registry->emplace<Collider>(selectedEntity,Collider{glm::vec3(0),glm::vec3(0.5f),false});
                }
                ImGui::Dummy(ImVec2(0,3.f));
                bool hR=registry->all_of<Rigidbody>(selectedEntity);
                if(hR){
                    auto& rb=registry->get<Rigidbody>(selectedEntity);
                    BeginProps("##rb");
                    PropDrag1("Mass","##rbm",&rb.mass,0.1f,0.f,1000.f);
                    PropLabel("Gravity");   ImGui::Checkbox("##rbg",&rb.useGravity);
                    PropLabel("Kinematic"); ImGui::Checkbox("##rbk",&rb.isKinematic);
                    EndProps();
                    ImGui::SetCursorPosX(PAD); ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_2); ImGui::TextUnformatted("Freeze Rot:"); ImGui::PopStyleColor();
                    ImGui::SameLine(0,4); ImGui::Checkbox("X##rfx",&rb.freezeRotationX);
                    ImGui::SameLine(0,4); ImGui::Checkbox("Y##rfy",&rb.freezeRotationY);
                    ImGui::SameLine(0,4); ImGui::Checkbox("Z##rfz",&rb.freezeRotationZ);
                    ImGui::SetCursorPosX(PAD);
                    if(BtnRed("Remove Rigidbody##rrb",ImVec2(-1,18))) registry->remove<Rigidbody>(selectedEntity);
                } else {
                    float hw=(RW-PAD*2.f-3.f)*.5f;
                    ImGui::SetCursorPosX(PAD);
                    if(BtnFlat("+ Static##sb",ImVec2(hw,20))) registry->emplace<Rigidbody>(selectedEntity,Rigidbody{glm::vec3(0),glm::vec3(0),0.f,false,true});
                    ImGui::SameLine(0,3);
                    if(BtnRust("+ Dynamic##db",ImVec2(hw,20))) registry->emplace<Rigidbody>(selectedEntity,Rigidbody{glm::vec3(0),glm::vec3(0),1.f,true,false});
                }
                ImGui::Dummy(ImVec2(0,2.f));
            }
              if(Section("  Scripts",false)){
                if(!registry->valid(selectedEntity)) goto scripts_section_done;

                if(registry->all_of<ScriptComponent>(selectedEntity)){

                    // ── Draw existing scripts ────────────────────────────────
                    // Work from a PATH COPY so mutations don't invalidate the loop.
                    int removeIdx = -1;
                    {
                        auto& sc = registry->get<ScriptComponent>(selectedEntity);
                        std::vector<std::string> pathsCopy = sc.scriptPaths;

                        for(int i = 0; i < (int)pathsCopy.size(); i++){
                            ImVec2 sm2 = ImGui::GetCursorScreenPos();
                            float  srH = ImGui::GetTextLineHeight() + 6.f;
                            auto*  dsc = ImGui::GetWindowDrawList();
                            dsc->AddRectFilled(sm2, ImVec2(sm2.x+RW, sm2.y+srH), C_BG_RAISED);
                            dsc->AddRectFilled(sm2, ImVec2(sm2.x+2.f, sm2.y+srH), C_RUST);
                            dsc->AddLine(ImVec2(sm2.x, sm2.y+srH-1),
                                         ImVec2(sm2.x+RW, sm2.y+srH-1), C_BORDER_DIM, 1.f);
                            ImGui::SetCursorPosX(PAD+4.f);
                            ImGui::SetCursorPosY(ImGui::GetCursorPosY()+3.f);
                            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_1);
                            std::string sp = pathsCopy[i];
                            if(sp.size() > 26) sp = "..." + sp.substr(sp.size()-23);
                            ImGui::TextUnformatted(sp.c_str());
                            ImGui::PopStyleColor();
                            ImGui::SameLine(RW-22.f-PAD);
                            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_3);
                            if(ImGui::SmallButton(("x##sr"+std::to_string(i)).c_str()))
                                removeIdx = i;
                            ImGui::PopStyleColor();
                            ImGui::Dummy(ImVec2(0,1.f));
                        }
                    }
                    // Apply removal AFTER the loop — fresh component ref, no stale ptr
                    if(removeIdx >= 0 && registry->valid(selectedEntity)){
                        auto& sc = registry->get<ScriptComponent>(selectedEntity);
                        if(removeIdx < (int)sc.scripts.size())
                            sc.scripts.erase(sc.scripts.begin() + removeIdx);
                        if(removeIdx < (int)sc.scriptPaths.size())
                            sc.scriptPaths.erase(sc.scriptPaths.begin() + removeIdx);
                    }

                    // ── Buttons ──────────────────────────────────────────────
                    float hw2 = (RW-PAD*2.f-3.f) * .5f;
                    ImGui::SetCursorPosX(PAD);
                    if(BtnFlat("New Script##ns",    ImVec2(hw2,18))) ImGui::OpenPopup("##NSPop");
                    ImGui::SameLine(0,3);
                    if(BtnRust("Attach Script##as", ImVec2(hw2,18))) ImGui::OpenPopup("##ASPop");

                    // ── New Script popup (unchanged) ─────────────────────────
                    static char nsn[128] = "";
                    if(ImGui::BeginPopup("##NSPop")){
                        ImGui::PushStyleColor(ImGuiCol_Text, V_RUST);
                        ImGui::TextUnformatted("New Script");
                        ImGui::PopStyleColor();
                        HRule();
                        ImGui::SetNextItemWidth(180);
                        ImGui::InputText("Name##nscn", nsn, 128);
                        if(BtnRust("Create##nsc", ImVec2(75,18))){
                            if(strlen(nsn) > 0){
                                ScriptManager::Instance().CreateScriptFile(nsn);
                                ImGui::CloseCurrentPopup();
                                nsn[0] = '\0';
                            }
                        }
                        ImGui::SameLine(0,3);
                        if(BtnFlat("Cancel##nscx", ImVec2(65,18))){
                            ImGui::CloseCurrentPopup();
                            nsn[0] = '\0';
                        }
                        ImGui::EndPopup();
                    }

                    // ── Attach Script popup — DEFERRED ADD (crash fix) ───────
                    //
                    //  OLD BUG: called registry->get<ScriptComponent>() inside the
                    //  popup loop, then sc.scripts.push_back() which can reallocate
                    //  the vector while `sc` is a live reference.  The entt
                    //  sparse_set assertion fires because SetEntity() may also
                    //  emplace components, resizing internal storage mid-iteration.
                    //
                    //  FIX: only RECORD the chosen name inside the popup.
                    //  Perform the actual registry mutation AFTER EndPopup()
                    //  so zero live component refs exist during the add.
                    //
                    static std::string s_pendingScriptName;
                    if(ImGui::BeginPopup("##ASPop")){
                        ImGui::PushStyleColor(ImGuiCol_Text, V_RUST);
                        ImGui::TextUnformatted("Select Script");
                        ImGui::PopStyleColor();
                        HRule();
                        auto names = ScriptManager::Instance().GetAllScriptNames();
                        if(names.empty()){
                            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_3);
                            ImGui::TextUnformatted("No scripts.");
                            ImGui::PopStyleColor();
                        }
                        for(auto& nm : names){
                            if(ImGui::Selectable(nm.c_str())){
                                s_pendingScriptName = nm;   // ← record only, no registry touch
                                ImGui::CloseCurrentPopup();
                            }
                        }
                        ImGui::EndPopup();
                    }

                    // ── Execute pending add — outside popup, no live refs ────
                   if(!s_pendingScriptName.empty() && registry->valid(selectedEntity)){
    LOG_INFO("[DEBUG] Attaching script: " + s_pendingScriptName);  // ← ADD THIS
    auto s = ScriptManager::Instance().CreateScript(s_pendingScriptName);
    LOG_INFO("[DEBUG] CreateScript returned: " + std::string(s ? "valid" : "null"));  // ← ADD THIS
    if(s){
        s->SetEntity(selectedEntity, registry);
        registry->get_or_emplace<ScriptComponent>(selectedEntity);
        auto* sc2 = registry->try_get<ScriptComponent>(selectedEntity);
        LOG_INFO("[DEBUG] sc2 is: " + std::string(sc2 ? "valid" : "null"));  // ← ADD THIS
        if(sc2){
            sc2->scriptPaths.push_back(s_pendingScriptName);
            sc2->scripts.push_back(std::move(s));
            sc2->initialized = false;
        }
    }
    s_pendingScriptName.clear();
}

                } else {
                    ImGui::SetCursorPosX(PAD);
                    if(BtnRust("+ Add Script Component##asc", ImVec2(-1,20)))
                        registry->emplace<ScriptComponent>(selectedEntity);
                }
                ImGui::Dummy(ImVec2(0,2.f));
                scripts_section_done:;
            }
             if(registry->all_of<Animator>(selectedEntity)){
                if(Section("  Animator",false)){
                    auto& anim=registry->get<Animator>(selectedEntity);
                    BeginProps("##anmi");
                    PropLabel("Clips");
                    ImGui::PushStyleColor(ImGuiCol_Text,V_TEAL);
                    ImGui::Text("%d clips",(int)anim.animations.size());
                    ImGui::PopStyleColor();
                    PropDrag1("Speed","##ais",&anim.speed,0.05f,0.f,5.f);
                    PropLabel("Loop"); ImGui::Checkbox("##ail",&anim.looping);
                    if(anim.currentAnimationIndex>=0&&anim.currentAnimationIndex<(int)anim.animations.size()){
                        const auto& ac=anim.animations[anim.currentAnimationIndex];
                        PropLabel("Clip");
                        ImGui::PushStyleColor(ImGuiCol_Text,V_TEAL);
                        ImGui::TextUnformatted(ac.name.c_str());
                        ImGui::PopStyleColor();
                        PropLabel("Time"); ImGui::SetNextItemWidth(-1);
                        if(ImGui::SliderFloat("##aitl",&anim.currentTime,0.f,ac.duration,"%.2fs"))
                            anim.isPlaying=false;
                    }
                    EndProps();
                    float bw3=(RW-PAD*2.f-6.f)/3.f;
                    ImGui::SetCursorPosX(PAD);
                    ImGui::PushStyleColor(ImGuiCol_Button,IM_COL32(18,64,26,255));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,IM_COL32(28,92,38,255));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive,IM_COL32(40,128,54,255));
                    ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_0);
                    if (ImGui::Button("Play##aip", ImVec2(bw3, 20)))
                    {
                        anim.isPlaying = true;
                        // Ensure a clip is selected so playback actually starts
                        if (anim.currentAnimationIndex < 0 && !anim.animations.empty())
                            anim.currentAnimationIndex = 0;
                        anim.currentTime = 0.f;
                    }
                    ImGui::PopStyleColor(4);
                    ImGui::SameLine(0,3);
                    if(BtnFlat("Pause##aip2",ImVec2(bw3,20))) anim.isPlaying=false;
                    ImGui::SameLine(0,3);
                    if(BtnRed("Stop##ais2",ImVec2(bw3,20))){anim.isPlaying=false;anim.currentTime=0.f;}
                    ImGui::Dummy(ImVec2(0,3.f));
                    ImGui::SetCursorPosX(PAD);
                    // FIX: tell the workspace which entity to edit before opening
                    if(BtnTeal("Open Anim Editor##oae",ImVec2(-1,20))){
                        g_showAnimPanel=true;
                        AnimationWorkspace::OpenForEntity(selectedEntity,
                            anim.currentAnimationIndex>=0 ? anim.currentAnimationIndex : 0);
                        auto& ast=AnimationWorkspace::State();
                        ast.isOpen=true;
                        ast.isDocked=true;
                    }
                    ImGui::Dummy(ImVec2(0,2.f));
                }
            } else {
                ImGui::Dummy(ImVec2(0,3.f)); ImGui::SetCursorPosX(PAD);
                if (BtnTeal("+ Add Animator##adda", ImVec2(-1, 20)))
            {
                // FIX: do NOT auto-play; start with no clip selected
                Animator newAnim;
                newAnim.isPlaying             = false;
                newAnim.currentAnimationIndex = -1;
                registry->emplace<Animator>(selectedEntity, newAnim);

                g_showAnimPanel = true;
                AnimationWorkspace::OpenForEntity(selectedEntity, 0);
                auto& ast = AnimationWorkspace::State();
                ast.isOpen   = true;
                ast.isDocked = true;
                LOG_SUCCESS("Animator added");
            }
            }
            ImGui::Dummy(ImVec2(0,6.f)); HRule(0.1f);
            ImGui::SetCursorPosX(PAD);
            if(BtnRed("Remove Node##rn",ImVec2(-1,20))){
                renderer->entities.erase(std::remove(renderer->entities.begin(),renderer->entities.end(),selectedEntity),renderer->entities.end());
                registry->destroy(selectedEntity); selectedEntity=entt::null; hasSelection=false;
            }
        } else {
            PanelHeader("Inspector",RW,C_BORDER_MID);
            ImGui::Dummy(ImVec2(0,20.f));
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3);
            auto ctr=[&](const char* s){ ImGui::SetCursorPosX((RW-ImGui::CalcTextSize(s).x)*.5f); ImGui::TextUnformatted(s); };
            ctr("No node selected"); ctr("Select from Scene Graph");
            ImGui::PopStyleColor();
        }
        ImGui::End();

        float cvH=MID_H-inspH;
        ImGui::SetNextWindowPos(ImVec2(SW-RW,VPY+inspH),ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(RW,cvH),ImGuiCond_Always);
        ImGui::Begin("##camview",nullptr,
            ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
            ImGuiWindowFlags_NoBringToFrontOnFocus);
        PanelHeader("Cam View",RW,C_DTEAL);
        auto cv2=registry->view<Transform,CameraComponent>();
        int cc=0;
        for(auto ce:cv2){
            auto& ct2=registry->get<Transform>(ce); auto& ccc=registry->get<CameraComponent>(ce);
            auto* dl3=ImGui::GetWindowDrawList();
            ImGui::SetCursorPosX(PAD);
            dl3->AddCircleFilled(ImVec2(ImGui::GetCursorScreenPos().x+3.f,ImGui::GetCursorScreenPos().y+ImGui::GetTextLineHeight()*.5f),3.f,ccc.isActive?C_GREEN:C_BORDER_ACT);
            ImGui::Dummy(ImVec2(8,0)); ImGui::SameLine(0,3);
            ImGui::PushStyleColor(ImGuiCol_Text,ccc.isActive?V_GREEN:V_TEXT_3); ImGui::Text("cam%d",cc); ImGui::PopStyleColor();
            ImGui::SameLine(0,6); ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::Text("%.1f %.1f %.1f",ct2.pos.x,ct2.pos.y,ct2.pos.z); ImGui::PopStyleColor();
            renderer->renderCameraPreview(registry,ce);
            float pw2=ImGui::GetContentRegionAvail().x-PAD, ph2=pw2*0.5625f;
            if(ph2>cvH-60.f) ph2=cvH-60.f;
            ImGui::SetCursorPosX(PAD);
            ImVec2 ip=ImGui::GetCursorScreenPos();
            ImGui::Image((void*)(intptr_t)renderer->cameraPreviewTex,ImVec2(pw2,ph2),ImVec2(0,1),ImVec2(1,0));
            ImGui::GetWindowDrawList()->AddRect(ip,ImVec2(ip.x+pw2,ip.y+ph2),C_BORDER_MID,0,0,1.f);
            ImGui::SetCursorPosX(PAD);
            if(BtnFlat(("Select##cv"+std::to_string(cc)).c_str(),ImVec2(-1,15))){selectedEntity=ce;hasSelection=true;}
            HRule(0.1f); cc++;
        }
        if(cc==0){
            ImGui::Dummy(ImVec2(0,8.f)); ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3);
            ImGui::SetCursorPosX((RW-ImGui::CalcTextSize("No cameras").x)*.5f);
            ImGui::TextUnformatted("No cameras"); ImGui::PopStyleColor();
        }
        ImGui::End();
    }

    // =========================================================================
    //  SCENE GRAPH
    // =========================================================================
    ImGui::SetNextWindowPos(ImVec2(0,VPY),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(LW,MID_H+BH),ImGuiCond_Always);
    ImGui::Begin("##sg",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    PanelHeader("Scene Graph",LW,C_RUST);
    {
        float bw=(LW-PAD*2.f-6.f)/3.f;
        ImGui::SetCursorPosX(PAD);
        if(BtnFlat("+Mesh##sg",ImVec2(bw,17))) spawnCube();
        ImGui::SameLine(0,3); if(BtnFlat("+Floor##sg",ImVec2(bw,17))) spawnPlane();
        ImGui::SameLine(0,3); if(BtnDTeal("+Cam##sg",ImVec2(bw,17))) spawnCamera();
        ImGui::Dummy(ImVec2(0,1.f)); HRule(0.15f);
    }
    static entt::entity renEnt=entt::null;
    static char renBuf[256]="";
    static entt::entity dragSrc=entt::null;

    std::function<bool(entt::entity, int)> drawNode = [&](entt::entity e, int depth) -> bool
    {
        if (!registry->valid(e)) return false;

        auto& tr    = registry->get<Transform>(e);
        std::string dname = registry->all_of<Name>(e) ? registry->get<Name>(e).value : "node";
        bool hRB  = registry->all_of<Rigidbody>(e);
        bool hAni = registry->all_of<Animator>(e);
        bool sel  = hasSelection && (e == selectedEntity);

        float rowH  = ImGui::GetTextLineHeight() + 6.f;
        float indX  = PAD + depth * 13.f;

        // Build children list
        std::vector<entt::entity> kids;
        if (registry->all_of<Children>(e))
            for (auto c : registry->get<Children>(e).list)
                if (registry->valid(c)) kids.push_back(c);
        bool hK = !kids.empty();

        // ── Inline rename field ───────────────────────────────────────────────
        if (renEnt == e)
        {
            ImGui::SetCursorPosX(indX);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_Border, V_RUST);
            ImGui::SetNextItemWidth(LW - indX - 32.f);
            bool done = ImGui::InputText(("##ren" + std::to_string((uint32_t)e)).c_str(),
                                         renBuf, 256, ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::PopStyleColor(2); ImGui::PopStyleVar();
            ImGui::SameLine(0, 3);
            if (BtnRust("OK##rn", ImVec2(26, 16)) || done)
            {
                if (strlen(renBuf) > 0)
                {
                    if (!registry->all_of<Name>(e)) registry->emplace<Name>(e, Name{std::string(renBuf)});
                    else                             registry->get<Name>(e).value = std::string(renBuf);
                }
                renEnt = entt::null;
            }
            return false;
        }

        // ── Row background ────────────────────────────────────────────────────
        ImVec2 rMin = ImGui::GetCursorScreenPos();
        ImVec2 rMax = ImVec2(rMin.x + LW, rMin.y + rowH);
        auto*  dl2  = ImGui::GetWindowDrawList();

        if (sel)
        {
            dl2->AddRectFilled(rMin, rMax, C_BG_SEL);
            dl2->AddRectFilled(rMin, ImVec2(rMin.x + 2.f, rMax.y), C_RUST);
        }
        else if (ImGui::IsMouseHoveringRect(rMin, rMax))
        {
            dl2->AddRectFilled(rMin, rMax, C_BG_HOVER);
        }

        // Drop target highlight
        if (dragSrc != entt::null && dragSrc != e && ImGui::IsMouseHoveringRect(rMin, rMax))
        {
            dl2->AddRectFilled(rMin, rMax, C_GREEN_DIM);
            dl2->AddRect(rMin, rMax, C_GREEN, 0, 0, 1.f);
        }

        // Hierarchy indent line
        if (depth > 0)
        {
            float lx = rMin.x + PAD + (depth - 1) * 13.f + 10.f;
            dl2->AddLine(ImVec2(lx, rMin.y + rowH * .5f), ImVec2(lx + 7.f, rMin.y + rowH * .5f), C_BORDER_MID, 1.f);
        }

        // ── Dot indicator ─────────────────────────────────────────────────────
        ImGui::SetCursorPosX(indX);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 3.f);
        {
            ImU32 dot = hAni ? C_TEAL : (hRB ? C_RUST : C_TEXT_2);
            if (hK) dot = hAni ? C_TEAL_LIT : (hRB ? C_RUST_LIT : C_DTEAL);
            ImVec2 dp = ImGui::GetCursorScreenPos();
            dp.y += ImGui::GetTextLineHeight() * .35f;
            dl2->AddCircleFilled(dp, 3.f, dot);
        }
        ImGui::Dummy(ImVec2(8.f, 0));
        ImGui::SameLine(0, 3);

        // ── FIX 1: Tree node / leaf — selection handled via IsItemClicked ─────
        //
        // OLD approach: TreeNode arrow + separate Selectable stacked after it.
        // The TreeNode captured all clicks (expand/collapse), the Selectable
        // never fired for parent nodes.
        //
        // NEW approach: Embed the entity label directly in the TreeNode/Leaf.
        // Use ImGuiTreeNodeFlags_Selected so the row highlights when selected.
        // Check IsItemClicked() AFTER the call to catch clicks on both the
        // arrow AND the label area. Double-click opens rename.

        ImGuiTreeNodeFlags nodeFlags =
            ImGuiTreeNodeFlags_OpenOnArrow    |
            ImGuiTreeNodeFlags_SpanFullWidth  |
            ImGuiTreeNodeFlags_DefaultOpen    |
            (sel ? ImGuiTreeNodeFlags_Selected : 0);

        bool nodeOpen = false;

        ImGui::PushStyleColor(ImGuiCol_Header,        ImVec4(0, 0, 0, 0));   // transparent — we draw our own bg
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, sel ? V_TEXT_0 : V_TEXT_1);

        char nodeId[512];
        snprintf(nodeId, 512, "%s##n%u", dname.c_str(), (uint32_t)e);

        if (hK)
        {
            // Parent node — has expand arrow
            nodeOpen = ImGui::TreeNodeEx(nodeId, nodeFlags);
        }
        else
        {
            // Leaf — no arrow, just a label
            nodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
            ImGui::TreeNodeEx(nodeId, nodeFlags);
            nodeOpen = false; // leaves never "open"
        }

        ImGui::PopStyleColor(4);

        // ── Selection & rename on click ───────────────────────────────────────
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            selectedEntity = e;
            hasSelection   = true;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            renEnt = e;
            strncpy(renBuf, dname.c_str(), 255);
        }

        // ── Tooltip ───────────────────────────────────────────────────────────
        if (ImGui::IsItemHovered() && !hK)
        {
            ImGui::BeginTooltip();
            ImGui::PushStyleColor(ImGuiCol_Text, V_RUST);
            ImGui::Text("%s", dname.c_str());
            ImGui::PopStyleColor();
            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_2);
            ImGui::Text("pos %.2f %.2f %.2f", tr.pos.x, tr.pos.y, tr.pos.z);
            ImGui::PopStyleColor();
            ImGui::EndTooltip();
        }

        // ── Drag source ───────────────────────────────────────────────────────
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
        {
            dragSrc = e;
            ImGui::SetDragDropPayload("STUPA_NODE", &e, sizeof(entt::entity));
            ImGui::PushStyleColor(ImGuiCol_Text, V_RUST);
            ImGui::Text("  %s", dname.c_str());
            ImGui::PopStyleColor();
            ImGui::EndDragDropSource();
        }
        else if (!ImGui::IsMouseDown(0) && dragSrc == e)
        {
            dragSrc = entt::null;
        }

        // ── Drop target ───────────────────────────────────────────────────────
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* pl = ImGui::AcceptDragDropPayload("STUPA_NODE"))
            {
                entt::entity child = *(entt::entity*)pl->Data;

                if (child != e && registry->valid(child) && registry->valid(e))
                {
                    // ── FIX 2a: Check not already a child (prevents duplicates) ─
                    bool alreadyChild = false;
                    if (registry->all_of<Children>(e))
                    {
                        for (auto existing : registry->get<Children>(e).list)
                            if (existing == child) { alreadyChild = true; break; }
                    }

                    if (!alreadyChild)
                    {
                        // Remove from old parent if any
                        if (registry->all_of<Parent>(child))
                        {
                            entt::entity oldParent = registry->get<Parent>(child).entity;
                            if (registry->valid(oldParent) && registry->all_of<Children>(oldParent))
                            {
                                auto& oldKids = registry->get<Children>(oldParent).list;
                                oldKids.erase(std::remove(oldKids.begin(), oldKids.end(), child), oldKids.end());
                            }
                            registry->remove<Parent>(child);
                            if (registry->all_of<LocalOffset>(child))
                                registry->remove<LocalOffset>(child);
                        }

                        // Attach to new parent
                        registry->emplace_or_replace<Parent>(child, Parent{e});

                        // ── FIX 2b: Use get_or_emplace so existing Children ────
                        // component is never discarded. emplace() would no-op if
                        // Children already exists (correct), but get_or_emplace
                        // guarantees we always get a valid ref to push into.
                        auto& kids2 = registry->get_or_emplace<Children>(e).list;
                        kids2.push_back(child);

                        // Compute local offset relative to new parent
                        auto& pt  = registry->get<Transform>(e);
                        auto& ct  = registry->get<Transform>(child);
                        glm::quat inv = glm::inverse(pt.rot);
                        LocalOffset loc;
                        loc.pos   = inv * (ct.pos - pt.pos);
                        loc.rot   = inv * ct.rot;
                        loc.scale = (pt.scale.x > 0.001f) ? ct.scale / pt.scale : glm::vec3(1.f);
                        registry->emplace_or_replace<LocalOffset>(child, loc);

                        // ── FIX 2c: Clear dragSrc immediately after successful drop
                        dragSrc = entt::null;

                        LOG_SUCCESS("Parented '" + (registry->all_of<Name>(child) ?
                            registry->get<Name>(child).value : "node") + "' → '" + dname + "'");
                    }
                }
            }
            ImGui::EndDragDropTarget();
        }

        // ── Context menu ──────────────────────────────────────────────────────
        if (ImGui::BeginPopupContextItem(("##ctx" + std::to_string((uint32_t)e)).c_str()))
        {
            ImGui::PushStyleColor(ImGuiCol_Text, V_RUST);
            ImGui::Text("  %s", dname.c_str());
            ImGui::PopStyleColor();
            HRule(.4f);

            if (ImGui::MenuItem("Rename")) { renEnt = e; strncpy(renBuf, dname.c_str(), 255); }
            if (ImGui::MenuItem("Focus"))  camera->pos = tr.pos - camera->front * 5.f;

            if (ImGui::MenuItem("Duplicate"))
            {
                auto ne = registry->create();
                if (registry->all_of<Transform>(e))  registry->emplace<Transform>(ne, registry->get<Transform>(e));
                if (registry->all_of<Mesh>(e))        registry->emplace<Mesh>(ne, registry->get<Mesh>(e));
                if (registry->all_of<Material>(e))    registry->emplace<Material>(ne, registry->get<Material>(e));
                if (registry->all_of<Collider>(e))    registry->emplace<Collider>(ne, registry->get<Collider>(e));
                if (registry->all_of<Rigidbody>(e))   registry->emplace<Rigidbody>(ne, registry->get<Rigidbody>(e));
                registry->emplace<Name>(ne, Name{dname + "_copy"});
                renderer->entities.push_back(ne);
                selectedEntity = ne;
                hasSelection   = true;
            }

            if (registry->all_of<Parent>(e) && ImGui::MenuItem("Unparent"))
            {
                entt::entity op = registry->get<Parent>(e).entity;
                if (registry->valid(op) && registry->all_of<Children>(op))
                {
                    auto& ok = registry->get<Children>(op).list;
                    ok.erase(std::remove(ok.begin(), ok.end(), e), ok.end());
                }
                registry->remove<Parent>(e);
                if (registry->all_of<LocalOffset>(e)) registry->remove<LocalOffset>(e);
            }

            if (!registry->all_of<Animator>(e))
            {
                ImGui::Separator();
                ImGui::PushStyleColor(ImGuiCol_Text, V_TEAL);
                if (ImGui::MenuItem("Add Animator"))
                {
                    registry->emplace<Animator>(e);
                    LOG_SUCCESS("Animator added to: " + dname);
                }
                ImGui::PopStyleColor();
            }
            else
            {
                ImGui::Separator();
                ImGui::PushStyleColor(ImGuiCol_Text, V_TEAL);
                if (ImGui::MenuItem("Edit Animation"))
                {
                    g_showAnimPanel = true;
                    auto& animR = registry->get<Animator>(e);
                    AnimationWorkspace::OpenForEntity(e, animR.currentAnimationIndex >= 0 ? animR.currentAnimationIndex : 0);
                    auto& ast  = AnimationWorkspace::State();
                    ast.isOpen = true; ast.isDocked = true;
                }
                ImGui::PopStyleColor();
            }

            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text, V_RED);
            if (ImGui::MenuItem("Remove"))
            {
                // Detach children
                if (registry->all_of<Children>(e))
                    for (auto c : registry->get<Children>(e).list)
                        if (registry->valid(c))
                        {
                            registry->remove<Parent>(c);
                            if (registry->all_of<LocalOffset>(c)) registry->remove<LocalOffset>(c);
                        }

                // Detach from own parent
                if (registry->all_of<Parent>(e))
                {
                    entt::entity op2 = registry->get<Parent>(e).entity;
                    if (registry->valid(op2) && registry->all_of<Children>(op2))
                    {
                        auto& ok = registry->get<Children>(op2).list;
                        ok.erase(std::remove(ok.begin(), ok.end(), e), ok.end());
                    }
                }

                registry->destroy(e);
                renderer->entities.erase(std::remove(renderer->entities.begin(), renderer->entities.end(), e), renderer->entities.end());
                if (selectedEntity == e) { selectedEntity = entt::null; hasSelection = false; }

                ImGui::PopStyleColor();
                ImGui::EndPopup();
                if (hK && nodeOpen) ImGui::TreePop();
                return true;
            }
            ImGui::PopStyleColor();
            ImGui::EndPopup();
        }

        // ── Recurse into children ─────────────────────────────────────────────
        if (hK && nodeOpen)
        {
            for (auto ch : kids)
                drawNode(ch, depth + 1);
            ImGui::TreePop();
        }

        return false;
    };


    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(0,0));
    std::vector<entt::entity> toRem;
    for(auto e:renderer->entities){
        if(!registry->valid(e)) continue;
        if(registry->all_of<Parent>(e)) continue;
        if(drawNode(e,0)) toRem.push_back(e);
    }
    for(auto e:toRem) renderer->entities.erase(std::remove(renderer->entities.begin(),renderer->entities.end(),e),renderer->entities.end());
    ImGui::PopStyleVar();
    ImGui::End();

    // =========================================================================
    //  BOTTOM STRIP
    // =========================================================================
    const float B4W = MID_W / 4.f;

    ImGui::SetNextWindowPos(ImVec2(MID_X, BOT_Y),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(B4W, BH),ImGuiCond_Always);
    ImGui::Begin("##modelload",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    PanelHeader("Model Loader",B4W,C_GOLD);
    {
        BeginProps("##mltbl",0.28f);
        PropLabel("File");
        ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT); ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##mlpath",modelPath,512); ImGui::PopStyleColor();
        PropDrag1("Scale","##mlscl",&mScale,0.05f,0.001f,1000.f);
        PropLabel("Physics"); ImGui::Checkbox("##mladd",&addPhys);
        EndProps();
        ImGui::SetCursorPosX(PAD);
        ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted(".obj  .fbx  .gltf  .dae"); ImGui::PopStyleColor();
        ImGui::SetCursorPosX(PAD);
         if(BtnGold("  Import  ##mlimp",ImVec2(-1,22)))
        {
            Model mdl = ModelLoader::LoadModel(modelPath);
            if(mdl.IsValid())
            {
                // ── Extract display name from file path ───────────────────────
                std::string mn = modelPath;
                size_t sl = mn.find_last_of("/\\");
                if(sl != std::string::npos) mn = mn.substr(sl + 1);
                size_t dt = mn.find_last_of(".");
                if(dt != std::string::npos) mn = mn.substr(0, dt);
                static int mc = 0;
                std::string en = mc == 0 ? mn : mn + "." + std::to_string(mc);
                mc++;

                // ── FIX: Create ONE entity for the whole model ────────────────
                // Assimp splits meshes by material slot. A character with body +
                // eyes material = 2 aiMesh entries, both at origin. Creating one
                // entity per mesh gives you stacked doubles. Merge them.
                //
                // Strategy: use the first valid mesh's VAO/indices for rendering.
                // Collect the best texture from any mesh in the model.
                // If you need multi-material later, store all VAOs in a custom
                // component — but for now one entity = one model = no doubles.

                // Find first valid mesh
                MeshData* primaryMesh = nullptr;
                for(auto& mesh : mdl.meshes)
                {
                    if(mesh.IsValid())
                    {
                        primaryMesh = &mesh;
                        break;
                    }
                }

                if(!mdl.meshes.empty())
{
    int validCount = 0;
    entt::entity firstEntity = entt::null;

    for(auto& mesh : mdl.meshes)
    {
        if(!mesh.IsValid()) continue;

        glm::vec3 sp = camera->pos + camera->front * 3.f;
        auto e = registry->create();

        registry->emplace<Transform>(e, Transform{sp, glm::quat(1,0,0,0), glm::vec3(mScale)});
        registry->emplace<Mesh>(e, Mesh{mesh.VAO, (int)mesh.indices.size(), true});

        Material meshMat;
        meshMat.color      = mesh.diffuseColor != glm::vec3(0) ? mesh.diffuseColor : glm::vec3(0.8f);
        meshMat.shader     = renderer->objProg;
        meshMat.roughness  = 0.5f;
        meshMat.metalness  = 0.0f;
        meshMat.emissive   = 0.0f;
        meshMat.diffuseTex = mesh.textureID;
        meshMat.normalTex  = mesh.normalMapID;
        registry->emplace<Material>(e, meshMat);

        // Only first part gets the ModelPath, Name, physics, Animator
        if(validCount == 0)
        {
            registry->emplace<ModelPath>(e, ModelPath{modelPath, mScale});
            registry->emplace<Name>(e, Name{en});

            if(addPhys)
            {
                registry->emplace<Collider>(e, Collider{glm::vec3(0), glm::vec3(0.5f)*mScale, false});
                registry->emplace<Rigidbody>(e, Rigidbody{glm::vec3(0), glm::vec3(0), 1.f, true, false});
            }

            // Auto-attach Animator to root mesh only
            std::string ext = modelPath;
            size_t extDot = ext.find_last_of(".");
            if(extDot != std::string::npos)
            {
                std::string extStr = ext.substr(extDot+1);
                for(auto& ch : extStr) ch = (char)tolower(ch);
                if(extStr=="fbx"||extStr=="dae"||extStr=="gltf"||extStr=="glb")
                {
                    Animator newAnim;
                    newAnim.isPlaying             = false;
                    newAnim.currentAnimationIndex = -1;
                    registry->emplace<Animator>(e, newAnim);

                    // Store bone offset palette so ApplyPose can build the
                    // GPU skinning matrix palette without child Bone entities
                    auto& storedAnim = registry->get<Animator>(e);
                    for (auto& bMesh : mdl.meshes)
                    {
                        if (!bMesh.boneIndexMap.empty())
                        {
                            storedAnim.boneOffsets  = bMesh.boneOffsets;
                            storedAnim.boneIndexMap = bMesh.boneIndexMap;
                            LOG_INFO("Bone palette: " +
                                std::to_string(bMesh.boneIndexMap.size()) + " bones");
                            break;
                        }
                    }

                    LOG_INFO("Auto-attached Animator to: " + en);
                }
            }

            selectedEntity = e;
            hasSelection   = true;
            firstEntity    = e;
        }
        else
        {
            // Child parts: name them part.1, part.2 etc
            registry->emplace<Name>(e, Name{en + ".part" + std::to_string(validCount)});

            // Parent to first entity so they move together
            registry->emplace_or_replace<Parent>(e, Parent{firstEntity});
            if(!registry->all_of<Children>(firstEntity))
                registry->emplace<Children>(firstEntity, Children{});
            registry->get<Children>(firstEntity).list.push_back(e);

            LocalOffset loc;
            loc.pos   = glm::vec3(0);
            loc.rot   = glm::quat(1,0,0,0);
            loc.scale = glm::vec3(mScale);
            registry->emplace<LocalOffset>(e, loc);
        }

        renderer->entities.push_back(e);
        validCount++;
    }

    snprintf(impStatus, 128, "OK: %s (%d parts)", en.c_str(), validCount);
    impOK = true;
    LOG_SUCCESS("Imported: " + en + " (" + std::to_string(validCount) + " parts)");
}
                else
                {
                    snprintf(impStatus, 128, "Failed — no valid meshes in file");
                    impOK = false;
                }
            }
            else
            {
                snprintf(impStatus, 128, "Failed — check path");
                impOK = false;
            }
        }
        if(strlen(impStatus)>0){
            ImGui::SetCursorPosX(PAD);
            ImGui::PushStyleColor(ImGuiCol_Text,impOK?V_GREEN:V_RED);
            ImGui::TextUnformatted(impStatus); ImGui::PopStyleColor();
        }
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(MID_X+B4W, BOT_Y),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(B4W, BH),ImGuiCond_Always);
    ImGui::Begin("##spawnpad",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    PanelHeader("Spawn Pad",B4W,C_RUST);
    {
        struct SE{ const char* lbl; const char* desc; ImU32 col; int t; };
        static const SE es[]={
            {"Mesh Cube",  "Box primitive",     C_RUST,  0},
            {"Floor Plane","Ground surface",    C_DTEAL, 1},
            {"Camera",     "Scene camera",      C_GREEN, 2},
            {"Point Light","Omni light",        C_GOLD,  3},
            {"Spot Light", "Cone spotlight",    C_RUST,  4},
            {"Dir Light",  "Directional / sun", C_DTEAL, 5},
        };
        float cw=(B4W-PAD*2.f-3.f)*.5f;
        ImGui::SetCursorPosX(PAD);
        for(int i=0;i<6;i++){
            if(i%2==1) ImGui::SameLine(0,3);
            else if(i>0) ImGui::SetCursorPosX(PAD);
            auto& s=es[i];
            ImVec2 rm=ImGui::GetCursorScreenPos(); float rh=34.f;
            bool hov=ImGui::IsMouseHoveringRect(rm,ImVec2(rm.x+cw,rm.y+rh));
            auto* dl4=ImGui::GetWindowDrawList();
            dl4->AddRectFilled(rm,ImVec2(rm.x+cw,rm.y+rh),hov?C_BG_HOVER:C_BG_RAISED,2.f);
            dl4->AddRectFilled(rm,ImVec2(rm.x+3.f,rm.y+rh),s.col);
            dl4->AddRect(rm,ImVec2(rm.x+cw,rm.y+rh),hov?s.col:C_BORDER_DIM,2.f,0,1.f);
            ImGui::SetCursorScreenPos(ImVec2(rm.x+7.f,rm.y+5.f));
            ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(s.col)); ImGui::TextUnformatted(s.lbl); ImGui::PopStyleColor();
            ImGui::SetCursorScreenPos(ImVec2(rm.x+7.f,rm.y+20.f));
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_3); ImGui::TextUnformatted(s.desc); ImGui::PopStyleColor();
            ImGui::SetCursorScreenPos(rm);
            ImGui::InvisibleButton(("##sp"+std::to_string(s.t)).c_str(),ImVec2(cw,rh));
            if(ImGui::IsItemClicked()){
                if(s.t==0) spawnCube();
                else if(s.t==1) spawnPlane();
                else if(s.t==2) spawnCamera();
                else if(s.t==3) spawnPointLight();
                else if(s.t==4) spawnSpotLight();
                else if(s.t==5) spawnDirLight();
            }
        }
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(MID_X+B4W*2.f, BOT_Y),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(B4W, BH),ImGuiCond_Always);
    ImGui::Begin("##logwin",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    PanelHeader("Console",B4W,C_TEXT_2);
    {
        static size_t lastLC=0;
        if(ImGui::BeginTabBar("##logtabs")){
            if(ImGui::BeginTabItem("Runtime")){
                ImGui::BeginChild("##lch",ImVec2(0,-22.f),false,ImGuiWindowFlags_AlwaysVerticalScrollbar);
                const auto& logs=Logger::Instance().GetLogs();
                for(const auto& entry:logs){
                    const char* icon=" i "; ImU32 ic=C_TEXT_2;
                    switch(entry.level){
                        case LogLevel::ERROR_LEVEL: icon=" E "; ic=C_RED;    break;
                        case LogLevel::WARNING:     icon=" W "; ic=C_YELLOW; break;
                        case LogLevel::SUCCESS:     icon="OK "; ic=C_GREEN;  break;
                        case LogLevel::DEBUG:       icon=" D "; ic=C_TEXT_3; break;
                        default: break;
                    }
                    ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(C_TEXT_3)); ImGui::TextUnformatted(entry.timestamp.c_str()); ImGui::PopStyleColor();
                    ImGui::SameLine(0,3); ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(ic)); ImGui::TextUnformatted(icon); ImGui::PopStyleColor();
                    ImGui::SameLine(0,3); ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_1); ImGui::TextUnformatted(entry.message.c_str()); ImGui::PopStyleColor();
                }
                if(logs.size()>lastLC){ImGui::SetScrollHereY(1.f);lastLC=logs.size();}
                ImGui::EndChild();
                if(BtnFlat("Clear##lc",ImVec2(-1,16))){Logger::Instance().Clear();lastLC=0;}
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Build")){
                ImGui::BeginChild("##bch",ImVec2(0,-22.f),false,ImGuiWindowFlags_AlwaysVerticalScrollbar);
                for(const auto& msg:buildMessages){
                    ImVec4 mc=V_TEXT_1;
                    if(msg.find("error:")!=std::string::npos||msg.find("ERROR")!=std::string::npos) mc=V_RED;
                    else if(msg.find("warning:")!=std::string::npos) mc=V_YELLOW;
                    else if(msg.find("SUCCESS")!=std::string::npos) mc=V_GREEN;
                    ImGui::PushStyleColor(ImGuiCol_Text,mc); ImGui::TextUnformatted(msg.c_str()); ImGui::PopStyleColor();
                }
                if(ImGui::GetScrollY()>=ImGui::GetScrollMaxY()-1.f) ImGui::SetScrollHereY(1.f);
                ImGui::EndChild();
                if(BtnFlat("Clear##bc",ImVec2(-1,16))) buildMessages.clear();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(MID_X+B4W*3.f, BOT_Y),ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(B4W, BH),ImGuiCond_Always);
    ImGui::Begin("##sceneio",nullptr,
        ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    PanelHeader("Scene",B4W,C_GREEN);
    {
        ImGui::SetCursorPosX(PAD);
        ImGui::PushStyleColor(ImGuiCol_FrameBg,V_BG_INPUT);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);
        ImGui::PushStyleColor(ImGuiCol_Border,V_BORDER_MID);
        ImGui::SetNextItemWidth(B4W-PAD*2.f);
        ImGui::InputText("##scpath",scenePath,256);
        ImGui::PopStyleVar(); ImGui::PopStyleColor(2);
        ImGui::Dummy(ImVec2(0,3.f));
        ImGui::SetCursorPosX(PAD);
        if(BtnFlat("  Save Level##sl",ImVec2(B4W-PAD*2.f,24))){
    SceneSerializer::SaveScene(scenePath,registry,renderer);
    {
        std::string base = std::string(scenePath);
        size_t d = base.find_last_of('.'); if(d!=std::string::npos) base=base.substr(0,d);
        SceneSerializer::SaveEditorCamera(base+".editorcam.json", *camera);
        std::vector<SerializedMatEntry> slib;
        for(auto& me : g_mat.lib){
            SerializedMatEntry se;
            se.name=me.name; se.color=me.color;
            se.roughness=me.roughness; se.metalness=me.metalness; se.emissive=me.emissive;
            se.diffusePath=me.diffusePath;   se.diffuseTex=me.diffuseTex;
            se.normalPath=me.normalPath;     se.normalTex=me.normalTex;
            se.roughMetPath=me.roughMetPath; se.roughMetTex=me.roughMetTex;
            se.emissivePath=me.emissivePath; se.emissiveTex=me.emissiveTex;
            se.shaderVariant=me.shaderVariant;
            se.shaderPath=me.shaderPath; se.prog=me.prog;
            slib.push_back(se);
        }
        SceneSerializer::SaveMatLib(base+".matlib.json", slib);
    }
    saveOK=true; showSaveMsg=true; saveMsgTime=ImGui::GetTime();
    LOG_SUCCESS(std::string("Saved: ")+scenePath);
}
        ImGui::Dummy(ImVec2(0,3.f));
        ImGui::SetCursorPosX(PAD);
        if(BtnRust("  Load Level##ll",ImVec2(B4W-PAD*2.f,24))){
    SceneSerializer::LoadScene(scenePath,registry,renderer);
    {
        std::string base = std::string(scenePath);
        size_t d = base.find_last_of('.'); if(d!=std::string::npos) base=base.substr(0,d);
        SceneSerializer::LoadEditorCamera(base+".editorcam.json", *camera);
        std::vector<SerializedMatEntry> slib;
        SceneSerializer::LoadMatLib(base+".matlib.json", slib, renderer);
        g_mat.lib.clear();
        for(auto& se : slib){
            MatEntry me;
            me.name=se.name; me.color=se.color;
            me.roughness=se.roughness; me.metalness=se.metalness; me.emissive=se.emissive;
            strncpy(me.diffusePath,  se.diffusePath.c_str(),  511);
            strncpy(me.normalPath,   se.normalPath.c_str(),   511);
            strncpy(me.roughMetPath, se.roughMetPath.c_str(), 511);
            strncpy(me.emissivePath, se.emissivePath.c_str(), 511);
            me.diffuseTex=se.diffuseTex; me.normalTex=se.normalTex;
            me.roughMetTex=se.roughMetTex; me.emissiveTex=se.emissiveTex;
            me.shaderVariant=se.shaderVariant;
            strncpy(me.shaderPath, se.shaderPath.c_str(), 255);
            me.prog=se.prog;
            g_mat.lib.push_back(me);
        }
    }
    selectedEntity=entt::null; hasSelection=false;
    saveOK=true; showSaveMsg=true; saveMsgTime=ImGui::GetTime();
    LOG_SUCCESS(std::string("Loaded: ")+scenePath);
}
        if(showSaveMsg){
            double age=ImGui::GetTime()-saveMsgTime;
            if(age<3.5){
                float al=(age>2.5f)?(float)(1.0-(age-2.5)/1.0):1.f;
                ImGui::SetCursorPosX(PAD);
                ImGui::PushStyleColor(ImGuiCol_Text,saveOK?ImVec4(.32f,.72f,.43f,al):ImVec4(.78f,.23f,.23f,al));
                ImGui::TextUnformatted(saveOK?"  OK":"  Failed"); ImGui::PopStyleColor();
            } else showSaveMsg=false;
        }
    }
    ImGui::End();

    // =========================================================================
    //  OVERLAY PANELS — drawn LAST, highest z-order, both use identical setup
    //
    //  KEY FIX: Animation panel is now owned by scenemanager (same as Mat panel).
    //  We do NOT call AnimationWorkspace::Draw in "docked" mode that lets it
    //  own its own Begin/End — instead we call it in "content" mode where it
    //  only draws its internal widgets into OUR window. This gives us full
    //  control over z-ordering, position, size, and the close button.
    //
    //  If AnimationWorkspace::Draw does not support a "content-only" mode,
    //  use the fallback below which wraps it in a child window.
    // =========================================================================

    // ── Animation Panel ───────────────────────────────────────────────────────
    // Uses IDENTICAL window setup to the Material panel below:
    //   • We own Begin/End (not AnimationWorkspace) — this controls z-order.
    //   • NoBringToFrontOnFocus intentionally OMITTED so ImGui promotes this
    //     window to the front when clicked, just like the mat panel.
    //   • AnimationWorkspace::Draw is called with isDocked=true so it renders
    //     its content into our pre-positioned/pre-sized window instead of
    //     opening its own top-level window (which would be z-ordered randomly).
    if(g_showAnimPanel)
    {
        ImGui::SetNextWindowPos(ImVec2(OV_X, ANIM_Y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(OV_W, OV_H_EACH), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, V_BG_PANEL);
        ImGui::PushStyleColor(ImGuiCol_Border,   V_BORDER_MID);
        ImGui::Begin("##animoverlay", nullptr,
            ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
            ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleColor(2);

        // Header — pixel-identical to Material panel header
        float hH_anim = ImGui::GetTextLineHeight()+10.f;
        {
            ImVec2 wp5=ImGui::GetWindowPos(); auto* dl7=ImGui::GetWindowDrawList();
            dl7->AddRectFilled(wp5, ImVec2(wp5.x+OV_W, wp5.y+hH_anim), C_BG_VOID);
            dl7->AddLine(ImVec2(wp5.x,wp5.y+hH_anim),ImVec2(wp5.x+OV_W,wp5.y+hH_anim),C_BORDER_MID,1.f);
            float aw5=ImGui::CalcTextSize("Animation Editor").x+16.f;
            dl7->AddRectFilled(ImVec2(wp5.x,wp5.y+hH_anim-2.f),ImVec2(wp5.x+aw5,wp5.y+hH_anim),C_TEAL);
            ImGui::SetCursorPos(ImVec2(9.f,4.f));
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_0); ImGui::TextUnformatted("Animation Editor"); ImGui::PopStyleColor();
            ImGui::SetCursorPos(ImVec2(OV_W-26.f,4.f));
            ImGui::PushStyleColor(ImGuiCol_Button,       V_ZERO);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,V_RED_DIM);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, V_RED);
            ImGui::PushStyleColor(ImGuiCol_Text,         V_TEXT_2);
            if(ImGui::Button("X##acls",ImVec2(20,18))) g_showAnimPanel=false;
            ImGui::PopStyleColor(4);
        }

        // Content — AnimationWorkspace draws into a child window we own.
        // isDocked=true tells it to use the rect we pass rather than opening
        // its own top-level Begin/End window. If your AnimationWorkspace
        // does NOT have a docked mode, replace the body below with whatever
        // content-only draw call it exposes (e.g. DrawContent, DrawTimeline).
        ImGui::SetCursorPos(ImVec2(0.f, hH_anim));
        {
            // FIX: prime the state BEFORE Draw so it doesn't early-out on first frame
            auto& ast=AnimationWorkspace::State();
            ast.isDocked=true;
            if(!ast.isOpen) ast.isOpen=true; // only force-open if not already managed

            ImGui::BeginChild("##animcontent", ImVec2(OV_W, OV_H_EACH - hH_anim), false,
                              ImGuiWindowFlags_NoScrollbar);
            AnimationWorkspace::Draw(registry, renderer, isPlayMode,
                OV_X, ANIM_Y + hH_anim, OV_W, OV_H_EACH - hH_anim);
            ImGui::EndChild();

            // Only close panel when workspace explicitly sets isOpen=false
            // (e.g. user clicked X inside the workspace content)
            if(!ast.isOpen) g_showAnimPanel=false;
        }
        ImGui::End();
    }

    // ── Material Panel ────────────────────────────────────────────────────────
    if(g_showMatPanel)
    {
        ImGui::SetNextWindowPos(ImVec2(OV_X, MAT_Y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(OV_W, OV_H_EACH), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, V_BG_PANEL);
        ImGui::PushStyleColor(ImGuiCol_Border,   V_BORDER_MID);
        ImGui::Begin("##matoverlay", nullptr,
            ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoTitleBar|
            ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleColor(2);

        float hH2 = ImGui::GetTextLineHeight()+10.f;
        {
            ImVec2 wp4=ImGui::GetWindowPos(); auto* dl6=ImGui::GetWindowDrawList();
            dl6->AddRectFilled(wp4, ImVec2(wp4.x+OV_W, wp4.y+hH2), C_BG_VOID);
            dl6->AddLine(ImVec2(wp4.x,wp4.y+hH2),ImVec2(wp4.x+OV_W,wp4.y+hH2),C_BORDER_MID,1.f);
            float aw4=ImGui::CalcTextSize("Material Editor").x+16.f;
            dl6->AddRectFilled(ImVec2(wp4.x,wp4.y+hH2-2.f),ImVec2(wp4.x+aw4,wp4.y+hH2),C_DTEAL);
            ImGui::SetCursorPos(ImVec2(9.f,4.f));
            ImGui::PushStyleColor(ImGuiCol_Text,V_TEXT_0); ImGui::TextUnformatted("Material Editor"); ImGui::PopStyleColor();
            ImGui::SetCursorPos(ImVec2(OV_W-26.f,4.f));
            ImGui::PushStyleColor(ImGuiCol_Button,       V_ZERO);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,V_RED_DIM);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, V_RED);
            ImGui::PushStyleColor(ImGuiCol_Text,         V_TEXT_2);
            if(ImGui::Button("X##mcls",ImVec2(20,18))) g_showMatPanel=false;
            ImGui::PopStyleColor(4);
        }

        ImGui::SetCursorPos(ImVec2(0.f, hH2));
        ImGui::BeginChild("##matcontent", ImVec2(OV_W, OV_H_EACH-hH2), false, ImGuiWindowFlags_NoScrollbar);
        DrawMatPanel(registry, renderer, selectedEntity, OV_W, OV_H_EACH-hH2);
        ImGui::EndChild();

        ImGui::End();
    }
    // =========================================================================
    //  AUDIO MIXER PANEL — docked like Anim/Mat panels
    // =========================================================================
    if (g_showAudioPanel)
    {
        auto& audio = STUPA::AudioSystem::getInstance();

        ImGui::SetNextWindowPos(ImVec2(OV_X, AUDIO_Y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(OV_W, OV_H_EACH), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, V_BG_PANEL);
        ImGui::PushStyleColor(ImGuiCol_Border,   V_BORDER_MID);
        ImGui::Begin("##audiooverlay", nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleColor(2);

        // ── Header — identical pattern to Anim/Mat panels ─────────────────────
        float hH_a = ImGui::GetTextLineHeight() + 10.f;
        {
            ImVec2 wp_a = ImGui::GetWindowPos();
            auto*  dl_a = ImGui::GetWindowDrawList();
            dl_a->AddRectFilled(wp_a, ImVec2(wp_a.x + OV_W, wp_a.y + hH_a), C_BG_VOID);
            dl_a->AddLine(ImVec2(wp_a.x, wp_a.y + hH_a), ImVec2(wp_a.x + OV_W, wp_a.y + hH_a), C_BORDER_MID, 1.f);
            float aw_a = ImGui::CalcTextSize("Audio Mixer").x + 16.f;
            dl_a->AddRectFilled(ImVec2(wp_a.x, wp_a.y + hH_a - 2.f), ImVec2(wp_a.x + aw_a, wp_a.y + hH_a), C_GREEN);
            ImGui::SetCursorPos(ImVec2(9.f, 4.f));
            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_0);
            ImGui::TextUnformatted("Audio Mixer");
            ImGui::PopStyleColor();
            // active instance badge
            if (audio.isInitialized()) {
                ImGui::SameLine(0, 8);
                int cnt = audio.getActiveInstanceCount();
                char badge[24]; snprintf(badge, 24, "%d active", cnt);
                ImVec2 bp = ImGui::GetCursorScreenPos();
                float bw_ = ImGui::CalcTextSize(badge).x + 8.f;
                dl_a->AddRectFilled(bp, ImVec2(bp.x + bw_, bp.y + ImGui::GetTextLineHeight() + 2.f), C_GREEN_DIM, 2.f);
                ImGui::PushStyleColor(ImGuiCol_Text, V_GREEN);
                ImGui::TextUnformatted(badge);
                ImGui::PopStyleColor();
            }
            ImGui::SetCursorPos(ImVec2(OV_W - 26.f, 4.f));
            ImGui::PushStyleColor(ImGuiCol_Button,        V_ZERO);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, V_RED_DIM);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  V_RED);
            ImGui::PushStyleColor(ImGuiCol_Text,          V_TEXT_2);
            if (ImGui::Button("X##audcls", ImVec2(20, 18))) g_showAudioPanel = false;
            ImGui::PopStyleColor(4);
        }

        // ── Content child ─────────────────────────────────────────────────────
        ImGui::SetCursorPos(ImVec2(0.f, hH_a));
        ImGui::BeginChild("##audcontent", ImVec2(OV_W, OV_H_EACH - hH_a), false,
                          ImGuiWindowFlags_AlwaysVerticalScrollbar);

        if (!audio.isInitialized()) {
            ImGui::Dummy(ImVec2(0, 16.f));
            ImGui::SetCursorPosX((OV_W - ImGui::CalcTextSize("AudioSystem not initialized").x) * .5f);
            ImGui::PushStyleColor(ImGuiCol_Text, V_RED);
            ImGui::TextUnformatted("AudioSystem not initialized");
            ImGui::PopStyleColor();
            ImGui::SetCursorPosX(PAD);
            if (BtnRust("Retry Init##ainit", ImVec2(-1, 22))) audio.init();
            ImGui::EndChild();
            ImGui::End();
            // skip rest of frame for this panel
            goto audio_panel_done;
        }

        // ── Bus Mixer ─────────────────────────────────────────────────────────
        if (Section("  Bus Mixer", true))
        {
            float availW  = OV_W - PAD * 2.f;
            float labelW  = 54.f;
            float muteW   = 26.f;
            float volNumW = 42.f;
            float faderW  = availW - labelW - muteW - volNumW - 8.f;

            static float busVols[4] = {1.f, 1.f, 1.f, 1.f};
            static bool  busMuted[4]= {false,false,false,false};
            static const ImU32 busCols[4] = { C_RUST, C_TEAL, C_GOLD, C_DTEAL };
            static const char* busNames[4] = { "Master", "SFX", "Music", "UI" };

            for (int bi = 0; bi < 4; bi++)
            {
                ImGui::SetCursorPosX(PAD);
                ImGui::PushStyleColor(ImGuiCol_Text, bi == 0 ? V_TEXT_0 : V_TEXT_1);
                ImGui::TextUnformatted(busNames[bi]);
                ImGui::PopStyleColor();
                ImGui::SameLine(PAD + labelW);

                ImVec4 fc = ImGui::ColorConvertU32ToFloat4(busCols[bi]);
                ImGui::PushStyleColor(ImGuiCol_SliderGrab,       fc);
                ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, fc);
                ImGui::PushStyleColor(ImGuiCol_FrameBg,          V_BG_INPUT);
                ImGui::SetNextItemWidth(faderW);
                char fid[16]; snprintf(fid,16,"##bv%d",bi);
                if (ImGui::SliderFloat(fid, &busVols[bi], 0.f, 1.f, ""))
                    if (bi == 0) audio.setMasterVolume(busVols[bi]);
                ImGui::PopStyleColor(3);

                ImGui::SameLine(0, 4);
                ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_2);
                ImGui::Text("%3.0f%%", busVols[bi] * 100.f);
                ImGui::PopStyleColor();
                ImGui::SameLine(0, 4);

                ImVec4 mc2 = busMuted[bi]
                    ? ImVec4(0.784f,0.227f,0.227f,1.f)
                    : ImGui::ColorConvertU32ToFloat4(C_BORDER_MID);
                ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(mc2.x,mc2.y,mc2.z,.12f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(mc2.x,mc2.y,mc2.z,.25f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  mc2);
                ImGui::PushStyleColor(ImGuiCol_Text,          busMuted[bi] ? V_RED : V_TEXT_3);
                char mid2[16]; snprintf(mid2,16,"M##bm%d",bi);
                if (ImGui::Button(mid2, ImVec2(muteW, 18.f))) busMuted[bi] = !busMuted[bi];
                ImGui::PopStyleColor(4);

                if (bi == 0) { HRule(0.1f); }
            }

            ImGui::Dummy(ImVec2(0, 3.f));
            ImGui::SetCursorPosX(PAD);
            float bwg = (OV_W - PAD * 2.f - 6.f) * 0.333f;
            if (BtnRed("Stop All##gasp",    ImVec2(bwg, 20))) audio.stopAll();
            ImGui::SameLine(0, 3);
            if (BtnFlat("Pause All##gapu",  ImVec2(bwg, 20))) audio.stopAll(); // miniaudio: stop == pause for now
            ImGui::SameLine(0, 3);
            if (BtnTeal("Resume All##gare", ImVec2(bwg, 20))) { /* resumeAll via new API */ }
            ImGui::Dummy(ImVec2(0, 3.f));
        }

        // ── Asset Library ─────────────────────────────────────────────────────
        if (Section("  Asset Library", false))
        {
            const auto& assets = audio.getAssets();
            if (assets.empty()) {
                ImGui::SetCursorPosX(PAD + 4.f);
                ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_3);
                ImGui::TextUnformatted("No assets loaded yet.");
                ImGui::PopStyleColor();
            }
            static std::unordered_map<STUPA::AudioHandle, STUPA::AudioHandle> s_prevInst;
            for (auto& [h, asset] : assets)
            {
                ImGui::SetCursorPosX(PAD);
                auto* dla = ImGui::GetWindowDrawList();
                ImVec2 rm = ImGui::GetCursorScreenPos();
                float rowH2 = ImGui::GetTextLineHeight() * 2.f + 8.f;
                dla->AddRectFilled(rm, ImVec2(rm.x + OV_W - PAD*2.f, rm.y + rowH2), C_BG_RAISED, 2.f);
                dla->AddRectFilled(rm, ImVec2(rm.x + 3.f, rm.y + rowH2), C_GREEN);

                std::string fp = asset.filePath;
                size_t sl2 = fp.find_last_of("/\\");
                if (sl2 != std::string::npos) fp = fp.substr(sl2 + 1);
                if (fp.size() > 34) fp = fp.substr(0, 31) + "...";

                ImGui::SetCursorPosX(PAD + 8.f);
                ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_0);
                ImGui::TextUnformatted(fp.c_str());
                ImGui::PopStyleColor();

                float dur2 = audio.getDurationSeconds(h);
                ImGui::SetCursorPosX(PAD + 8.f);
                ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_3);
                if (dur2 > 0.f) ImGui::Text("%.2fs  %uch  %uHz", dur2, asset.channels, asset.sampleRate);
                else            ImGui::TextUnformatted("loading...");
                ImGui::PopStyleColor();

                float btnY = rm.y + (rowH2 - 18.f) * 0.5f;
                float btnX = rm.x + OV_W - PAD*2.f - 82.f;
                ImGui::SetCursorScreenPos(ImVec2(btnX, btnY));

                bool playing2 = (s_prevInst.count(h) && audio.isPlaying(s_prevInst[h]));
                if (playing2) {
                    if (BtnRed(("Stop##ast"+std::to_string(h)).c_str(), ImVec2(38,18)))
                        audio.stop(s_prevInst[h]);
                } else {
                    if (BtnTeal(("Play##asp"+std::to_string(h)).c_str(), ImVec2(38,18))) {
                        STUPA::PlayOptions o2;
                        s_prevInst[h] = audio.playOneShot(h, o2);
                    }
                }
                ImGui::SameLine(0, 3);
                if (BtnFlat(("X##asx"+std::to_string(h)).c_str(), ImVec2(18,18)))
                    audio.unload(h);

                ImGui::SetCursorScreenPos(ImVec2(rm.x, rm.y + rowH2 + 2.f));
                ImGui::Dummy(ImVec2(0, 2.f));
            }
            ImGui::Dummy(ImVec2(0, 3.f));
        }

        //quick load this was pain in ass, not sure if worth it but here we are
        if (Section("  Quick Load & Test", false))
        {
            static char   testSoundPath[512] = "sounds/";
            static float  testVol            = 1.0f;
            static float  testPitch          = 1.0f;
            static bool   testLoop           = false;
            static bool   testRandPitch      = false;
            static bool   testRandVol        = false;
            static STUPA::AudioHandle testHandle = STUPA::INVALID_AUDIO_HANDLE;
            static STUPA::AudioHandle testInst   = STUPA::INVALID_AUDIO_HANDLE;

            BeginProps("##audtest", 0.3f);
            PropLabel("File");
            ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##audpath", testSoundPath, 512);
            ImGui::PopStyleColor();
            PropLabel("Volume");
            ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##atvol", &testVol, 0.f, 1.f, "%.2f");
            ImGui::PopStyleColor();
            PropLabel("Pitch");
            ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##atpitch", &testPitch, 0.1f, 4.f, "%.2f");
            ImGui::PopStyleColor();
            PropLabel("Loop");      ImGui::Checkbox("##audloop",  &testLoop);
            PropLabel("Rnd Pitch"); ImGui::Checkbox("##audrp",    &testRandPitch);
            PropLabel("Rnd Vol");   ImGui::Checkbox("##audrv",    &testRandVol);
            EndProps();

            float bw3 = (OV_W - PAD * 2.f - 6.f) / 3.f;
            ImGui::SetCursorPosX(PAD);
            if (BtnTeal("Load##audload", ImVec2(bw3, 20))) {
                testHandle = audio.load(testSoundPath);
                if (testHandle == STUPA::INVALID_AUDIO_HANDLE)
                    LOG_ERROR("Audio: failed to load " + std::string(testSoundPath));
                else
                    LOG_SUCCESS("Audio: loaded " + std::string(testSoundPath));
            }
            ImGui::SameLine(0, 3);
            bool canPlay = (testHandle != STUPA::INVALID_AUDIO_HANDLE);
            if (!canPlay) ImGui::BeginDisabled();
            if (BtnRust("Play##audplay", ImVec2(bw3, 20))) {
                STUPA::PlayOptions opts;
                opts.volume          = testVol;
                opts.pitch           = testPitch;
                opts.loop            = testLoop;
                opts.randomizePitch  = testRandPitch;
                opts.randomizeVolume = testRandVol;
                testInst = audio.play(testHandle, opts);
            }
            if (!canPlay) ImGui::EndDisabled();
            ImGui::SameLine(0, 3);
            if (BtnRed("Stop##audstop2", ImVec2(bw3, 20))) {
                if (testInst != STUPA::INVALID_AUDIO_HANDLE) audio.stop(testInst);
            }
            ImGui::Dummy(ImVec2(0, 3.f));
        }

        ImGui::EndChild();
        ImGui::End();
        audio_panel_done:;
    }

    PopTheme();
}//handle imgui end

// default spawn functions for menu items and hotkeys — these can be customized or extended as needed yeah dwag i aint gona do that again
void SceneManager::spawnCube()
{
    auto e=registry->create();
    registry->emplace<Transform>(e,Transform{glm::vec3(0),glm::quat(1,0,0,0),glm::vec3(1)});
    registry->emplace<Mesh>(e,Mesh{renderer->cubeVAO,36,false});
    Material cubeMat;
    cubeMat.color=glm::vec3(0.2f,0.6f,1.f); cubeMat.shader=renderer->objProg;
    cubeMat.roughness=0.5f; cubeMat.metalness=0.0f; cubeMat.emissive=0.0f;
    registry->emplace<Material>(e,cubeMat);
    registry->emplace<Collider>(e,Collider{glm::vec3(0),glm::vec3(0.5f),false});
    registry->emplace<Rigidbody>(e,Rigidbody{glm::vec3(0),glm::vec3(0),1.f,true,false});
    static int ci=0; std::string nm=ci==0?"Cube":"Cube."+std::to_string(ci); ci++;
    registry->emplace<Name>(e,Name{nm});
    selectedEntity=e; hasSelection=true; renderer->entities.push_back(e);
    LOG_SUCCESS("Cube created: "+nm);
}
void SceneManager::spawnPlane()
{
    auto e=registry->create();
    registry->emplace<Transform>(e,Transform{glm::vec3(0,-0.5f,0),glm::quat(1,0,0,0),glm::vec3(10,1,10)});
    registry->emplace<Mesh>(e,Mesh{renderer->planeVAO,6,false});
    Material planeMat;
    planeMat.color=glm::vec3(0.4f,0.4f,0.4f); planeMat.shader=renderer->objProg;
    planeMat.roughness=0.5f; planeMat.metalness=0.0f; planeMat.emissive=0.0f;
    registry->emplace<Material>(e,planeMat);
    registry->emplace<Collider>(e,Collider{glm::vec3(0),glm::vec3(5,0.5f,5)});
    registry->emplace<Rigidbody>(e,Rigidbody{glm::vec3(0),glm::vec3(0),0.f,false,true});
    static int pi=0; std::string nm=pi==0?"Plane":"Plane."+std::to_string(pi); pi++;
    registry->emplace<Name>(e,Name{nm}); selectedEntity=e; hasSelection=true;
    renderer->entities.push_back(e); LOG_SUCCESS("Plane created: "+nm);
}
void SceneManager::spawnCamera()
{
    auto e=registry->create();
    registry->emplace<Transform>(e,Transform{glm::vec3(0,1,5),glm::quat(1,0,0,0),glm::vec3(1)});
    registry->emplace<CameraComponent>(e,CameraComponent{45.f,0.1f,1000.f,true});
    static int ci=0; std::string nm=ci==0?"Camera":"Camera."+std::to_string(ci); ci++;
    registry->emplace<Name>(e,Name{nm}); selectedEntity=e; hasSelection=true;
    renderer->entities.push_back(e); LOG_SUCCESS("Camera created: "+nm);
}
void SceneManager::spawnPointLight()
{
    auto e=registry->create();
    registry->emplace<Transform>(e,Transform{camera->pos+glm::vec3(0,2,0),glm::quat(1,0,0,0),glm::vec3(1)});
    LightComponent lc; lc.type=LightType::POINT; lc.color=glm::vec3(1.f,0.85f,0.6f);
    lc.intensity=3.f; lc.range=15.f; lc.castShadow=true;
    registry->emplace<LightComponent>(e,lc);
    static int li=0; std::string nm=li==0?"PointLight":"PointLight."+std::to_string(li); li++;
    registry->emplace<Name>(e,Name{nm}); selectedEntity=e; hasSelection=true;
    renderer->entities.push_back(e); LOG_SUCCESS("Point Light: "+nm);
}
void SceneManager::spawnSpotLight()
{
    auto e=registry->create();
    registry->emplace<Transform>(e,Transform{camera->pos+glm::vec3(0,3,0),glm::quat(1,0,0,0),glm::vec3(1)});
    LightComponent lc; lc.type=LightType::SPOT; lc.color=glm::vec3(1.f,0.7f,0.3f);
    lc.intensity=5.f; lc.range=20.f; lc.castShadow=true;
    lc.innerCutoff=glm::cos(glm::radians(12.5f)); lc.outerCutoff=glm::cos(glm::radians(25.f));
    registry->emplace<LightComponent>(e,lc);
    static int li=0; std::string nm=li==0?"SpotLight":"SpotLight."+std::to_string(li); li++;
    registry->emplace<Name>(e,Name{nm}); selectedEntity=e; hasSelection=true;
    renderer->entities.push_back(e); LOG_SUCCESS("Spot Light: "+nm);
}
void SceneManager::spawnDirLight()
{
    auto e=registry->create();
    // ── FIX: rotation now -45° X so light points downward into the scene ─────
    // Previously used identity quaternion which made the light point sideways,
    // causing the black blob shadow (light-space ortho matrix was near-planar).
    glm::quat dirRot = glm::quat(glm::vec3(glm::radians(-45.f), 0.f, 0.f));
    registry->emplace<Transform>(e,Transform{glm::vec3(0,10,0), dirRot, glm::vec3(1)});
    LightComponent lc; lc.type=LightType::DIRECTIONAL; lc.color=glm::vec3(1.f,0.95f,0.8f);
    lc.intensity=1.2f; lc.range=100.f; lc.castShadow=true;
    registry->emplace<LightComponent>(e,lc);
    static int li=0; std::string nm=li==0?"DirLight":"DirLight."+std::to_string(li); li++;
    registry->emplace<Name>(e,Name{nm}); selectedEntity=e; hasSelection=true;
    renderer->entities.push_back(e); LOG_SUCCESS("Dir Light: "+nm);
}