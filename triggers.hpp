#pragma once
#include "../pch.h"

namespace triggers
{
    bool init();                                     // يهوك lua_pcallk لالتقاط lua_State
    bool run(const std::string& lua);
    bool server_event(const char* name, const std::string& args = "");
}