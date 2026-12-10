#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    void misc()
    {
        const auto ped = NAT("PLAYER_PED_ID");

        ui::SectionTitle("Combat");

        ui::Toggle("Super Punch", &g.superPunch);

        if (ui::Toggle("Laser Eyes", &g.laserEyes))
            notify(g.laserEyes ? "Hold E to fire" : "Laser off");

        if (g.laserEyes)
        {
            ui::Toggle("Draw Beam (2D)", &g.laserBeam2d);
            ui::Slider("Range", &g.laserRange, 25.f, 600.f, "m");
        }

        ui::Separator("Attach Objects");

        ImGui::TextDisabled("  Model");
        ImGui::InputText("##am", g.attachModel, sizeof g.attachModel);

        static int boneIdx = 0;
        static const char* bones[] = { "Spine", "Head", "Right Hand", "Left Hand", "Pelvis" };
        ui::Scroll("Bone", bones, 5, &boneIdx);
        g.attachBone = boneIdx;

        ui::Slider("Offset X", &g.attachOffset[0], -3.f, 3.f);
        ui::Slider("Offset Y", &g.attachOffset[1], -3.f, 3.f);
        ui::Slider("Offset Z", &g.attachOffset[2], -3.f, 3.f);

        if (ui::Button("Attach"))
        {
            const auto h = NAT("GET_HASH_KEY", g.attachModel);
            NATV("REQUEST_MODEL", h);
            for (int t = 0; t < 100 && !NATB("HAS_MODEL_LOADED", h); ++t) Sleep(10);

            if (NATB("HAS_MODEL_LOADED", h))
            {
                const auto c = NATV3("GET_ENTITY_COORDS", ped, true);
                const auto obj = NAT("CREATE_OBJECT", h, c.x, c.y, c.z, false, false, false);

                static const int kBoneIds[] = { 24818, 31086, 57005, 18905, 11816 };
                NATV("ATTACH_ENTITY_TO_ENTITY", obj, ped, kBoneIds[g.attachBone],
                    g.attachOffset[0], g.attachOffset[1], g.attachOffset[2],
                    g.attachRot[0], g.attachRot[1], g.attachRot[2],
                    false, false, true, true, 2, true);
                NATV("SET_MODEL_AS_NO_LONGER_NEEDED", h);

                std::lock_guard lk(g_attachedMutex);
                g_attached.push_back((int)obj);
                notify("Attached");
            }
            else notify("Model not found");
        }

        if (ui::Button("Detach All"))
        {
            std::lock_guard lk(g_attachedMutex);
            for (auto o : g_attached)
            {
                NATV("DETACH_ENTITY", o, true, true);
                NATV("DELETE_OBJECT", o);
            }
            g_attached.clear();
            notify("Detached");
        }

        ui::Separator("Fun");

        if (ui::Toggle("Black Hole", &g.blackHole))
        {
            if (g.blackHole)
            {
                const char* models[] = { "prop_blackhole_01", "p_blackhole", "hei_prop_heist_box" };
                const auto c = NATV3("GET_ENTITY_COORDS", ped, true);
                uint64_t h = 0;
                bool found = false;

                for (int i = 0; i < 3 && !found; ++i)
                {
                    h = NAT("GET_HASH_KEY", models[i]);
                    NATV("REQUEST_MODEL", h);
                    for (int t = 0; t < 60 && !NATB("HAS_MODEL_LOADED", h); ++t) Sleep(10);
                    if (NATB("HAS_MODEL_LOADED", h)) found = true;
                }

                if (found)
                {
                    const auto obj = NAT("CREATE_OBJECT", h, c.x, c.y, c.z + 1.5f, false, false, false);
                    NATV("FREEZE_ENTITY_POSITION", obj, true);
                    NATV("SET_ENTITY_COLLISION", obj, false, false);
                    NATV("SET_ENTITY_ALPHA", obj, 180, false);
                    g_blackHoleObjs.push_back((int)obj);
                    notify("Black hole spawned");
                }
                else notify("Model not found");
            }
            else
            {
                for (auto o : g_blackHoleObjs) NATV("DELETE_OBJECT", o);
                g_blackHoleObjs.clear();
            }
        }

        if (g.blackHole) ui::Slider("Hole Power", &g.blackHolePower, 10.f, 200.f);

        ui::Separator("Vehicle");

        if (ui::Toggle("Silent Heli", &g.silentHeli))
        {
            if (g.silentHeli)
            {
                const auto h = NAT("GET_HASH_KEY", "maverick");
                NATV("REQUEST_MODEL", h);
                for (int t = 0; t < 100 && !NATB("HAS_MODEL_LOADED", h); ++t) Sleep(10);

                const auto c = NATV3("GET_ENTITY_COORDS", ped, true);
                const auto veh = NAT("CREATE_VEHICLE", h, c.x, c.y, c.z + 2.f,
                    NATF("GET_ENTITY_HEADING", ped), false, false);

                NATV("SET_VEHICLE_ENGINE_ON", veh, true, true, true);
                NATV("SET_VEHICLE_ON_GROUND_PROPERLY", veh, 5.f);
                NATV("SET_VEHICLE_IS_CONSIDERED_BY_PLAYER", veh, false);
                NATV("SET_MODEL_AS_NO_LONGER_NEEDED", h);
                notify("Silent heli spawned");
            }
        }

        ui::Separator("Crasher");

        static float crash = 60.f;
        ui::Slider("Objects", &crash, 10.f, 300.f);
        g.crashAmount = (int)crash;

        if (ui::Button("Crash Nearby Area"))
        {
            const auto c = NATV3("GET_ENTITY_COORDS", ped, true);
            const auto h = NAT("GET_HASH_KEY", "prop_roadcone02a");
            NATV("REQUEST_MODEL", h);
            for (int t = 0; t < 100 && !NATB("HAS_MODEL_LOADED", h); ++t) Sleep(10);

            for (int i = 0; i < g.crashAmount; ++i)
            {
                const auto o = NAT("CREATE_OBJECT", h,
                    c.x + ((rand() % 40) - 20) * 0.5f,
                    c.y + ((rand() % 40) - 20) * 0.5f,
                    c.z + 1.f, false, false, false);
                NATV("SET_ENTITY_COLLISION", o, true, true);
                NATV("SET_ENTITY_ALPHA", o, 255, false);
            }
            notify("Crashed");
        }
    }
}