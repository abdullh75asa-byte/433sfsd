#include "../pch.h"
#include "features.hpp"
#include "invoker.hpp"
#include "../ui/widgets.hpp"

namespace feat
{
    static const char* kMale[] = {
        "mp_m_freemode_01","a_m_y_hipster_01","a_m_y_hipster_02","a_m_y_skater_01",
        "a_m_y_business_01","a_m_y_beach_01","a_m_y_soucent_01","a_m_y_stbla_02",
        "a_m_y_epsilon_01","a_m_m_business_01","a_m_m_farmer_01","a_m_m_hillbilly_01",
        "a_m_m_bevhills_01","a_m_m_salton_01","s_m_m_paramedic_01","s_m_m_security_01",
        "s_m_y_cop_01","s_m_y_swat_01","s_m_y_marine_01","s_m_y_blackops_01",
        "u_m_y_pogo_01","u_m_y_zombie_01" };

    static const char* kFemale[] = {
        "mp_f_freemode_01","a_f_y_hipster_01","a_f_y_tourist_01","a_f_y_business_01",
        "a_f_y_beach_01","a_f_y_soucent_01","a_f_y_vinewood_01","a_f_m_bevhills_01",
        "a_f_m_business_02","s_f_y_cop_01","s_f_y_scrubs_01","s_f_y_sheriff_01" };

    static const char* kAnimal[] = {
        "a_c_chop","a_c_westy","a_c_rottweiler","a_c_retriever","a_c_shepherd",
        "a_c_pug","a_c_cat_01","a_c_rabbit_01","a_c_rat","a_c_rhesus","a_c_hen",
        "a_c_cow","a_c_pig","a_c_deer","a_c_coyote","a_c_seagull","a_c_dolphin",
        "a_c_sharktiger","a_c_killerwhale","a_c_humpback" };

    static bool apply(const char* model)
    {
        const auto h = NAT("GET_HASH_KEY", model);
        if (!h) return false;

        NATV("REQUEST_MODEL", h);
        for (int i = 0; i < 120 && !NATB("HAS_MODEL_LOADED", h); ++i) Sleep(10);
        if (!NATB("HAS_MODEL_LOADED", h)) return false;

        NATV("SET_PLAYER_MODEL", NAT("PLAYER_ID"), h);
        NATV("SET_PED_DEFAULT_COMPONENT_VARIATION", NAT("PLAYER_PED_ID"));
        NATV("SET_MODEL_AS_NO_LONGER_NEEDED", h);
        return true;
    }

    void wardrobe()
    {
        static int cat = 0;
        static const char* cats[] = { "Male", "Female", "Animals" };

        ui::SectionTitle("Wardrobe");
        ui::Scroll("Category", cats, 3, &cat);

        const char** list = cat == 0 ? kMale : cat == 1 ? kFemale : kAnimal;
        const int count = cat == 0 ? IM_ARRAYSIZE(kMale) : cat == 1 ? IM_ARRAYSIZE(kFemale) : IM_ARRAYSIZE(kAnimal);

        if (ui::Button("Reset To Default")) if (apply("mp_m_freemode_01")) notify("Reset");
        if (ui::Button("Random"))           if (apply(list[rand() % count]))     notify("Random applied");

        ui::Separator("Models");

        ImGui::BeginChild("##peds", ImVec2(0, theme::U(21.f)), false);
        for (int i = 0; i < count; ++i)
            if (ImGui::Selectable(list[i], false))
                if (apply(list[i])) notify(list[i]);
        ImGui::EndChild();
    }
}