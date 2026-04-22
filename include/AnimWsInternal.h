#pragma once
#include "imgui.h"

//this file is used by aniamtiuo Ui for their  shaders like looks adn shit <-- figured out i was drunk new me

inline void HRule(float alpha = 0.35f)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(
        p, ImVec2(p.x + ImGui::GetWindowWidth(), p.y),
        IM_COL32(48, 48, 54, (int)(255 * alpha)), 1.0f);
    ImGui::Dummy(ImVec2(0.0f, 1.0f));
}

inline void TextAccent(const char* text, ImU32 col)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(col));
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}

inline bool BtnSmall(const char* label, ImU32 col, ImVec2 size = ImVec2(0, 0))
{
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(c.x, c.y, c.z, 0.15f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(c.x, c.y, c.z, 0.30f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(c.x, c.y, c.z, 0.50f));
    ImGui::PushStyleColor(ImGuiCol_Text,          c);
    bool r = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return r;
}