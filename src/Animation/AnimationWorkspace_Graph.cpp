

#include "AnimationWorkspace.h"
#include <glm/glm.hpp>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <string>

extern entt::registry* s_registry;

ImVec2 AnimationWorkspace::CanvasToScreen(float cx,float cy,float ox,float oy,float zoom){
    return ImVec2(ox+cx*zoom, oy+cy*zoom);
}
ImVec2 AnimationWorkspace::ScreenToCanvas(float sx,float sy,float ox,float oy,float zoom){
    float z = zoom < 0.001f ? 0.001f : zoom;
    return ImVec2((sx-ox)/z, (sy-oy)/z);
}

void AnimationWorkspace::DrawTransitionArrow(
    float x0,float y0,float x1,float y1,bool selected,bool isCurrent,ImU32 col)
{
    auto* dl = ImGui::GetForegroundDrawList();
    float dx=x1-x0, dy=y1-y0;
    float len=sqrtf(dx*dx+dy*dy);
    if (len < 0.01f) return;
    dx/=len; dy/=len;
    float mx=(x0+x1)*0.5f, my=(y0+y1)*0.5f;
    ImU32 c = isCurrent ? IM_COL32(56,188,80,255) : (selected ? kAccent : col);
    float thick = selected ? 2.5f : 1.5f;
    dl->AddLine(ImVec2(x0,y0),ImVec2(x1,y1),c,thick);
    float aw=8.f,ah=5.f;
    ImVec2 arrow[3]={
        ImVec2(mx+dx*aw,my+dy*aw),
        ImVec2(mx-dy*ah,my+dx*ah),
        ImVec2(mx+dy*ah,my-dx*ah),
    };
    dl->AddTriangleFilled(arrow[0],arrow[1],arrow[2],c);
}

void AnimationWorkspace::DrawStateNode(
    AnimLayer* layer, int stateIdx,
    float originX, float originY, float zoom)
{
    if (!layer || stateIdx<0 || stateIdx>=(int)layer->states.size()) return;
    AnimState& st2 = layer->states[stateIdx];
    auto& st = s_state;
    auto* dl = ImGui::GetWindowDrawList();

    float w2 = st2.nodeW * zoom;
    float h2 = st2.nodeH * zoom;
    ImVec2 sPos = CanvasToScreen(st2.nodeX,st2.nodeY,originX,originY,zoom);
    ImVec2 ePos = ImVec2(sPos.x+w2, sPos.y+h2);

    bool isCurrent = (layer->currentState == stateIdx);
    bool isSelected= (st.selectedState   == stateIdx);

    ImU32 bgCol   = IM_COL32(20,20,24,255);
    ImU32 bordCol = st2.nodeColor;
    if (isCurrent)  { bgCol=IM_COL32(8,36,8,255); bordCol=kGreen; }
    if (isSelected) { bgCol=IM_COL32(30,30,36,255); }

    dl->AddRectFilled(sPos,ePos,bgCol,5.f*zoom);
    dl->AddRect(sPos,ePos,bordCol,5.f*zoom,0,isSelected?2.f:1.f);

    ImVec2 hEnd = ImVec2(ePos.x, sPos.y+16.f*zoom);
    dl->AddRectFilled(sPos,hEnd,bordCol,5.f*zoom);
    dl->AddRectFilled(ImVec2(sPos.x,hEnd.y-5.f*zoom),hEnd,bordCol);

    float fontSize = 13.f*zoom;
    if (fontSize > 6.f)
        dl->AddText(nullptr,std::max(8.f,fontSize),
            ImVec2(sPos.x+6.f*zoom,sPos.y+2.f*zoom),
            IM_COL32(255,255,255,255),st2.name.c_str());

    if (!st2.isEntry && !st2.isAny && !st2.isExit && st2.clipIndex>=0) {
        ImGui::SetCursorScreenPos(ImVec2(sPos.x+4.f*zoom, sPos.y+18.f*zoom));
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.46f,0.46f,0.49f,1.f));
        char cib[32]; snprintf(cib,32,"clip #%d",st2.clipIndex);
        ImGui::TextUnformatted(cib);
        ImGui::PopStyleColor();
    }
    if (st2.type==StateType::BlendTree)
        dl->AddText(ImVec2(ePos.x-14.f*zoom,sPos.y+2.f*zoom),IM_COL32(148,88,218,255),"B");

    ImGui::SetCursorScreenPos(sPos);
    ImGui::InvisibleButton(("##ns"+std::to_string(stateIdx)).c_str(),ImVec2(w2,h2));
    if (ImGui::IsItemClicked()) {
        st.selectedState      = stateIdx;
        st.selectedTransition = -1; // clear transition selection when state selected
    }
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
        st.selectedState=stateIdx;
        ImGui::OpenPopup(("##nsctx"+std::to_string(stateIdx)).c_str());
    }
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
        st2.nodeX += ImGui::GetIO().MouseDelta.x/zoom;
        st2.nodeY += ImGui::GetIO().MouseDelta.y/zoom;
    }

    // Right-edge connection port
    ImVec2 portR = ImVec2(ePos.x, sPos.y+h2*0.5f);
    dl->AddCircleFilled(portR,5.f*zoom,isCurrent?kGreen:IM_COL32(66,66,74,255));
    dl->AddCircle(portR,5.f*zoom,IM_COL32(90,90,100,255),0,1.f);
    if (ImGui::IsMouseHoveringRect(ImVec2(portR.x-6,portR.y-6),ImVec2(portR.x+6,portR.y+6))) {
        dl->AddCircleFilled(portR,5.f*zoom,kAccent);
        if (ImGui::IsMouseClicked(0)) {
            st.isConnecting   = true;
            st.connectingFrom = stateIdx;
        }
    }

    // Context popup
    if (ImGui::BeginPopup(("##nsctx"+std::to_string(stateIdx)).c_str())) {
        ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(st2.nodeColor));
        ImGui::TextUnformatted(st2.name.c_str());
        ImGui::PopStyleColor(); ImGui::Separator();
        if (ImGui::MenuItem("Make Default State") && layer) layer->currentState=stateIdx;
        if (ImGui::MenuItem("Set as Blend Tree"))  st2.type=StateType::BlendTree;
        if (ImGui::MenuItem("Set as Normal"))       st2.type=StateType::Normal;
        ImGui::Separator();
        if (!st2.isEntry && !st2.isAny && !st2.isExit) {
            ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.85f,0.22f,0.22f,1.f));
            if (ImGui::MenuItem("Delete State") && layer) {
                layer->states.erase(layer->states.begin()+stateIdx);
                if (st.selectedState==stateIdx) st.selectedState=-1;
                layer->transitions.erase(
                    std::remove_if(layer->transitions.begin(),layer->transitions.end(),
                        [stateIdx](const AnimTransition& t){
                            return t.fromState==stateIdx||t.toState==stateIdx;}),
                    layer->transitions.end());
                ImGui::PopStyleColor(); ImGui::EndPopup(); return;
            }
            ImGui::PopStyleColor();
        }
        ImGui::EndPopup();
    }
}

//graoh editor for the animator controller
void AnimationWorkspace::DrawGraphEditor(
    AnimatorController* ctrl,
    float x, float y, float w, float h)
{
    if (!ctrl) {
        ImGui::SetCursorPos(ImVec2(x+w*0.5f-130.f, y+h*0.5f-8.f));
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.24f,0.24f,0.27f,1.f));
        ImGui::TextUnformatted("No AnimatorController — press '+ Controller' in the toolbar");
        ImGui::PopStyleColor();
        return;
    }

    auto& st = s_state;
    auto* dl = ImGui::GetWindowDrawList();
    ImVec2 wPos = ImGui::GetWindowPos();

    if (st.selectedLayer<0 || st.selectedLayer>=(int)ctrl->layers.size())
        st.selectedLayer=0;
    AnimLayer* layer = &ctrl->layers[st.selectedLayer];

    const float INSP_W = 220.0f;
    float canvasW = w - INSP_W;

    // Inspector background
    ImVec2 iMin = ImVec2(wPos.x+x+canvasW, wPos.y+y);
    ImVec2 iMax = ImVec2(wPos.x+x+w,       wPos.y+y+h);
    dl->AddRectFilled(iMin,iMax,IM_COL32(10,10,12,255));
    dl->AddLine(iMin,ImVec2(iMin.x,iMax.y),IM_COL32(48,48,54,255),1.f);

    // Inspector content — state properties or transition properties
    float inspX   = x + canvasW + 6.f;
    float inspStartY = y + 6.f; // track where the inspector content starts

    if (st.selectedState>=0 && st.selectedState<(int)layer->states.size()) {
        AnimState& ns = layer->states[st.selectedState];
        float curY = inspStartY;

        ImGui::SetCursorPos(ImVec2(inspX, curY));
        TextAccent("INSPECTOR",kTeal);
        curY += 18.f;

        // Name
        static char snb[128]="";
        static int lastSS=-1;
        if (lastSS!=st.selectedState) { strncpy(snb,ns.name.c_str(),127); lastSS=st.selectedState; }
        ImGui::SetCursorPos(ImVec2(inspX, curY));
        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(INSP_W-12.f);
        if (ImGui::InputText("##snm",snb,128,ImGuiInputTextFlags_EnterReturnsTrue))
            ns.name=std::string(snb);
        ImGui::PopStyleColor();
        curY += 22.f;

        // Clip selector
        ImGui::SetCursorPos(ImVec2(inspX, curY));
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.46f,0.46f,0.49f,1.f));
        ImGui::TextUnformatted("Clip");
        ImGui::PopStyleColor();
        ImGui::SameLine(0,8);
        Animator* anim = ResolveAnimator(s_registry);
        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(INSP_W-50.f);
        std::string clipLabel = (anim && ns.clipIndex>=0 && ns.clipIndex<(int)anim->animations.size())
            ? anim->animations[ns.clipIndex].name : "None";
        if (anim && ImGui::BeginCombo("##scc",clipLabel.c_str(),ImGuiComboFlags_HeightSmall)) {
            for (int i=0;i<(int)anim->animations.size();i++) {
                bool sel2=(ns.clipIndex==i);
                if (ImGui::Selectable(anim->animations[i].name.c_str(),sel2)) ns.clipIndex=i;
            }
            ImGui::EndCombo();
        }
        ImGui::PopStyleColor();
        curY += 24.f;

        // Speed + Loop
        ImGui::SetCursorPos(ImVec2(inspX, curY));
        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(80.f);
        ImGui::DragFloat("##sspd",&ns.speed,0.05f,0.f,5.f,"spd %.2f");
        ImGui::SameLine(0,6);
        ImGui::Checkbox("Loop##sl",&ns.loop);
        ImGui::PopStyleColor();
        curY += 24.f;

        // Colour picker
        ImGui::SetCursorPos(ImVec2(inspX, curY));
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.46f,0.46f,0.49f,1.f));
        ImGui::TextUnformatted("Color"); ImGui::PopStyleColor();
        ImGui::SameLine(0,8);
        ImVec4 nc=ImGui::ColorConvertU32ToFloat4(ns.nodeColor);
        if (ImGui::ColorEdit3("##snc",&nc.x,ImGuiColorEditFlags_NoInputs|ImGuiColorEditFlags_NoLabel))
            ns.nodeColor=ImGui::ColorConvertFloat4ToU32(nc);
        curY += 24.f;

        // Blend tree section
        if (ns.type==StateType::BlendTree) {
            ImGui::SetCursorPos(ImVec2(inspX, curY));
            TextAccent("Blend Tree",kPurple);
            curY += 16.f;
            ImGui::SetCursorPos(ImVec2(inspX, curY));
            ImGui::Checkbox("2D##bt2d",&ns.is2DBlend);
            ImGui::SameLine(0,6);
            ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
            ImGui::SetNextItemWidth(INSP_W-60.f);
            ImGui::InputText("Param X##btpx",ns.blendParamX.data(),64);
            if (ns.is2DBlend) {
                ImGui::SetNextItemWidth(INSP_W-60.f);
                ImGui::InputText("Param Y##btpy",ns.blendParamY.data(),64);
                curY += 22.f;
            }
            ImGui::PopStyleColor();
            curY += 22.f;

            ImGui::SetCursorPos(ImVec2(inspX, curY));
            TextAccent("Entries",kTeal);
            curY += 16.f;
            for (int bi=0;bi<(int)ns.blendEntries.size();bi++) {
                auto& be=ns.blendEntries[bi];
                ImGui::SetCursorPos(ImVec2(inspX, curY));
                ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
                ImGui::SetNextItemWidth(36.f);
                ImGui::DragFloat(("##bet"+std::to_string(bi)).c_str(),&be.threshold,0.01f,0,0,"%.2f");
                ImGui::SameLine(0,4);
                std::string bclip=(anim&&be.clipIndex>=0&&be.clipIndex<(int)anim->animations.size())
                    ?anim->animations[be.clipIndex].name:"None";
                ImGui::SetNextItemWidth(INSP_W-90.f);
                if (anim&&ImGui::BeginCombo(("##bec"+std::to_string(bi)).c_str(),bclip.c_str(),ImGuiComboFlags_HeightSmall)){
                    for (int ci=0;ci<(int)anim->animations.size();ci++){
                        bool s2=(be.clipIndex==ci);
                        if (ImGui::Selectable(anim->animations[ci].name.c_str(),s2)) be.clipIndex=ci;
                    }
                    ImGui::EndCombo();
                }
                ImGui::PopStyleColor();
                ImGui::SameLine(0,2);
                if (BtnSmall(("-##ber"+std::to_string(bi)).c_str(),kRed,ImVec2(14,14)))
                    { ns.blendEntries.erase(ns.blendEntries.begin()+bi); break; }
                curY += 22.f;
            }
            ImGui::SetCursorPos(ImVec2(inspX, curY));
            if (BtnSmall("+Entry##bea",kTeal,ImVec2(INSP_W-12.f,16.f)))
                ns.blendEntries.push_back({});
        }

    } else if (st.selectedTransition>=0 && st.selectedTransition<(int)layer->transitions.size()) {
       //pass inspX and inspStartY so the inspector draws in the right place
        ImGui::SetCursorPos(ImVec2(inspX, inspStartY));
        TextAccent("INSPECTOR",kTeal);
        ImGui::SetCursorPos(ImVec2(inspX, inspStartY+18.f));
        DrawTransitionInspector(ctrl, layer, INSP_W, h, inspX, inspStartY+18.f);
    } else {
        ImGui::SetCursorPos(ImVec2(inspX, y+h*0.5f-8.f));
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.24f,0.24f,0.27f,1.f));
        ImGui::TextUnformatted("Select a state or transition");
        ImGui::PopStyleColor();
    }

    // canvas
    ImGui::SetCursorPos(ImVec2(x,y));
    ImGui::BeginChild("##graphcanvas",ImVec2(canvasW,h),false,
        ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);

    auto* cdl  = ImGui::GetWindowDrawList();
    ImVec2 cPos = ImGui::GetWindowPos();
    float originX = cPos.x + st.canvasScrollX;
    float originY = cPos.y + st.canvasScrollY;
    float zoom    = st.canvasZoom;

    // Canvas bg + grid
    cdl->AddRectFilled(cPos,ImVec2(cPos.x+canvasW,cPos.y+h),IM_COL32(10,10,11,255));
    float gridSize=40.f*zoom;
    float offX=fmodf(st.canvasScrollX,gridSize), offY=fmodf(st.canvasScrollY,gridSize);
    for (float gx=cPos.x+offX; gx<cPos.x+canvasW; gx+=gridSize)
        cdl->AddLine(ImVec2(gx,cPos.y),ImVec2(gx,cPos.y+h),IM_COL32(20,20,22,255),1.f);
    for (float gy=cPos.y+offY; gy<cPos.y+h; gy+=gridSize)
        cdl->AddLine(ImVec2(cPos.x,gy),ImVec2(cPos.x+canvasW,gy),IM_COL32(20,20,22,255),1.f);

    // Transitions
    for (int ti=0;ti<(int)layer->transitions.size();ti++) {
        auto& tr2=layer->transitions[ti];
        if (tr2.fromState<0||tr2.fromState>=(int)layer->states.size()) continue;
        if (tr2.toState<0||tr2.toState>=(int)layer->states.size()) continue;
        auto& from=layer->states[tr2.fromState]; auto& to=layer->states[tr2.toState];
        ImVec2 fPos=CanvasToScreen(from.nodeX+from.nodeW,from.nodeY+from.nodeH*0.5f,originX,originY,zoom);
        ImVec2 tPos=CanvasToScreen(to.nodeX,to.nodeY+to.nodeH*0.5f,originX,originY,zoom);
        bool isCur=(layer->currentState==tr2.fromState&&layer->nextState==tr2.toState);
        bool isSel=(st.selectedTransition==ti);
        DrawTransitionArrow(fPos.x,fPos.y,tPos.x,tPos.y,isSel,isCur,IM_COL32(66,66,74,255));
        ImVec2 mid((fPos.x+tPos.x)*0.5f,(fPos.y+tPos.y)*0.5f);
        if (ImGui::IsMouseHoveringRect(ImVec2(mid.x-8,mid.y-8),ImVec2(mid.x+8,mid.y+8))
            && ImGui::IsMouseClicked(0)) {
            st.selectedTransition = ti;
            st.selectedState      = -1; // clear state selection
        }
    }

    // State nodes
    for (int i=0;i<(int)layer->states.size();i++)
        DrawStateNode(layer,i,originX,originY,zoom);

    // Connection drag visual
    if (st.isConnecting && st.connectingFrom>=0 && st.connectingFrom<(int)layer->states.size()) {
        auto& from=layer->states[st.connectingFrom];
        ImVec2 fPos=CanvasToScreen(from.nodeX+from.nodeW,from.nodeY+from.nodeH*0.5f,originX,originY,zoom);
        cdl->AddLine(fPos,ImGui::GetMousePos(),kAccent,2.f);
    }

    // + State button
    ImGui::SetCursorPos(ImVec2(canvasW-80.f, h-28.f));
    if (BtnSmall("+State##nst",kPurple,ImVec2(74.f,22.f)))
        st.showNewStateModal=true;

    // Canvas pan/zoom — guard RMB against popups and active items
    bool canPan = ImGui::IsWindowHovered()
               && !ImGui::IsAnyItemActive()
               && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);

    if (canPan) {
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Middle)) {
            st.canvasScrollX += ImGui::GetIO().MouseDelta.x;
            st.canvasScrollY += ImGui::GetIO().MouseDelta.y;
        }
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Right) && !st.isConnecting) {
            st.canvasScrollX += ImGui::GetIO().MouseDelta.x;
            st.canvasScrollY += ImGui::GetIO().MouseDelta.y;
        }
        float wheel=ImGui::GetIO().MouseWheel;
        if (ImGui::GetIO().KeyCtrl && fabsf(wheel)>0.01f) {
            float newZoom=glm::clamp(st.canvasZoom+wheel*0.1f,0.2f,3.f);
            ImVec2 mp=ImGui::GetMousePos();
            st.canvasScrollX=mp.x-(mp.x-st.canvasScrollX)*(newZoom/st.canvasZoom);
            st.canvasScrollY=mp.y-(mp.y-st.canvasScrollY)*(newZoom/st.canvasZoom);
            st.canvasZoom=newZoom;
        }
    }

    ImGui::EndChild(); // ##graphcanvas

    // Complete connection AFTER EndChild so mouse release outside child is caught
    if (st.isConnecting && !ImGui::IsMouseDown(0)) {
        for (int ti=0;ti<(int)layer->states.size();ti++) {
            if (ti==st.connectingFrom) continue;
            auto& ts=layer->states[ti];
            ImVec2 tsMin=CanvasToScreen(ts.nodeX,ts.nodeY,originX,originY,zoom);
            ImVec2 tsMax=CanvasToScreen(ts.nodeX+ts.nodeW,ts.nodeY+ts.nodeH,originX,originY,zoom);
            if (ImGui::IsMouseHoveringRect(tsMin,tsMax)) {
                AnimTransition ntr;
                ntr.fromState=st.connectingFrom;
                ntr.toState=ti;
                ntr.duration=0.25f;
                layer->transitions.push_back(ntr);
                LOG_SUCCESS("Transition: "+
                    layer->states[st.connectingFrom].name+" → "+ts.name);
                break;
            }
        }
        st.isConnecting=false;
        st.connectingFrom=-1;
    }
}
//transition inspector
void AnimationWorkspace::DrawTransitionInspector(
    AnimatorController* ctrl, AnimLayer* layer,
    float panelW, float h,
    float startX, float startY)   // <-- new params: where to start drawing
{
    if (!ctrl || !layer) return;
    auto& st = s_state;
    if (st.selectedTransition<0 || st.selectedTransition>=(int)layer->transitions.size()) return;

    AnimTransition& tr = layer->transitions[st.selectedTransition];
    float iW = panelW - 12.f;
    float curY = startY;

    ImGui::SetCursorPos(ImVec2(startX, curY));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
    ImGui::SetNextItemWidth(iW);
    ImGui::DragFloat("Blend##tbd",&tr.duration,0.01f,0.f,5.f,"%.3fs");
    curY += 22.f;

    ImGui::SetCursorPos(ImVec2(startX, curY));
    ImGui::Checkbox("Has Exit Time##tet",&tr.hasExitTime);
    if (tr.hasExitTime) {
        ImGui::SameLine(0,6);
        ImGui::SetNextItemWidth(60.f);
        ImGui::DragFloat("##tet2",&tr.exitTime,0.01f,0.f,1.f,"%.2f");
    }
    ImGui::PopStyleColor();
    curY += 22.f;

    ImGui::SetCursorPos(ImVec2(startX, curY));
    TextAccent("Conditions",kCyan);
    curY += 16.f;

    for (int ci=0;ci<(int)tr.conditions.size();ci++) {
        auto& cond=tr.conditions[ci];
        ImGui::SetCursorPos(ImVec2(startX, curY));
        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(iW*0.35f);
        static const char* modeNames[]={"Greater","Less","Equals","NotEqual","True","False"};
        static char paramBuf[64]="";
        static int lastCI=-1;
        if (lastCI!=ci) { strncpy(paramBuf,cond.paramName.c_str(),63); lastCI=ci; }
        if (ImGui::InputText(("##cpn"+std::to_string(ci)).c_str(),paramBuf,64))
            cond.paramName=paramBuf;
        ImGui::SameLine(0,4);
        ImGui::SetNextItemWidth(iW*0.30f);
        int modeIdx=(int)cond.mode;
        if (ImGui::Combo(("##cmd"+std::to_string(ci)).c_str(),&modeIdx,modeNames,6))
            cond.mode=(ConditionMode)modeIdx;
        ImGui::SameLine(0,4);
        ImGui::SetNextItemWidth(iW*0.20f);
        ImGui::DragFloat(("##ctv"+std::to_string(ci)).c_str(),&cond.threshold,0.1f,0,0,"%.2f");
        ImGui::PopStyleColor();
        ImGui::SameLine(0,2);
        if (BtnSmall(("-##crd"+std::to_string(ci)).c_str(),kRed,ImVec2(14,14)))
            { tr.conditions.erase(tr.conditions.begin()+ci); break; }
        curY += 22.f;
    }

    ImGui::SetCursorPos(ImVec2(startX, curY));
    if (BtnSmall("+Condition##ca",kCyan,ImVec2(iW,16.f))) {
        TransitionCondition nc;
        if (!ctrl->parameters.empty()) nc.paramName=ctrl->parameters[0].name;
        tr.conditions.push_back(nc);
    }
    curY += 22.f;

    ImGui::SetCursorPos(ImVec2(startX, curY));
    ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.85f,0.22f,0.22f,1.f));
    if (ImGui::Button("Delete Transition##dtrans",ImVec2(iW,18.f))) {
        layer->transitions.erase(layer->transitions.begin()+st.selectedTransition);
        st.selectedTransition=-1;
    }
    ImGui::PopStyleColor();
}
//editor for the parameters of the animator controller
void AnimationWorkspace::DrawParameterEditor(AnimatorController* ctrl, float w, float h) {
    if (!ctrl) {
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.24f,0.24f,0.27f,1.f));
        ImGui::TextUnformatted("No AnimatorController attached.");
        ImGui::PopStyleColor();
        return;
    }
    auto& st = s_state;
    auto* dl = ImGui::GetWindowDrawList();
    ImVec2 wPos = ImGui::GetWindowPos();

    const float LIB_W = 210.f;
    float pX = LIB_W + 8.f;
    float pY = 74.f;

    dl->AddRectFilled(ImVec2(wPos.x+LIB_W,wPos.y+pY-4.f),
                      ImVec2(wPos.x+LIB_W+w,wPos.y+pY+28.f),
                      IM_COL32(8,8,10,255));
    dl->AddLine(ImVec2(wPos.x+LIB_W,wPos.y+pY+28.f),
                ImVec2(wPos.x+LIB_W+w,wPos.y+pY+28.f),
                IM_COL32(48,48,54,255),1.f);

    ImGui::SetCursorPos(ImVec2(pX, pY));
    TextAccent("PARAMETERS",kCyan);

    ImGui::SetCursorPos(ImVec2(pX, pY+22.f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
    ImGui::SetNextItemWidth(140.f);
    ImGui::InputText("##npname",st.newParamName,64);
    ImGui::PopStyleColor();
    ImGui::SameLine(0,4);
    static const char* ptNames[]={"Float","Int","Bool","Trigger"};
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
    ImGui::SetNextItemWidth(70.f);
    ImGui::Combo("##npt",&st.newParamType,ptNames,4);
    ImGui::PopStyleColor();
    ImGui::SameLine(0,4);
    if (BtnSmall("+##addp",kCyan,ImVec2(20.f,18.f))) {
        if (strlen(st.newParamName)>0) {
            AnimParam p; p.name=st.newParamName; p.type=(AnimParamType)st.newParamType;
            ctrl->parameters.push_back(p);
        }
    }

    ImGui::SetCursorPos(ImVec2(LIB_W, pY+42.f));
    ImGui::BeginChild("##paramlist",ImVec2(w,h-(pY+42.f)),false,ImGuiWindowFlags_NoScrollbar);
    for (int pi=0;pi<(int)ctrl->parameters.size();pi++) {
        auto& p=ctrl->parameters[pi];
        const float rH=24.f;
        ImVec2 rMin=ImGui::GetCursorScreenPos();
        ImVec2 rMax=ImVec2(rMin.x+w,rMin.y+rH);
        if (ImGui::IsMouseHoveringRect(rMin,rMax))
            ImGui::GetWindowDrawList()->AddRectFilled(rMin,rMax,IM_COL32(255,255,255,5));
        ImGui::GetWindowDrawList()->AddLine(ImVec2(rMin.x,rMax.y-1),ImVec2(rMax.x,rMax.y-1),IM_COL32(24,24,27,255),1.f);

        ImU32 tbcols[]={kAccent,kCyan,kGreen,IM_COL32(218,56,56,255)};
        ImVec2 bp=ImGui::GetCursorScreenPos();
        const char* typeName=ptNames[(int)p.type];
        float bw2=ImGui::CalcTextSize(typeName).x+8.f;
        ImU32 tc=tbcols[(int)p.type];
        ImGui::GetWindowDrawList()->AddRectFilled(bp,ImVec2(bp.x+bw2,bp.y+rH-4.f),
            IM_COL32(tc&0xFF,(tc>>8)&0xFF,(tc>>16)&0xFF,30),2.f);
        ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(tc));
        ImGui::TextUnformatted(typeName); ImGui::PopStyleColor();
        ImGui::SameLine(0,8);
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.8f,0.8f,0.82f,1.f));
        ImGui::TextUnformatted(p.name.c_str()); ImGui::PopStyleColor();
        ImGui::SameLine(0,12);

        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        switch(p.type){
        case AnimParamType::Float:
            ImGui::SetNextItemWidth(80.f);
            ImGui::DragFloat(("##pv"+std::to_string(pi)).c_str(),&p.fVal,0.01f,0,0,"%.3f"); break;
        case AnimParamType::Int:
            ImGui::SetNextItemWidth(60.f);
            ImGui::DragInt(("##pv"+std::to_string(pi)).c_str(),&p.iVal); break;
        case AnimParamType::Bool:
            ImGui::Checkbox(("##pv"+std::to_string(pi)).c_str(),&p.bVal); break;
        case AnimParamType::Trigger:
            if (ImGui::Button(("Fire##pt"+std::to_string(pi)).c_str(),ImVec2(36,16))) p.triggered=true;
            ImGui::SameLine(0,4);
            ImGui::PushStyleColor(ImGuiCol_Text,p.triggered?ImVec4(0.22f,0.74f,0.31f,1.f):ImVec4(0.24f,0.24f,0.27f,1.f));
            ImGui::TextUnformatted(p.triggered?"●":"○"); ImGui::PopStyleColor(); break;
        }
        ImGui::PopStyleColor();
        ImGui::SameLine(0,6);
        if (BtnSmall(("×##pd"+std::to_string(pi)).c_str(),kRed,ImVec2(14,14)))
            { ctrl->parameters.erase(ctrl->parameters.begin()+pi); break; }
    }
    ImGui::EndChild();
}
//editor for the layers of the animator controller
void AnimationWorkspace::DrawLayerEditor(AnimatorController* ctrl, float w, float h) {
    if (!ctrl) return;
    auto& st = s_state;

    const float LIB_W = 210.f;
    float pX = LIB_W + 8.f;
    float pY = 74.f;

    ImGui::SetCursorPos(ImVec2(pX, pY));
    TextAccent("LAYERS",kTeal);
    ImGui::SameLine(0,12);
    if (BtnSmall("+Layer##nl",kTeal,ImVec2(60.f,18.f))) {
        AnimLayer nl; nl.name=st.newLayerName;
        nl.states=AnimatorController::CreateDefault().layers[0].states;
        ctrl->layers.push_back(nl);
    }
    ImGui::SameLine(0,4);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
    ImGui::SetNextItemWidth(120.f);
    ImGui::InputText("##nlname",st.newLayerName,64);
    ImGui::PopStyleColor();

    ImGui::SetCursorPos(ImVec2(LIB_W, pY+24.f));
    ImGui::BeginChild("##layerlist",ImVec2(w,h-(pY+24.f)),false,ImGuiWindowFlags_NoScrollbar);
    for (int li=0;li<(int)ctrl->layers.size();li++) {
        auto& lay=ctrl->layers[li];
        bool sel=(st.selectedLayer==li);
        const float rH=54.f;
        ImVec2 rMin=ImGui::GetCursorScreenPos();
        ImVec2 rMax=ImVec2(rMin.x+w,rMin.y+rH);
        auto* ld=ImGui::GetWindowDrawList();
        if (sel) ld->AddRectFilled(rMin,rMax,IM_COL32(32,180,160,18));
        else if (ImGui::IsMouseHoveringRect(rMin,rMax)) ld->AddRectFilled(rMin,rMax,IM_COL32(255,255,255,5));
        ld->AddRectFilled(rMin,ImVec2(rMin.x+3.f,rMax.y),sel?kTeal:IM_COL32(48,48,54,255));
        ld->AddLine(ImVec2(rMin.x,rMax.y-1),ImVec2(rMax.x,rMax.y-1),IM_COL32(24,24,27,255),1.f);

        ImGui::SetCursorPosX(14.f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY()+6.f);
        ImGui::PushStyleColor(ImGuiCol_Text,sel?ImVec4(1,1,1,1):ImVec4(0.8f,0.8f,0.82f,1.f));
        ImGui::TextUnformatted(lay.name.c_str()); ImGui::PopStyleColor();

        ImGui::SetCursorPosX(14.f);
        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(100.f);
        ImGui::SliderFloat(("weight##lw"+std::to_string(li)).c_str(),&lay.weight,0.f,1.f,"%.2f");
        ImGui::SameLine(0,8);
        ImGui::Checkbox(("Additive##la"+std::to_string(li)).c_str(),&lay.additive);
        ImGui::PopStyleColor();

        ImGui::SetCursorScreenPos(rMin);
        ImGui::InvisibleButton(("##lsel"+std::to_string(li)).c_str(),ImVec2(w-30.f,rH));
        if (ImGui::IsItemClicked()) st.selectedLayer=li;
        if (li>0) {
            ImGui::SameLine(0,4);
            if (BtnSmall(("×##ldel"+std::to_string(li)).c_str(),kRed,ImVec2(14,14))) {
                ctrl->layers.erase(ctrl->layers.begin()+li);
                if (st.selectedLayer>=li) st.selectedLayer=std::max(0,st.selectedLayer-1);
                break;
            }
        }
    }
    ImGui::EndChild();
}

//new state modal
void AnimationWorkspace::ModalNewState(AnimLayer* layer) {
    auto& st = s_state;
    if (!st.showNewStateModal) return;
    ImGui::OpenPopup("##NewStateModal");
    st.showNewStateModal=false;
    ImGui::SetNextWindowSize(ImVec2(280,130),ImGuiCond_Always);
    if (ImGui::BeginPopupModal("##NewStateModal",nullptr,ImGuiWindowFlags_NoResize)) {
        TextAccent("  New State",kPurple); HRule();
        static const char* stateTypes[]={"Normal","Blend Tree"};
        ImGui::SetNextItemWidth(180.f); ImGui::InputText("Name##nsn",st.newStateName,64);
        ImGui::SetNextItemWidth(120.f); ImGui::Combo("Type##nst2",&st.newStateType,stateTypes,2);
        ImGui::Dummy(ImVec2(0,4));
        if (BtnSmall("Create##nsc",kPurple,ImVec2(80,22)) && layer) {
            AnimState ns;
            ns.name=st.newStateName;
            ns.type=(StateType)st.newStateType;
            ns.nodeX=200.f+(float)(layer->states.size()%4)*160.f;
            ns.nodeY=80.f +(float)(layer->states.size()/4)*80.f;
            ns.nodeColor=IM_COL32(40,80,140,255);
            layer->states.push_back(ns);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(0,4);
        if (BtnSmall("Cancel##nsx2",kText2,ImVec2(70,22))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}