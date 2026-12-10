#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    void player()
    {
        const auto ped = NAT("PLAYER_PED_ID");

        ui::SectionTitle("Movement");

        ui::Toggle("NoClip", &g.noclip);
        if (g.noclip) ui::Slider("NoClip Speed", &g.noclipSpeed, 1.f, 10.f);

        if (ui::Toggle("Godmode", &g.godmode))
        {
            NATV("SET_ENTITY_INVINCIBLE", ped, g.godmode);
            NATV("SET_PLAYER_INVINCIBLE", NAT("PLAYER_ID"), g.godmode);
            NATV("SET_PED_CAN_RAGDOLL", ped, !g.godmode);
            if (g.godmode) NATV("SET_ENTITY_PROOFS", ped, true, true, true, true, true, true, true, true);
            notify(g.godmode ? "Godmode enabled" : "Godmode disabled");
        }

        if (ui::Toggle("No Ragdoll", &g.noRagdoll)) NATV("SET_PED_CAN_RAGDOLL", ped, !g.noRagdoll);
        ui::Toggle("Super Jump", &g.superJump);
        ui::Toggle("Infinite Stamina", &g.infiniteStamina);

        if (ui::Toggle("Fast Run & Swim", &g.fastRun))
        {
            const auto pid = NAT("PLAYER_ID");
            NATV("SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER", pid, g.fastRun ? 1.49f : 1.f);
            NATV("SET_SWIM_MULTIPLIER_FOR_PLAYER", pid, g.fastRun ? 1.49f : 1.f);
        }

        if (ui::Toggle("Invisibility", &g.invisible)) NATV("SET_ENTITY_VISIBLE", ped, !g.invisible);
        ui::Toggle("Tiny Ped", &g.tinyPed);

        ui::Separator("Vitals");

        static float health = 200.f, armor = 100.f;
        if (ui::Slider("Health", &health, 0.f, 200.f)) NATV("SET_ENTITY_HEALTH", ped, (int)health);
        if (ui::Slider("Armor", &armor, 0.f, 100.f))   NATV("SET_PED_ARMOUR", ped, (int)armor);

        if (ui::Button("Revive"))
        {
            const auto rc = NATV3("GET_ENTITY_COORDS", ped, true);
            NATV("NETWORK_RESURRECT_LOCAL_PLAYER", rc.x, rc.y, rc.z, 0.f, false, false, false);
            notify("Revived");
        }

        ui::Separator("Teleport");

        if (ui::Button("Teleport To Waypoint"))
        {
            const auto blip = NAT("GET_FIRST_BLIP_INFO_ID", 8);
            if (blip && NATB("DOES_BLIP_EXIST", blip))
            {
                const auto c = NATV3("GET_BLIP_INFO_ID_COORD", blip);
                NATV("SET_ENTITY_COORDS", ped, c.x, c.y, c.z, false, false, false, true);
                notify("Teleported");
            }
            else notify("No waypoint");
        }

        static int tpIndex = 0;
        static const char* tps[] = { "Malakiya", "Malakiya's Garage", "Paleto Bay", "Shipment" };
        static const Vec3 coords[] = {
            {155.948f,-1000.25f,29.357f},{147.679f,-1066.213f,29.447f},
            {1839.41f,3670.90f,34.28f},{-1534.52f,-3128.94f,13.94f} };

        if (ui::Scroll("Teleport To", tps, IM_ARRAYSIZE(tps), &tpIndex))
        {
            const auto& c = coords[tpIndex];
            NATV("SET_ENTITY_COORDS", ped, c.x, c.y, c.z, false, false, false, true);
            notify("Teleported");
        }
    }
}