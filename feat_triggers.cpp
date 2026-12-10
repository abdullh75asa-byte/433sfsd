#include "../pch.h"
#include "features.hpp"
#include "triggers.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    void triggers_tab()
    {
        ui::SectionTitle("Server Events");

        ImGui::TextDisabled("  Custom event");
        ImGui::InputText("##ev", g.eventName, sizeof g.eventName);
        ImGui::InputText("##args", g.eventArgs, sizeof g.eventArgs);

        if (ui::Button("Fire Custom Event"))
        {
            if (triggers::server_event(g.eventName, g.eventArgs)) notify("Fired");
            else notify("Lua state not ready");
        }

        ui::Separator("Presets");

        if (ui::Button("Chat Message")) { triggers::server_event("chatMessage", "'arya on top'"); notify("Sent"); }
        if (ui::Button("Request Revive")) { triggers::server_event("esx_ambulancejob:revive"); notify("Sent"); }
        if (ui::Button("Request Vehicle")) { triggers::server_event("esx_vehicleshop:buyVehicle", "'adder'"); notify("Sent"); }
        if (ui::Button("Noclip Toggle")) { triggers::server_event("arya:noclip", "true"); notify("Sent"); }
    }
}