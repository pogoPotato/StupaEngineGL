
//light component inspector UI
if (registry->all_of<LightComponent>(selectedEntity)) {
    if (Section("  Light", true)) {
        auto& lc = registry->get<LightComponent>(selectedEntity);

        BeginProps("##lc");

        // Typeshit selector
        PropLabel("Type");
        ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
        ImGui::SetNextItemWidth(-1);
        static const char* ltypes[] = { "Point", "Spot", "Directional" };
        int lti = (int)lc.type;
        if (ImGui::Combo("##ltype", &lti, ltypes, 3))
            lc.type = (LightType)lti;
        ImGui::PopStyleColor();

        // Color + Intensity
        PropLabel("Color");
        ImGui::SetNextItemWidth(-1);
        ImGui::ColorEdit3("##lcol", glm::value_ptr(lc.color));

        PropLabel("Intensity");
        ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
        ImGui::SetNextItemWidth(-1);
        ImGui::DragFloat("##lint", &lc.intensity, 0.05f, 0.0f, 100.0f, "%.2f");
        ImGui::PopStyleColor();

        // Range (point + spot)
        if (lc.type != LightType::DIRECTIONAL) {
            PropLabel("Range");
            ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat("##lrange", &lc.range, 0.1f, 0.1f, 500.0f, "%.1f");
            ImGui::PopStyleColor();
        }

        EndProps();

        if (lc.type != LightType::DIRECTIONAL) {
            ImGui::SetCursorPosX(PAD);
            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_3);
            ImGui::TextUnformatted("  Attenuation");
            ImGui::PopStyleColor();
            BeginProps("##lcatt", 0.42f);
            PropDrag1("Constant",  "##lca", &lc.constant,  0.001f, 0.0f, 2.0f);
            PropDrag1("Linear",    "##lcl", &lc.linear,    0.001f, 0.0f, 1.0f);
            PropDrag1("Quadratic", "##lcq", &lc.quadratic, 0.001f, 0.0f, 1.0f);
            EndProps();
        }

        //spot cone properties
        if (lc.type == LightType::SPOT) {
            ImGui::SetCursorPosX(PAD);
            ImGui::PushStyleColor(ImGuiCol_Text, V_TEXT_3);
            ImGui::TextUnformatted("  Cone");
            ImGui::PopStyleColor();
            BeginProps("##lcspot", 0.42f);
            PropDrag1("Inner°", "##lci", &lc.innerCutoff, 0.2f, 0.0f, 89.0f);
            PropDrag1("Outer°", "##lco", &lc.outerCutoff, 0.2f, 0.0f, 89.0f);
            // Keep inner <= outer
            if (lc.innerCutoff > lc.outerCutoff) lc.innerCutoff = lc.outerCutoff;
            EndProps();
        }

        //shadow properties
        BeginProps("##lcshadow");
        PropLabel("Cast Shadow");
        ImGui::Checkbox("##lcs", &lc.castShadow);
        EndProps();

        // light preview bar (colored by light color and intensity)
        {
            ImGui::Dummy(ImVec2(0, 3));
            ImGui::SetCursorPosX(PAD);
            ImVec2 swp = ImGui::GetCursorScreenPos();
            float  swW = RW - PAD * 2.0f;
            float  swH = 8.0f;
            ImU32  swC = IM_COL32(
                (int)(lc.color.r * 255 * std::min(lc.intensity, 1.0f)),
                (int)(lc.color.g * 255 * std::min(lc.intensity, 1.0f)),
                (int)(lc.color.b * 255 * std::min(lc.intensity, 1.0f)),
                255);
            ImGui::GetWindowDrawList()->AddRectFilled(
                swp, ImVec2(swp.x + swW, swp.y + swH), swC, 2.0f);
            ImGui::Dummy(ImVec2(swW, swH + 2));
        } //-->> this shit was missing i cried all night

        // removing button
        ImGui::SetCursorPosX(PAD);
        if (BtnRed("Remove Light##rl", ImVec2(-1, 20)))
            registry->remove<LightComponent>(selectedEntity);

        ImGui::Dummy(ImVec2(0, 2));
    }
} else {
    // Add Light button — shown when entity has no LightComponent
    ImGui::Dummy(ImVec2(0, 2));
    ImGui::SetCursorPosX(PAD);

    // Dropdown to pick light type on creation
    static int s_newLightType = 0;
    static const char* s_ltypes[] = { "Point", "Spot", "Directional" };
    float hw = (RW - PAD * 2.0f - 4.0f) * 0.5f;

    ImGui::PushStyleColor(ImGuiCol_FrameBg, V_BG_INPUT);
    ImGui::SetNextItemWidth(hw);
    ImGui::Combo("##nltpick", &s_newLightType, s_ltypes, 3);
    ImGui::PopStyleColor();

    ImGui::SameLine(0, 4);
    if (BtnOrange("+ Add Light##addl", ImVec2(hw, 22))) {
        LightComponent lc{};
        lc.type = (LightType)s_newLightType;
        // Sane defaults per type
        if (lc.type == LightType::DIRECTIONAL) {
            lc.color     = glm::vec3(1.0f, 0.96f, 0.84f);
            lc.intensity = 1.0f;
        } else if (lc.type == LightType::SPOT) {
            lc.color       = glm::vec3(1.0f);
            lc.intensity   = 2.0f;
            lc.range       = 15.0f;
            lc.innerCutoff = 12.5f;
            lc.outerCutoff = 20.0f;
        } else {
            lc.color     = glm::vec3(1.0f);
            lc.intensity = 1.5f;
            lc.range     = 10.0f;
        }
        registry->emplace<LightComponent>(selectedEntity, lc);
        LOG_SUCCESS("Light added");
    }
    ImGui::Dummy(ImVec2(0, 2));
}
