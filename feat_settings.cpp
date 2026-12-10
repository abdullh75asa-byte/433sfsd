#include "../pch.h"
#include "features.hpp"
#include "config.hpp"
#include "auth.hpp"
#include "../ui/widgets.hpp"
#include "../ui/theme.hpp"

namespace feat
{
    void settings()
    {
        ui::SectionTitle("Settings");

        ui::Slider("UI Scale", &g.uiScale, 0.7f, 1.4f);
        ui::Slider("Panel Opacity", &g.contentAlpha, 0.3f, 1.f);

        ImGui::ColorEdit4("##accent", &g.accent.x,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel |
            ImGuiColorEditFlags_AlphaBar);

        ui::Separator("License");

        ImGui::TextDisabled("  Key");
        ImGui::InputText("##key", g.licenseKey, sizeof g.licenseKey);

        if (ui::Button("Authenticate"))
        {
            if (auth::verify(g.licenseKey)) notify("Authenticated");
            else notify(auth::status_text());
        }

        ImGui::TextDisabled("  Status: %s", auth::status_text());

        ui::Separator("Config");

        if (ui::Button("Save Config")) { config::save();  notify("Saved"); }
        if (ui::Button("Load Config")) { config::load();  notify("Loaded"); }
        if (ui::Button("Reset To Defaults")) { config::reset(); notify("Reset"); }
    }
}