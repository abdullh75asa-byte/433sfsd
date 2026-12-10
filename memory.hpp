#pragma once
#include "../pch.h"

namespace mem
{
    inline uintptr_t base(const wchar_t* module) { return reinterpret_cast<uintptr_t>(GetModuleHandleW(module)); }

    inline size_t size_of(uintptr_t mod)
    {
        auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(mod);
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(mod + dos->e_lfanew);
        return nt->OptionalHeader.SizeOfImage;
    }

    inline uintptr_t scan(uintptr_t mod, const char* sig)
    {
        if (!mod) return 0;
        struct byte { uint8_t v; bool wild; };
        std::vector<byte> pattern;
        const char* p = sig;
        while (*p)
        {
            while (*p == ' ') ++p;
            if (!*p) break;
            if (*p == '?') { pattern.push_back({ 0, true }); while (*p && *p != ' ') ++p; }
            else { char b[3]{ p[0], p[1], 0 }; pattern.push_back({ (uint8_t)strtoul(b, nullptr, 16), false }); p += 2; }
        }
        if (pattern.empty()) return 0;

        const auto end = mod + size_of(mod) - pattern.size();
        for (auto at = mod; at < end; ++at)
        {
            bool ok = true;
            for (size_t i = 0; i < pattern.size(); ++i)
            {
                if (pattern[i].wild) continue;
                if (*reinterpret_cast<uint8_t*>(at + i) != pattern[i].v) { ok = false; break; }
            }
            if (ok) return at;
        }
        return 0;
    }

    template <typename T = uintptr_t>
    inline T scan_rel(uintptr_t mod, const char* sig, int dispOffset)
    {
        const auto at = scan(mod, sig);
        if (!at) return 0;
        const auto disp = *reinterpret_cast<int32_t*>(at + dispOffset);
        return reinterpret_cast<T>(at + dispOffset + 4 + disp);
    }
}