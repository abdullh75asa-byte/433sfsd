#pragma once
#include "../pch.h"
#include "state.hpp"

namespace feat
{
    void player(); void misc(); void vehicle(); void online();
    void server(); void wardrobe(); void esp(); void triggers_tab(); void settings();

    void tick(); void server_tick(); void black_hole_tick();
    void refresh_players(); void notify(const std::string& msg);
}