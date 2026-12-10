#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    static void kill_all_tick()
    {
        const auto ped = NAT("PLAYER_PED_ID");
        const auto wep = NAT("GET_SELECTED_PED_WEAPON", ped);
        const float dmg = NATF("GET_WEAPON_DAMAGE", wep);
        if (!wep || dmg <= 0.f) return;

        const auto me = NAT("PLAYER_ID");
        for (int i = 0; i < 256; ++i)
        {
            if (i == me || !NATB("IS_NET_PLAYER_ACTIVE", i)) continue;
            const auto tp = NAT("GET_PLAYER_PED", i);
            if (!tp || NATB("IS_ENTITY_DEAD", tp)) continue;

            const auto head = NATV3("GET_PED_BONE_COORDS", tp, 31086, 0.f, 0.f, 0.f);
            NATV("SHOOT_SINGLE_BULLET_BETWEEN_COORDS",
                head.x, head.y, head.z, head.x, head.y, head.z - 0.1f,
                (int)dmg, true, wep, ped, true, false, 100.f);
        }
    }

    static void taze_all_tick()
    {
        const auto ped = NAT("PLAYER_PED_ID");
        const auto gun = NAT("GET_HASH_KEY", "WEAPON_STUNGUN");
        const float dmg = NATF("GET_WEAPON_DAMAGE", gun);
        NATV("SET_CURRENT_PED_WEAPON", ped, gun, true);

        const auto me = NAT("PLAYER_ID");
        for (int i = 0; i < 256; ++i)
        {
            if (i == me || !NATB("IS_NET_PLAYER_ACTIVE", i)) continue;
            const auto tp = NAT("GET_PLAYER_PED", i);
            if (!tp || NATB("IS_ENTITY_DEAD", tp)) continue;

            const auto head = NATV3("GET_PED_BONE_COORDS", tp, 31086, 0.f, 0.f, 0.f);
            NATV("SHOOT_SINGLE_BULLET_BETWEEN_COORDS",
                head.x, head.y, head.z, head.x, head.y, head.z - 0.1f,
                (int)dmg, true, gun, ped, true, false, 100.f);
        }
    }

    void server_tick()
    {
        if (g.killAll) kill_all_tick();
        if (g.tazeAll) taze_all_tick();
    }

    void server()
    {
        ui::SectionTitle("Mass Actions");

        ui::Toggle("Kill All", &g.killAll);
        ui::Toggle("Taze All", &g.tazeAll);

        if (ui::Button("Explode Nearby Players"))
        {
            const auto ped = NAT("PLAYER_PED_ID");
            const auto me = NAT("PLAYER_ID");
            const auto my = NATV3("GET_ENTITY_COORDS", ped, true);
            const auto apc = NAT("GET_HASH_KEY", "apc");
            NATV("REQUEST_MODEL", apc);

            for (int i = 0; i < 256; ++i)
            {
                if (i == me || !NATB("IS_NET_PLAYER_ACTIVE", i)) continue;
                const auto tp = NAT("GET_PLAYER_PED", i);
                if (!tp) continue;

                const auto c = NATV3("GET_ENTITY_COORDS", tp, true);
                const float dx = c.x - my.x, dy = c.y - my.y;
                if (dx * dx + dy * dy > 160000.f) continue;

                const auto veh = NAT("CREATE_VEHICLE", apc, c.x, c.y, c.z, 0.f, false, false);
                NATV("SET_ENTITY_INVINCIBLE", veh, true);
                NATV("SET_VEHICLE_TIMED_EXPLOSION", veh, ped, true);
            }
            notify("Explosions planted");
        }

        ui::Separator("Voice");

        if (ui::Button("Max Voice Proximity"))
        {
            NATV("NETWORK_SET_TALKER_PROXIMITY", 900000.f);
            NATV("NETWORK_SET_VOICE_ACTIVE", true);
            notify("Voice maxed");
        }
    }
}