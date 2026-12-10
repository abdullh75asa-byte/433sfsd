#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    void vehicle()
    {
        const auto ped = NAT("PLAYER_PED_ID");
        const auto veh = NAT("GET_VEHICLE_PED_IS_USING", ped);

        ui::SectionTitle("Vehicle");

        if (!veh) { ImGui::TextDisabled("  Not in a vehicle"); return; }

        if (ui::Toggle("Vehicle Godmode", &g.vehicleGod))
        {
            NATV("SET_ENTITY_INVINCIBLE", veh, g.vehicleGod);
            NATV("SET_VEHICLE_CAN_BREAK", veh, !g.vehicleGod);
            if (g.vehicleGod) NATV("SET_VEHICLE_ENGINE_HEALTH", veh, 1000.f);
        }

        ui::Toggle("Unlimited Fuel", &g.unlimitedFuel);

        if (ui::Button("Fix Vehicle"))
        {
            NATV("SET_VEHICLE_FIXED", veh);
            NATV("SET_VEHICLE_ENGINE_HEALTH", veh, 1000.f);
            notify("Repaired");
        }

        ui::Separator("Boost");

        if (ui::Button("Max Speed Boost"))
        {
            NATV("SET_VEHICLE_FORWARD_SPEED", veh, 500.f);
            notify("Boosted");
        }

        if (ui::Button("Place On Ground"))
        {
            NATV("SET_VEHICLE_ON_GROUND_PROPERLY", veh, 5.f);
            notify("Placed");
        }
    }
}