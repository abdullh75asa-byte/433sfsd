#pragma once
#include "../pch.h"
#include "../core/state.hpp"

namespace theme
{
    inline float U(float units) { return units * 10.8f * g.uiScale; }

    inline void apply()
    {
        ImGuiStyle& s = ImGui::GetStyle();
        s.WindowPadding = ImVec2(0, 0);
        s.FramePadding = ImVec2(U(0.55f), U(0.28f));
        s.ItemSpacing = ImVec2(0, 0);
        s.ItemInnerSpacing = ImVec2(U(0.78f), 0);
        s.WindowRounding = U(0.85f);
        s.FrameRounding = 0; s.ChildRounding = 0;
        s.PopupRounding = U(0.32f);
        s.ScrollbarSize = U(0.42f);
        s.WindowBorderSize = 0; s.ChildBorderSize = 0; s.FrameBorderSize = 0;

        auto* c = s.Colors;
        c[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, g.contentAlpha);
        c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, g.contentAlpha);
        c[ImGuiCol_PopupBg] = ImVec4(0, 0, 0, 0.94f);
        c[ImGuiCol_Text] = ImVec4(1, 1, 1, 1);
        c[ImGuiCol_TextDisabled] = ImVec4(1, 1, 1, 0.45f);
        c[ImGuiCol_Border] = ImVec4(g.accent.x, g.accent.y, g.accent.z, 0.45f);
        c[ImGuiCol_Separator] = ImVec4(1, 1, 1, 0.9f);
        c[ImGuiCol_FrameBg] = ImVec4(0.18f, 0.18f, 0.18f, 1.f);
        c[ImGuiCol_SliderGrab] = ImVec4(1, 1, 1, 1);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0.3f);
        c[ImGuiCol_ScrollbarGrab] = g.accent;
    }

    inline ImU32 accent(float a = 1.f)
    {
        return ImGui::ColorConvertFloat4ToU32(ImVec4(g.accent.x, g.accent.y, g.accent.z, a));
    }
}