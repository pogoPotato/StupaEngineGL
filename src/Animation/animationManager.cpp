//  animationManager.cpp
//  Renders the animation manager UI in the inspector panel, and provides some static helper functions
#include "animationManager.h"
#include "AnimationImporter.h"
#include "components.h"
#include "logger.h"
#include <imgui.h>
#include <glm/glm.hpp>
#include <cstring>

void AnimationManager::RenderAnimationManager(entt::registry& registry, entt::entity entity)
{
    if (!registry.valid(entity))
    {
        ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "No entity selected.");
        return;
    }

    if (!registry.all_of<Animator>(entity))
    {
        ImGui::TextColored(ImVec4(1, 0.5f, 0.2f, 1), "Entity has no Animator component.");
        ImGui::Spacing();
        if (ImGui::Button("Add Animator##amgr"))
            registry.emplace<Animator>(entity);
        return;
    }

    auto& animator = registry.get<Animator>(entity);

    // status
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 1.f, 1.f), "Animator");
    ImGui::SameLine();
    if (animator.isPlaying)
        ImGui::TextColored(ImVec4(0.2f, 1.f, 0.3f, 1.f), "  ▶ Playing");
    else
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f), "  ■ Stopped");

    ImGui::Text("Clips: %zu", animator.animations.size());
    ImGui::Separator();

    //no clips loaded
    if (animator.animations.empty())
    {
        ImGui::TextColored(ImVec4(1.f, 1.f, 0.3f, 1.f), "No animation clips loaded.");
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f),
            "Open the Animation Workspace (bottom panel)\nto create or import clips.");
        // NO ImGui::End() here — we don't own the window!
        return;
    }

    // clip list
    ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), "Clips:");

    float listH = std::min(150.f, (float)animator.animations.size() * 22.f + 8.f);
    if (ImGui::BeginListBox("##anim_list", ImVec2(-1, listH)))
    {
        for (int i = 0; i < (int)animator.animations.size(); i++)
        {
            const auto& clip = animator.animations[i];
            bool isSelected  = (animator.currentAnimationIndex == i);
            bool isPlaying   = isSelected && animator.isPlaying;

            // Colour: green dot if playing, accent if selected
            std::string label = (isPlaying ? "▶ " : "  ") + clip.name
                + "  (" + std::to_string((int)(clip.duration * 100.f) / 100) + "s)";

            ImGui::PushID(i);
            ImGui::PushStyleColor(ImGuiCol_Text,
                isPlaying  ? ImVec4(0.2f, 1.f,  0.3f, 1.f) :
                isSelected ? ImVec4(1.f,  0.7f,  0.2f, 1.f) :
                             ImVec4(0.85f, 0.85f, 0.9f, 1.f));

            if (ImGui::Selectable(label.c_str(), isSelected,
                ImGuiSelectableFlags_AllowDoubleClick))
            {
                //Single click = select. Double click = play from start.
                animator.currentAnimationIndex = i;

                if (ImGui::IsMouseDoubleClicked(0))
                {
                    animator.currentTime = 0.f;
                    animator.isPlaying   = true;
                }
            }
            ImGui::PopStyleColor();

            // Right-click context: Export this clip
            if (ImGui::BeginPopupContextItem("##clipctx"))
            {
                ImGui::TextColored(ImVec4(0.8f, 0.8f, 1.f, 1.f), clip.name.c_str());
                ImGui::Separator();
                if (ImGui::MenuItem("Play from start"))
                {
                    animator.currentAnimationIndex = i;
                    animator.currentTime           = 0.f;
                    animator.isPlaying             = true;
                }
                if (ImGui::MenuItem("Export as JSON"))
                {
                    std::string path = clip.name + ".anim.json";
                    if (AnimationImporter::ExportClipToJson(clip, path))
                        LOG_SUCCESS("Exported: " + path);
                    else
                        LOG_ERROR("Export failed: " + path);
                }
                if (ImGui::MenuItem("Delete clip"))
                {
                    animator.animations.erase(animator.animations.begin() + i);
                    if (animator.currentAnimationIndex >= (int)animator.animations.size())
                        animator.currentAnimationIndex = (int)animator.animations.size() - 1;
                    ImGui::EndPopup();
                    ImGui::PopID();
                    break;
                }
                ImGui::EndPopup();
            }

            ImGui::PopID();
        }
        ImGui::EndListBox();
    }

    ImGui::Separator();

    //playback controls
    ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), "Playback:");

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.55f, 0.15f, 1.f));
    if (ImGui::Button("▶ Play##amgr", ImVec2(70, 24)))
    {
        animator.isPlaying = true;
        if (animator.currentAnimationIndex < 0 && !animator.animations.empty())
            animator.currentAnimationIndex = 0;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.55f, 0.15f, 1.f));
    if (ImGui::Button("⏸ Pause##amgr", ImVec2(70, 24)))
        animator.isPlaying = false;
    ImGui::PopStyleColor();
    ImGui::SameLine();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.15f, 0.15f, 1.f));
    if (ImGui::Button("■ Stop##amgr", ImVec2(70, 24)))
    {
        animator.isPlaying   = false;
        animator.currentTime = 0.f;
    }
    ImGui::PopStyleColor();

    // clip details and scrubber
    if (animator.currentAnimationIndex >= 0 &&
        animator.currentAnimationIndex < (int)animator.animations.size())
    {
        const auto& clip = animator.animations[animator.currentAnimationIndex];

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), "Current Clip:");
        ImGui::Text("Name:     %s",    clip.name.c_str());
        ImGui::Text("Duration: %.3fs", clip.duration);
        ImGui::Text("Tracks:   %zu",   clip.tracks.size());

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), "Scrub:");

        float dur = std::max(0.001f, clip.duration);
        if (ImGui::SliderFloat("##amgrtime", &animator.currentTime, 0.f, dur, "%.3f s"))
            animator.currentTime = glm::clamp(animator.currentTime, 0.f, dur);

        float pct = (animator.currentTime / dur) * 100.f;
        ImGui::SameLine();
        ImGui::Text("%.1f%%", pct);
    }

    ImGui::Separator();

    // settings
    if (ImGui::CollapsingHeader("Settings##amgr", ImGuiTreeNodeFlags_DefaultOpen))
    {
        //Minimum speed 0.01 not 0 — zero freezes animation completely.
        ImGui::DragFloat("Speed##amgr",   &animator.speed,   0.05f, 0.01f, 10.f, "%.2fx");
        ImGui::Checkbox("Loop##amgr",     &animator.looping);
        ImGui::TextColored(ImVec4(0.45f, 0.45f, 0.5f, 1.f),
            "Tip: right-click a clip to export/delete.");
    }

    ImGui::Separator();

    //export / import
    if (ImGui::CollapsingHeader("Export / Import##amgr"))
    {
        if (ImGui::Button("Export all clips to JSON##amgr"))
        {
            int ok = 0, fail = 0;
            for (const auto& clip : animator.animations)
            {
                std::string path = clip.name + ".anim.json";
                if (AnimationImporter::ExportClipToJson(clip, path)) ok++;
                else fail++;
            }
            if (fail == 0)
                LOG_SUCCESS("Exported " + std::to_string(ok) + " clip(s) to JSON.");
            else
                LOG_ERROR("Export: " + std::to_string(ok) + " ok, " +
                          std::to_string(fail) + " failed.");
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.f),
            "To load saved clips, use the Animation\n"
            "Workspace → Import FBX → enter .anim.json path.");
    }
}

//static helpers
void AnimationManager::PlayAnimation(entt::registry& registry,
                                      entt::entity    entity,
                                      const std::string& animName)
{
    if (!registry.valid(entity) || !registry.all_of<Animator>(entity)) return;
    auto& animator = registry.get<Animator>(entity);

    for (int i = 0; i < (int)animator.animations.size(); i++)
    {
        if (animator.animations[i].name == animName)
        {
            animator.currentAnimationIndex = i;
            animator.currentTime           = 0.f;
            animator.isPlaying             = true;
            return;
        }
    }
    LOG_ERROR("AnimationManager::PlayAnimation — clip not found: " + animName);
}

void AnimationManager::StopAnimation(entt::registry& registry, entt::entity entity)
{
    if (!registry.valid(entity) || !registry.all_of<Animator>(entity)) return;
    auto& animator = registry.get<Animator>(entity);
    animator.isPlaying   = false;
    animator.currentTime = 0.f;
}

void AnimationManager::SetAnimationSpeed(entt::registry& registry,
                                          entt::entity    entity,
                                          float           speed)
{
    if (!registry.valid(entity) || !registry.all_of<Animator>(entity)) return;
    registry.get<Animator>(entity).speed = glm::max(0.01f, speed);  // [FIX 4] min 0.01
}