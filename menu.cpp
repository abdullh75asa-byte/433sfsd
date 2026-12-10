#include "../pch.h"
#include "menu.hpp"
#include "widgets.hpp"
#include "theme.hpp"
#include "../core/state.hpp"
#include "../core/features.hpp"
#include "../core/auth.hpp"

namespace menu
{
    static const char* kTabs[] = {
        "Player", "Misc", "Vehicle", "Online", "Server",
        "Wardrobe", "ESP", "Triggers", "Settings" };
    static const char* kBrand = "discord.gg/0e";
    static int         kSel = 0;

    void render()
    {
        if (!g.open) return;

        theme::apply();

        ImGui::SetNextWindowSize(ImVec2(theme::U(31.f), 0), ImGuiCond_Always);
        ImGui::SetNextWindowPos(
            ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, theme::U(20.f)),
            ImGuiCond_Once, ImVec2(0.5f, 0.f));

        ImGui::Begin("##arya", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 tp = ImGui::GetCursorScreenPos();
        const float tw = ImGui::GetContentRegionAvail().x;
        const float th = theme::U(2.72f);

        dl->AddRectFilled(tp, ImVec2(tp.x + tw, tp.y + th), IM_COL32(0, 0, 0, 255));

        const float seg = tw / IM_ARRAYSIZE(kTabs);
        for (int i = 0; i < IM_ARRAYSIZE(kTabs); ++i)
        {
            const ImVec2 a(tp.x + seg * i, tp.y);
            const ImVec2 b(tp.x + seg * (i + 1), tp.y + th);

            if (i == kSel)
            {
                dl->AddRectFilledMultiColor(a, b,
                    IM_COL32(12, 12, 12, 255), IM_COL32(46, 46, 46, 255),
                    IM_COL32(46, 46, 46, 255), IM_COL32(12, 12, 12, 255));
                dl->AddLine(a, ImVec2(b.x, a.y), IM_COL32(0, 0, 0, 200));
                dl->AddLine(ImVec2(a.x, b.y), b, IM_COL32(0, 0, 0, 200));
            }

            const ImVec2 ts = ImGui::CalcTextSize(kTabs[i]);
            dl->AddText(ImVec2(a.x + (seg - ts.x) * 0.5f, a.y + (th - ts.y) * 0.5f),
                i == kSel ? IM_COL32(255, 255, 255, 255) : IM_COL32(255, 255, 255, 210),
                kTabs[i]);

            ImGui::SetCursorScreenPos(a);
            if (ImGui::InvisibleButton(kTabs[i], ImVec2(seg, th))) kSel = i;
        }

        ImGui::SetCursorScreenPos(ImVec2(tp.x, tp.y + th));
        dl->AddLine(ImVec2(tp.x, tp.y + th), ImVec2(tp.x + tw, tp.y + th), theme::accent(0.55f), 2.f);

        ImGui::BeginChild("##content", ImVec2(0, theme::U(30.f)), false);
        switch (kSel)
        {
        case 0: feat::player();       break;
        case 1: feat::misc();         break;
        case 2: feat::vehicle();      break;
        case 3: feat::online();       break;
        case 4: feat::server();       break;
        case 5: feat::wardrobe();     break;
        case 6: feat::esp();          break;
        case 7: feat::triggers_tab(); break;
        case 8: feat::settings();     break;
        }
        ImGui::EndChild();

        char brand[128];
        snprintf(brand, sizeof brand, "%s   |   %s", kBrand, auth::status_text());
        ui::Footer(brand, kSel + 1, IM_ARRAYSIZE(kTabs));

        ImGui::End();
    }
}