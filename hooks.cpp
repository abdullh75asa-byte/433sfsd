#include "../../src/pch.h"
#include "hooks.hpp"
#include "../core/state.hpp"
#include "../core/invoker.hpp"
#include "../core/triggers.hpp"
#include "../core/overlay.hpp"
#include "../ui/menu.hpp"
#include "../ui/theme.hpp"
#include <MinHook.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace hooks
{
    static HWND g_wnd = nullptr;
    static WNDPROC g_orig = nullptr;
    static ID3D11Device* g_dev = nullptr;
    static ID3D11DeviceContext* g_ctx = nullptr;
    static IDXGISwapChain* g_swap = nullptr;
    static ID3D11RenderTargetView* g_rtv = nullptr;

    using Present_t = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT);
    using Resize_t = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
    static Present_t oPresent = nullptr;
    static Resize_t  oResize = nullptr;

    static void create_rtv()
    {
        ID3D11Texture2D* back = nullptr;
        g_swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back);
        if (back) { g_dev->CreateRenderTargetView(back, nullptr, &g_rtv); back->Release(); }
    }

    static void release_rtv() { if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; } }

    LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM w, LPARAM l)
    {
        if (m == WM_KEYDOWN && w == VK_INSERT)
        {
            g.open = !g.open;
            if (g.open) { ShowCursor(TRUE); ClipCursor(nullptr); }
            else ShowCursor(FALSE);
        }

        if (g.open)
        {
            ImGui_ImplWin32_WndProcHandler(h, m, w, l);
            if (m == WM_MOUSEMOVE || (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) ||
                (m >= WM_KEYFIRST && m <= WM_KEYLAST))
                return TRUE;
        }
        return CallWindowProc(g_orig, h, m, w, l);
    }

    static bool init_imgui()
    {
        if (ImGui::GetCurrentContext()) return true;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        ImGui::GetIO().IniFilename = nullptr;
        theme::apply();

        ImFontConfig cfg; cfg.OversampleH = cfg.OversampleV = 2;
        static const ImWchar ranges[] = { 0x0020, 0x00FF, 0x0600, 0x06FF, 0 };

        const char* fonts[] = { "C:\\Windows\\Fonts\\Montserrat-SemiBold.ttf", "C:\\Windows\\Fonts\\segoeuib.ttf" };
        bool ok = false;
        for (auto f : fonts)
            if (std::filesystem::exists(f))
            {
                ImGui::GetIO().Fonts->AddFontFromFileTTF(f, 16.f, &cfg, ranges); ok = true; break;
            }
        if (!ok) ImGui::GetIO().Fonts->AddFontDefault();

        ImGui_ImplWin32_Init(g_wnd);
        ImGui_ImplDX11_Init(g_dev, g_ctx);
        return true;
    }

    HRESULT WINAPI hk_present(IDXGISwapChain* sc, UINT sync, UINT flags)
    {
        if (!g_swap) g_swap = sc;

        if (!g_dev && FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_dev)))
            return oPresent(sc, sync, flags);

        if (!g_ctx) g_dev->GetImmediateContext(&g_ctx);

        if (!g_wnd)
        {
            g_wnd = FindWindowA("grcWindow", nullptr);
            if (g_wnd) g_orig = (WNDPROC)SetWindowLongPtr(g_wnd, GWLP_WNDPROC, (LONG_PTR)wnd_proc);
        }

        if (init_imgui())
        {
            if (!g_rtv) create_rtv();

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            overlay::render();
            menu::render();

            ImGui::Render();
            if (g_rtv)
            {
                g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
                ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            }
        }
        return oPresent(sc, sync, flags);
    }

    HRESULT WINAPI hk_resize(IDXGISwapChain* sc, UINT bc, UINT w, UINT h, DXGI_FORMAT f, UINT fl)
    {
        release_rtv();
        auto r = oResize(sc, bc, w, h, f, fl);
        if (SUCCEEDED(r) && g_dev) create_rtv();
        return r;
    }

    bool init()
    {
        MH_Initialize();

        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount = 1;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = GetForegroundWindow();
        sd.SampleDesc.Count = 1;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        ID3D11Device* d = nullptr; ID3D11DeviceContext* c = nullptr;
        IDXGISwapChain* s = nullptr; D3D_FEATURE_LEVEL lvl;
        D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION, &sd, &s, &d, &lvl, &c);
        if (!s) return false;

        auto vt = *(void***)s;
        MH_CreateHook(vt[8], &hk_present, (void**)&oPresent);
        MH_CreateHook(vt[13], &hk_resize, (void**)&oResize);
        MH_EnableHook(MH_ALL_HOOKS);

        s->Release(); if (d) d->Release(); if (c) c->Release();
        return true;
    }

    void destroy()
    {
        g_running = false;
        if (g_wnd && g_orig) SetWindowLongPtr(g_wnd, GWLP_WNDPROC, (LONG_PTR)g_orig);
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
    }
}