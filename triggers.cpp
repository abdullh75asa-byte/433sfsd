#include "../pch.h"
#include "triggers.hpp"
#include "memory.hpp"
#include <MinHook.h>

namespace triggers
{
    using pcallk_t = int (*)(void*, int, int, int, void*, void*);
    using loadbufx_t = int (*)(void*, const char*, size_t, const char*, const char*);
    using settop_t = void (*)(void*, int);
    using gettop_t = int (*)(void*);

    inline void* g_L = nullptr;
    inline pcallk_t   o_pcallk = nullptr;
    inline loadbufx_t g_load = nullptr;
    inline settop_t   g_settop = nullptr;
    inline gettop_t   g_gettop = nullptr;

    static int hk_pcallk(void* L, int n, int r, int e, void* c, void* k)
    {
        if (!g_L) g_L = L;
        return o_pcallk(L, n, r, e, c, k);
    }

    static HMODULE lua_module()
    {
        for (auto n : { L"citizen-scripting-lua54.dll", L"citizen-scripting-lua.dll" })
            if (auto m = GetModuleHandleW(n)) return m;
        return nullptr;
    }

    bool init()
    {
        const auto mod = lua_module();
        if (!mod) return false;

        const auto base = reinterpret_cast<uintptr_t>(mod);
        auto pcall = reinterpret_cast<pcallk_t>(GetProcAddress(mod, "lua_pcallk"));
        if (!pcall) pcall = mem::scan_rel<pcallk_t>(base, "48 89 5C 24 ? 55 56 57 41 54 41 56 41 57 48 8D", 0);

        g_load = reinterpret_cast<loadbufx_t>(GetProcAddress(mod, "luaL_loadbufferx"));
        g_settop = reinterpret_cast<settop_t>(GetProcAddress(mod, "lua_settop"));
        g_gettop = reinterpret_cast<gettop_t>(GetProcAddress(mod, "lua_gettop"));

        if (!pcall || !g_load || !g_settop || !g_gettop) return false;

        MH_CreateHook(pcall, &hk_pcallk, (void**)&o_pcallk);
        MH_EnableHook(pcall);
        return true;
    }

    bool run(const std::string& lua)
    {
        if (!g_L || !g_load) return false;

        const int top = g_gettop(g_L);
        if (g_load(g_L, lua.c_str(), lua.size(), "@arya", nullptr) != 0)
        {
            g_settop(g_L, top);
            return false;
        }

        const bool ok = g_gettop(g_L) > top && g_load(g_L, lua.c_str(), lua.size(), "@arya", nullptr) == 0;
        g_settop(g_L, top);
        return ok;
    }

    bool server_event(const char* name, const std::string& args)
    {
        std::string code = "TriggerServerEvent('";
        code += name;
        code += "'";
        if (!args.empty()) { code += ", "; code += args; }
        code += ")";
        return run(code);
    }
}