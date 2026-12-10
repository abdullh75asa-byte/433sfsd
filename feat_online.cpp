#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    void refresh_players()
    {
        std::vector<PlayerEntry> list;
        const auto me = NAT("PLAYER_ID");
        const auto my = NATV3("GET_ENTITY_COORDS", NAT("PLAYER_PED_ID"), true);

        for (int i = 0; i < 256; ++i)
        {
            if (i == me || !NATB("IS_NET_PLAYER_ACTIVE", i)) continue;
            const auto ped = NAT("GET_PLAYER_PED", i);
            if (!ped) continue;

            const auto c = NATV3("GET_ENTITY_COORDS", ped, true);
            const float dx = c.x - my.x, dy = c.y - my.y, dz = c.z - my.z;
            const auto np = NAT("GET_PLAYER_NAME", i);

            list.push_back({ i, std::string(np ? (const char*)np : "Unknown"),
                             sqrtf(dx * dx + dy * dy + dz * dz) });
        }

        std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.dist < b.dist; });

        std::lock_guard lk(g_playersMutex);
        g_players = std::move(list);
    }

    void online()
    {
        ui::SectionTitle("Players");

        if (ui::Button("Refresh")) refresh_players();

        ImGui::BeginChild("##plist", ImVec2(0, theme::U(18.f)), false);
        {
            std::lock_guard lk(g_playersMutex);
            for (auto& p : g_players)
            {
                char buf[192];
                snprintf(buf, sizeof buf, "%s  [%d]  %.0fm", p.name.c_str(), p.id, p.dist);
                if (ImGui::Selectable(buf, g.selectedPlayer == p.id)) g.selectedPlayer = p.id;
            }
        }
        ImGui::EndChild();

        ui::Separator("Actions");

        if (ui::Button("Teleport To Player"))
        {
            if (g.selectedPlayer >= 0)
            {
                const auto c = NATV3("GET_ENTITY_COORDS", NAT("GET_PLAYER_PED", g.selectedPlayer), true);
                NATV("SET_ENTITY_COORDS", NAT("PLAYER_PED_ID"), c.x, c.y, c.z, false, false, false, true);
                notify("Teleported");
            }
            else notify("No player selected");
        }

        if (ui::Toggle("Spectate", &g.spectate))
        {
            if (g.spectate && g.selectedPlayer >= 0)
                NATV("NETWORK_SET_IN_SPECTATOR_MODE", true, NAT("GET_PLAYER_PED", g.selectedPlayer));
            else NATV("NETWORK_SET_IN_SPECTATOR_MODE", false, 0);
        }

        if (ui::Button("Copy Outfit"))
        {
            if (g.selectedPlayer >= 0)
            {
                const auto src = NAT("GET_PLAYER_PED", g.selectedPlayer);
                NATV("SET_PLAYER_MODEL", NAT("PLAYER_ID"), NAT("GET_ENTITY_MODEL", src));
                Sleep(120);
                NATV("CLONE_PED_TO_TARGET", src, NAT("PLAYER_PED_ID"));
                notify("Outfit copied");
            }
            else notify("No player selected");
        }
    }
}