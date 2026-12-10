#include "../pch.h"
#include "overlay.hpp"
#include "state.hpp"
#include "invoker.hpp"

namespace overlay
{
    static const int kBones[] = { 31086, 39317, 24818, 11816, 18905, 64017, 14201, 57094 };
    static const std::pair<int, int> kLinks[] = { {0,1},{1,2},{2,3},{2,4},{2,5},{3,6},{3,7} };

    static void draw_player(int id, float dist, const char* name)
    {
        if (dist > g.esp.maxDistance) return;

        const auto ped = NAT("GET_PLAYER_PED", id);
        if (!ped || NATB("IS_ENTITY_DEAD", ped)) return;
        if (NATB("GET_ENTITY_ALPHA", ped) < 5) return;

        ImVec2 scr[8];
        bool ok[8]{};
        int found = 0;

        for (int i = 0; i < 8; ++i)
        {
            ok[i] = invoker::screen_from_world(
                NATV3("GET_PED_BONE_COORDS", ped, kBones[i], 0.f, 0.f, 0.f), scr[i]);
            if (ok[i]) ++found;
        }
        if (found < 4) return;

        auto* dl = ImGui::GetBackgroundDrawList();
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(g.esp.color);

        if (g.esp.skeleton)
            for (auto& [a, b] : kLinks)
                if (ok[a] && ok[b]) dl->AddLine(scr[a], scr[b], col, 1.5f);

        if (g.esp.box)
        {
            float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f;
            for (int i = 0; i < 8; ++i)
                if (ok[i])
                {
                    mnx = minf(mnx, scr[i].x); mxx = maxf(mxx, scr[i].x);
                    mny = minf(mny, scr[i].y); mxy = maxf(mxy, scr[i].y);
                }

            const float pad = 6.f;
            dl->AddRect(ImVec2(mnx - pad, mny - pad * 2), ImVec2(mxx + pad, mxy + pad), col, 2.f, 0, 1.5f);

            if (g.esp.health)
            {
                const float hp = NATF("GET_ENTITY_HEALTH", ped);
                const float arm = NATF("GET_PED_ARMOUR", ped);
                const float h = (mxy + pad) - (mny - pad * 2);
                const ImVec2 a(mnx - pad - 5, mny - pad * 2);

                dl->AddRectFilled(a, ImVec2(a.x + 3, a.y + h), IM_COL32(0, 0, 0, 180));
                dl->AddRectFilled(ImVec2(a.x, a.y + h * (1.f - hp / 200.f)),
                    ImVec2(a.x + 3, a.y + h), IM_COL32(90, 220, 90, 255));
                if (arm > 0.f)
                    dl->AddRectFilled(ImVec2(a.x, a.y + h * (1.f - arm / 100.f)),
                        ImVec2(a.x + 3, a.y + h), IM_COL32(80, 150, 255, 200));
            }

            if (g.esp.name)
            {
                const auto ts = ImGui::CalcTextSize(name);
                dl->AddText(ImVec2((mnx + mxx) * 0.5f - ts.x * 0.5f, mny - pad * 2 - ts.y - 2), col, name);
            }

            if (g.esp.distance)
            {
                char b[16];
                snprintf(b, sizeof b, "%dm", (int)dist);
                const auto ts = ImGui::CalcTextSize(b);
                dl->AddText(ImVec2((mnx + mxx) * 0.5f - ts.x * 0.5f, mxy + pad + 1), col, b);
            }
        }

        if (g.esp.snapline && ok[3])
        {
            const auto& io = ImGui::GetIO();
            dl->AddLine(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y), scr[3], col, 1.f);
        }
    }

    static void draw_laser()
    {
        if (!g.laserEyes || !g.laserBeam2d) return;

        ImVec2 l, r, e;
        if (!invoker::screen_from_world(g.laserL, l)) return;
        if (!invoker::screen_from_world(g.laserR, r)) return;

        auto* dl = ImGui::GetBackgroundDrawList();
        const ImU32 core = IM_COL32(255, 255, 255, 255);
        const ImU32 glow = ImGui::ColorConvertFloat4ToU32(
            ImVec4(g.accent.x, g.accent.y, g.accent.z, 0.45f));

        const bool hasTarget = g.laserTarget >= 0 && invoker::screen_from_world(g.laserEnd, e);
        const ImVec2 end = hasTarget
            ? e
            : ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);

        for (auto src : { l, r })
        {
            dl->AddLine(src, end, glow, 6.f);
            dl->AddLine(src, end, core, 2.f);
        }

        if (hasTarget) dl->AddCircle(end, 7.f, core, 0, 2.f);
    }

    void render()
    {
        if (!invoker::g_invoke) return;

        if (g.esp.enabled)
        {
            const auto ped = NAT("PLAYER_PED_ID");
            if (ped)
            {
                if (g.esp.self) draw_player(NAT("PLAYER_ID"), 0.f, "Me");

                std::lock_guard lk(g_playersMutex);
                for (auto& p : g_players) draw_player(p.id, p.dist, p.name.c_str());
            }
        }

        draw_laser();
    }
}