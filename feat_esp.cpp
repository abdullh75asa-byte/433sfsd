#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    void esp()
    {
        ui::SectionTitle("ESP");

        ui::Toggle("Enable ESP", &g.esp.enabled);
        ui::Toggle("Self ESP", &g.esp.self);

        ui::Separator("Elements");
        ui::Toggle("Box", &g.esp.box);
        ui::Toggle("Skeleton", &g.esp.skeleton);
        ui::Toggle("Health Bar", &g.esp.health);
        ui::Toggle("Name", &g.esp.name);
        ui::Toggle("Distance", &g.esp.distance);
        ui::Toggle("Snapline", &g.esp.snapline);

        ui::Separator("Range");
        ui::Slider("Max Distance", &g.esp.maxDistance, 25.f, 800.f, "m");

        ui::Separator("Appearance");
        ImGui::ColorEdit4("##col", &g.esp.color.x,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar);
    }
}