#include "../pch.h"
#include "invoker.hpp"
#include "memory.hpp"

namespace invoker
{
    static bool resolve()
    {
        const char* sigs[] = {
            "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 20 41 8B D8",
            "40 53 48 83 EC 20 48 8B D9 E8 ? ? ? ? 48 8B 0D",
        };

        for (auto modName : { L"citizen-scripting-core.dll", L"citizen-scripting-lua54.dll" })
        {
            const auto mod = mem::base(modName);
            if (!mod) continue;
            for (auto sig : sigs)
            {
                const auto at = mem::scan(mod, sig);
                if (at) { g_invoke = reinterpret_cast<decltype(g_invoke)>(at); break; }
            }
            if (g_invoke)
            {
                g_setVectorResults = mem::scan_rel<decltype(g_setVectorResults)>(
                    mod, "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 20 48 8B D9", 0);
                return true;
            }
        }
        return false;
    }

    bool init()
    {
        if (!resolve()) return false;
        load_database(std::filesystem::current_path() / "natives");
        return true;
    }

    uint64_t hash(const char* name)
    {
        std::lock_guard lk(g_dbMutex);
        auto it = g_db.find(name);
        return it == g_db.end() ? 0 : it->second;
    }

    bool screen_from_world(const Vec3& world, ImVec2& out)
    {
        const auto h = hash("GET_SCREEN_COORD_FROM_WORLD_COORD");
        if (!g_invoke || !h) return false;

        NativeContext ctx;
        ctx.push(world.x); ctx.push(world.y); ctx.push(world.z);
        ctx.push(reinterpret_cast<uint64_t>(&ctx.m_vectorData[0]));
        ctx.push(reinterpret_cast<uint64_t>(&ctx.m_vectorData[4]));
        ctx.m_dataCount = 2;
        std::reverse(ctx.m_argBuf, ctx.m_argBuf + ctx.m_argCount);

        reinterpret_cast<void (*)(uint64_t, NativeContext*)>(g_invoke)(h, &ctx);

        const float sx = *reinterpret_cast<float*>(&ctx.m_vectorData[0]);
        const float sy = *reinterpret_cast<float*>(&ctx.m_vectorData[4]);
        if (sx <= 0.f || sx > 1.f || sy <= 0.f || sy > 1.f) return false;

        const auto& io = ImGui::GetIO();
        out = ImVec2(sx * io.DisplaySize.x, sy * io.DisplaySize.y);
        return true;
    }

    void load_database(const std::filesystem::path& dir)
    {
        if (!std::filesystem::exists(dir)) return;
        std::lock_guard lk(g_dbMutex);

        for (auto& entry : std::filesystem::directory_iterator(dir))
        {
            if (entry.path().extension() != ".json") continue;
            std::ifstream f(entry.path(), std::ios::binary);
            std::string src((std::istreambuf_iterator<char>(f)), {});

            size_t pos = 0;
            while ((pos = src.find("\"name\"", pos)) != std::string::npos)
            {
                auto ns = src.find('"', src.find(':', pos) + 1);
                auto ne = src.find('"', ns + 1);
                if (ns == std::string::npos || ne == std::string::npos) break;
                const std::string name = src.substr(ns + 1, ne - ns - 1);

                auto hp = src.find("\"hash\"", ne);
                if (hp == std::string::npos) break;
                auto hs = src.find('"', hp + 6);
                auto he = src.find('"', hs + 1);
                if (hs == std::string::npos || he == std::string::npos) break;

                const std::string hex = src.substr(hs + 1, he - hs - 1);
                if (hex.size() > 2) g_db[name] = std::strtoull(hex.c_str(), nullptr, 16);
                pos = he;
            }
        }
    }
}