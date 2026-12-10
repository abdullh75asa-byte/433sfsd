#include "../pch.h"
#include "auth.hpp"
#include "state.hpp"
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

namespace auth
{
    static const wchar_t* kHost = L"arya-auth.vercel.app";
    static const wchar_t* kPath = L"/api/verify";

    std::string hwid()
    {
        DWORD serial = 0;
        GetVolumeInformationA("C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);

        char cpu[256]{};
        DWORD sz = sizeof cpu;
        RegGetValueA(HKEY_LOCAL_MACHINE,
            "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
            "ProcessorNameString", RRF_RT_REG_SZ, nullptr, cpu, &sz);

        char user[128]{};
        sz = sizeof user;
        GetUserNameA(user, &sz);

        uint64_t h = 1469598103934665603ull;
        auto mix = [&](const char* s)
            {
                for (; *s; ++s) { h ^= (uint8_t)*s; h *= 1099511628211ull; }
            };
        mix(cpu); mix(user);

        char out[64];
        snprintf(out, sizeof out, "%016llX%08X", h, serial);
        return out;
    }

    static bool post(const std::string& body, std::string& resp)
    {
        HINTERNET s = WinHttpOpen(L"Arya/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!s) return false;

        HINTERNET c = WinHttpConnect(s, kHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
        HINTERNET r = c ? WinHttpOpenRequest(c, L"POST", kPath, nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE) : nullptr;
        if (!r) { WinHttpCloseHandle(s); if (c) WinHttpCloseHandle(c); return false; }

        const wchar_t* hdr = L"Content-Type: application/json\r\n";
        WinHttpSendRequest(r, hdr, (DWORD)-1L, (LPVOID)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0);
        WinHttpReceiveResponse(r, nullptr);

        DWORD code = 0, len = sizeof code;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &code, &len, WINHTTP_NO_HEADER_INDEX);

        char buf[512]; DWORD read = 0;
        while (WinHttpReadData(r, buf, sizeof buf - 1, &read) && read)
        {
            buf[read] = 0; resp += buf;
        }

        WinHttpCloseHandle(r); WinHttpCloseHandle(c); WinHttpCloseHandle(s);
        return code == 200;
    }

    bool verify(const std::string& key)
    {
        if (key.empty()) return false;

        g.authState = 1;
        std::string body = "{\"key\":\"" + key + "\",\"hwid\":\"" + hwid() + "\"}";
        std::string resp;

        if (!post(body, resp))
        {
            g.authState = 4;
            return true;                       // أوفلاين: نسمح
        }

        const bool ok = resp.find("\"ok\":true") != std::string::npos;
        g.authState = ok ? 2 : 3;
        if (ok) save_key(key);
        return ok;
    }

    void save_key(const std::string& key)
    {
        std::ofstream f("arya.key");
        f << key;
    }

    void load_key()
    {
        std::ifstream f("arya.key");
        if (!f) return;
        std::string k;
        std::getline(f, k);
        if (k.empty()) return;

        strncpy_s(g.licenseKey, k.c_str(), sizeof g.licenseKey - 1);
        verify(k);
    }

    const char* status_text()
    {
        switch (g.authState)
        {
        case 1: return "Checking...";
        case 2: return "Authenticated";
        case 3: return "Invalid key";
        case 4: return "Offline mode";
        default: return "Not authenticated";
        }
    }
}