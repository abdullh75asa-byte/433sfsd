#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"

namespace feat
{
    static void noclip_tick()
    {
        const auto ped = NAT("PLAYER_PED_ID");
        auto entity = ped;
        bool inVeh = false;

        if (NATB("IS_PED_IN_ANY_VEHICLE", ped, false))
        {
            entity = NAT("GET_VEHICLE_PED_IS_USING", ped);
            inVeh = true;
        }

        NATV("FREEZE_ENTITY_POSITION", entity, true);
        NATV("SET_ENTITY_COLLISION", entity, false, false);

        const auto coords = NATV3("GET_ENTITY_COORDS", entity, true);
        const auto rot = NATV3("GET_GAMEPLAY_CAM_ROT", 2);

        const float hr = rot.z * 0.017453292f, pr = rot.x * 0.017453292f;
        const Vec3 fwd{ -sinf(hr) * cosf(pr), cosf(hr) * cosf(pr), sinf(pr) };
        const Vec3 right{ -fwd.y, fwd.x, 0.f };

        Vec3 mv{ 0, 0, 0 };
        if (NATB("IS_CONTROL_PRESSED", 0, 32)) { mv.x += fwd.x; mv.y += fwd.y; mv.z += fwd.z; }
        if (NATB("IS_CONTROL_PRESSED", 0, 33)) { mv.x -= fwd.x; mv.y -= fwd.y; mv.z -= fwd.z; }
        if (NATB("IS_CONTROL_PRESSED", 0, 34)) { mv.x += right.x; mv.y += right.y; }
        if (NATB("IS_CONTROL_PRESSED", 0, 35)) { mv.x -= right.x; mv.y -= right.y; }
        if (NATB("IS_CONTROL_PRESSED", 0, 22)) mv.z += 1.f;
        if (NATB("IS_CONTROL_PRESSED", 0, 36)) mv.z -= 1.f;

        const float speed = NATB("IS_CONTROL_PRESSED", 0, 21) ? g.noclipSpeed * 5.f : g.noclipSpeed;

        NATV("SET_ENTITY_COORDS_NO_OFFSET", entity,
            coords.x + mv.x * speed, coords.y + mv.y * speed, coords.z + mv.z * speed,
            true, true, true);

        if (!inVeh)
            NATV("SET_ENTITY_HEADING", entity,
                NATF("GET_GAMEPLAY_CAM_RELATIVE_HEADING") + NATF("GET_ENTITY_HEADING", entity));
    }

    static void laser_tick()
    {
        const auto ped = NAT("PLAYER_PED_ID");

        const auto& io = ImGui::GetIO();
        const ImVec2 mid(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);

        int best = -1;
        float bestDist = 45.f;

        {
            std::lock_guard lk(g_playersMutex);
            for (auto& p : g_players)
            {
                if (p.dist > g.laserRange) continue;

                const auto head = NATV3("GET_PED_BONE_COORDS",
                    NAT("GET_PLAYER_PED", p.id), 31086, 0.f, 0.f, 0.f);
                ImVec2 s;
                if (!invoker::screen_from_world(head, s)) continue;

                const float dx = s.x - mid.x, dy = s.y - mid.y;
                const float d = sqrtf(dx * dx + dy * dy);
                if (d < bestDist) { bestDist = d; best = p.id; }
            }
        }

        g.laserTarget = best;

        const auto l = NATV3("GET_PED_BONE_COORDS", ped, 25260, 0.f, 0.f, 0.f);
        const auto r = NATV3("GET_PED_BONE_COORDS", ped, 17188, 0.f, 0.f, 0.f);
        g.laserL = l;
        g.laserR = r;

        if (best < 0)
        {
            const auto cam = NATV3("GET_GAMEPLAY_CAM_COORD");
            const auto rot = NATV3("GET_GAMEPLAY_CAM_ROT", 2);
            const float zr = rot.z * 0.017453292f, xr = rot.x * 0.017453292f;
            g.laserEnd = { cam.x - sinf(zr) * cosf(xr) * 500.f,
                           cam.y + cosf(zr) * cosf(xr) * 500.f,
                           cam.z + sinf(xr) * 500.f };
            return;
        }

        const auto targetPed = NAT("GET_PLAYER_PED", best);
        g.laserEnd = NATV3("GET_PED_BONE_COORDS", targetPed, 31086, 0.f, 0.f, 0.f);

        if (!NATB("IS_DISABLED_CONTROL_PRESSED", 0, 38)) return;

        const auto mg = NAT("GET_HASH_KEY", "VEHICLE_WEAPON_GRANGER2_MG");
        for (auto e : { l, r })
            NATV("SHOOT_SINGLE_BULLET_BETWEEN_COORDS",
                e.x, e.y, e.z, g.laserEnd.x, g.laserEnd.y, g.laserEnd.z,
                100, true, mg, ped, true, true, 5000.f);
    }

    static void attach_tick()
    {
        std::lock_guard lk(g_attachedMutex);
        for (auto o : g_attached)
        {
            if (!NATB("DOES_ENTITY_EXIST", o)) continue;
            NATV("SET_ENTITY_ALPHA", o, 255, false);
            NATV("SET_ENTITY_COLLISION", o, false, false);
        }
    }

    void black_hole_tick()
    {
        if (g_blackHoleObjs.empty()) return;
        const auto center = NATV3("GET_ENTITY_COORDS", g_blackHoleObjs[0], true);

        for (int i = 0; i < 64; ++i)
        {
            if (!NATB("DOES_ENTITY_EXIST", i)) continue;

            const auto c = NATV3("GET_ENTITY_COORDS", i, true);
            const float dx = center.x - c.x, dy = center.y - c.y, dz = center.z - c.z;
            const float d = sqrtf(dx * dx + dy * dy + dz * dz) + 0.1f;
            if (d > 120.f) continue;

            NATV("APPLY_FORCE_TO_ENTITY", i,
                dx / d * g.blackHolePower, dy / d * g.blackHolePower, dz / d * g.blackHolePower,
                0.f, 0.f, 0.f, 0, true, true, true, true, true);
        }
    }

    void tick()
    {
        while (g_running)
        {
            if (!invoker::g_invoke)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                continue;
            }

            const auto ped = NAT("PLAYER_PED_ID");
            if (!ped)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }

            static int frame = 0;
            ++frame;

            if (g.noclip) noclip_tick();
            if (g.godmode) NATV("SET_ENTITY_HEALTH", ped, 200);
            if (g.superJump) NATV("SET_SUPER_JUMP_THIS_FRAME", NAT("PLAYER_ID"));
            if (g.infiniteStamina) NATV("RESET_PLAYER_STAMINA", NAT("PLAYER_ID"));
            if (g.tinyPed) NATV("SET_PED_CONFIG_FLAG", ped, 223, true);
            if (g.laserEyes) laser_tick();

            if (g.superPunch)
            {
                const auto pid = NAT("PLAYER_ID");
                NATV("SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER", pid, 150.f);
                NATV("SET_PLAYER_VEHICLE_DAMAGE_MODIFIER", pid, 150.f);
            }

            if (g.killAll || g.tazeAll) server_tick();
            if (g.blackHole && (frame % 2) == 0) black_hole_tick();
            if (!g_attached.empty() && (frame % 10) == 0) attach_tick();
            if (g.esp.enabled && (frame % 120) == 0) refresh_players();

            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
    }
}