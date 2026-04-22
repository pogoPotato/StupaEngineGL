
#include "AnimationWorkspace.h"
#include "AnimationSystem.h"
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>

// defined in AnimationWorkspace.cpp
extern entt::registry* s_registry;

// Helper: get current transform for the edit entity (for default keyframe values)
static bool GetEditEntityTransform(glm::vec3& outPos, glm::quat& outRot, glm::vec3& outScale) {
    auto& st = AnimationWorkspace::s_state;
    if (!s_registry || !s_registry->valid(st.editEntity)) return false;
    if (!s_registry->all_of<Transform>(st.editEntity))    return false;
    auto& tf = s_registry->get<Transform>(st.editEntity);
    outPos   = tf.pos;
    outRot   = tf.rot;
    outScale = tf.scale;
    return true;
}

//some ui shit
void AnimationWorkspace::DrawImportPanel(Animator* anim, AnimatorController* ctrl) {
    // This is called when the ↑ button in the clip library header is clicked.
    // We open a popup rather than trying to draw inline (avoids layout conflicts).
    ImGui::SetNextWindowSize(ImVec2(340,190),ImGuiCond_Always);
    if (ImGui::BeginPopupModal("##AnimImportPopup",nullptr,ImGuiWindowFlags_NoResize)) {
        auto& st = s_state;
        TextAccent("  Import Animation File", kTeal);
        HRule();

        ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0.047f,0.047f,0.055f,1.f));
        ImGui::SetNextItemWidth(320.f);
        ImGui::InputTextWithHint("##imppath2","FBX / GLTF / DAE / BVH path...",st.importPath,512);
        ImGui::SetNextItemWidth(100.f);
        ImGui::DragFloat("Scale##impscl3",&st.importScale,0.01f,0.001f,100.f,"%.3f×");
        ImGui::PopStyleColor();
        ImGui::SameLine(0,8);
        ImGui::Checkbox("+Controller##impctrl2",&st.importAddCtrl);

        ImGui::Dummy(ImVec2(0,6));
        ImGui::PushStyleColor(ImGuiCol_Text, st.importBusy
            ? ImVec4(1.f,0.8f,0.2f,1.f)
            : (st.importOK ? ImVec4(0.22f,0.74f,0.31f,1.f) : ImVec4(0.85f,0.22f,0.22f,1.f)));
        if (!st.importStatus.empty()) ImGui::TextUnformatted(st.importStatus.c_str());
        ImGui::PopStyleColor();

        ImGui::Dummy(ImVec2(0,4));
        if (!st.importBusy) {
            if (BtnSmall("Import##impgo",kTeal,ImVec2(100,22)) && anim) {
                st.importBusy=true; st.importStatus="Importing…";
                AnimationImporter::ImportAsync(
                    st.importPath, *anim,
                    [](FbxImportResult res){
                        s_state.lastImport  = res;
                        s_state.importBusy  = false;
                        s_state.importStatus= res.success
                            ? "Imported " + std::to_string(res.clips.size()) + " clip(s)"
                            : "Error: " + res.error;
                        s_state.importOK    = res.success;
                        if (res.success && !res.clips.empty())
                            s_state.selectedClip = res.clips[0].animIndex;
                    }, st.importScale);
            }
            ImGui::SameLine(0,6);
        } else {
            ImGui::TextUnformatted("Importing… please wait.");
        }
        if (BtnSmall("Close##impcls",IM_COL32(62,62,68,255),ImVec2(70,22)))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

//modals for creating new clips, trimming, and looping existing clips
void AnimationWorkspace::ModalNewClip(Animator* anim) {
    auto& st = s_state;

  
    // OpenPopup registers the popup to open — it will be visible next frame.
    if (st.showNewClipModal) {
        ImGui::OpenPopup("##NewClipModal2");
        st.showNewClipModal = false;
    }

    // It returns true while the popup is open, false when closed.
    ImGui::SetNextWindowSize(ImVec2(300, 155), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("##NewClipModal2", nullptr, ImGuiWindowFlags_NoResize)) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.58f, 0.34f, 0.85f, 1.f));
        ImGui::TextUnformatted("  New Animation Clip");
        ImGui::PopStyleColor();
        HRule();

        ImGui::TextUnformatted("Name:"); ImGui::SameLine(0, 8);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.047f, 0.047f, 0.055f, 1.f));
        ImGui::SetNextItemWidth(200);
        ImGui::InputText("##ncn2", st.newClipName, 64);

        ImGui::TextUnformatted("Dur: "); ImGui::SameLine(0, 8);
        ImGui::SetNextItemWidth(110);
        ImGui::DragFloat("##ncd2", &st.newClipDuration, 0.1f, 0.1f, 300.f, "%.2f s");
        ImGui::PopStyleColor();

        ImGui::Dummy(ImVec2(0, 6));
        if (BtnSmall("Create##nc2", kPurple, ImVec2(90, 22))
            && anim && strlen(st.newClipName) > 0)
        {
            Animation na;
            na.name     = st.newClipName;
            na.duration = st.newClipDuration;

            AnimationTrack rt;
            if (s_registry && s_registry->valid(s_state.editEntity) &&
                s_registry->all_of<Name>(s_state.editEntity))
                rt.boneName = s_registry->get<Name>(s_state.editEntity).value + "_root";
            else
                rt.boneName = "root";

            na.tracks.push_back(rt);
            anim->animations.push_back(na);
            st.selectedClip             = (int)anim->animations.size() - 1;
            st.selectedTrack            = 0;
            anim->currentAnimationIndex = st.selectedClip;
            anim->currentTime           = 0.f;
            LOG_SUCCESS("Created clip: " + std::string(st.newClipName));
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(0, 4);
        if (BtnSmall("Cancel##nc2x", kText2, ImVec2(80, 22)))
            ImGui::CloseCurrentPopup();

        ImGui::EndPopup();
    }
}

void AnimationWorkspace::ModalTrimClip(Animator* anim) {
    auto& st = s_state;

    if (st.showTrimModal) {
        ImGui::OpenPopup("##TrimClipModal");
        st.showTrimModal = false;
    }

    ImGui::SetNextWindowSize(ImVec2(280, 130), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("##TrimClipModal", nullptr, ImGuiWindowFlags_NoResize)) {
        TextAccent("  Trim Clip", kTeal);
        HRule();
        if (anim && st.selectedClip >= 0 && st.selectedClip < (int)anim->animations.size()) {
            auto& c = anim->animations[st.selectedClip];
            ImGui::DragFloat("Start##ts", &st.trimStart, 0.01f, 0.f, c.duration, "%.3f");
            ImGui::DragFloat("End##te",   &st.trimEnd,   0.01f, st.trimStart, c.duration, "%.3f");
            ImGui::Dummy(ImVec2(0, 4));
            if (BtnSmall("Apply##ta", kTeal, ImVec2(80, 22))) {
                AnimationImporter::TrimClip(c, st.trimStart, st.trimEnd);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine(0, 4);
            if (BtnSmall("Cancel##tcx", kText2, ImVec2(70, 22)))
                ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void AnimationWorkspace::ModalLoopClip(Animator* anim) {
    auto& st = s_state;

    if (st.showLoopModal) {
        ImGui::OpenPopup("##LoopModal");
        st.showLoopModal = false;
    }

    ImGui::SetNextWindowSize(ImVec2(260, 110), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("##LoopModal", nullptr, ImGuiWindowFlags_NoResize)) {
        TextAccent("  Create Looped Variant", kTeal);
        HRule();
        ImGui::DragInt("Repeat Count##lc", &st.loopCount, 1, 2, 20);
        ImGui::Dummy(ImVec2(0, 4));
        if (BtnSmall("Create##lca", kTeal, ImVec2(80, 22)) && anim && st.selectedClip >= 0) {
            anim->animations.push_back(
                AnimationImporter::LoopedVariant(anim->animations[st.selectedClip], st.loopCount));
            st.selectedClip = (int)anim->animations.size() - 1;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(0, 4);
        if (BtnSmall("Cancel##lcx", kText2, ImVec2(70, 22)))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

void AnimationWorkspace::ModalResampleClip(Animator* anim) {
    auto& st = s_state;

    if (st.showResampleModal) {
        ImGui::OpenPopup("##ResampleModal");
        st.showResampleModal = false;
    }

    ImGui::SetNextWindowSize(ImVec2(260, 110), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("##ResampleModal", nullptr, ImGuiWindowFlags_NoResize)) {
        TextAccent("  Resample Clip", kTeal);
        HRule();
        ImGui::DragFloat("Target FPS##rfps", &st.resampleFPS, 1.f, 1.f, 120.f, "%.0f fps");
        ImGui::Dummy(ImVec2(0, 4));
        if (BtnSmall("Resample##rsa", kTeal, ImVec2(90, 22)) && anim && st.selectedClip >= 0) {
            AnimationImporter::ResampleClip(anim->animations[st.selectedClip], st.resampleFPS);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(0, 4);
        if (BtnSmall("Cancel##rsx", kText2, ImVec2(70, 22)))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}