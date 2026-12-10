// AryaLauncher - finds the FiveM game process and injects arya.dll
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <string>
#include <vector>
#include <chrono>
#include <thread>

#pragma comment(lib, "psapi.lib")

static HANDLE g_con = INVALID_HANDLE_VALUE;

enum : WORD
{
    C_DEF = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
    C_OK = FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    C_WARN = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    C_ERR = FOREGROUND_RED | FOREGROUND_INTENSITY,
    C_DIM = FOREGROUND_INTENSITY,
};

static void say(WORD color, const char* text)
{
    SetConsoleTextAttribute(g_con, color);
    printf("%s\n", text);
    SetConsoleTextAttribute(g_con, C_DEF);
}

static bool is_admin()
{
    BOOL admin = FALSE;
    PSID group = nullptr;
    SID_IDENTIFIER_AUTHORITY nt = { SECURITY_NT_AUTHORITY };

    if (AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID,
        DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &group))
    {
        CheckTokenMembership(nullptr, group, &admin);
        FreeSid(group);
    }
    return admin == TRUE;
}

static bool elevate()
{
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof sei;
    sei.lpVerb = L"runas";
    sei.lpFile = path;
    sei.nShow = SW_SHOWNORMAL;

    return ShellExecuteExW(&sei) == TRUE;
}

static bool enable_debug_privilege()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(),
        TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token))
        return false;

    TOKEN_PRIVILEGES tp{};
    tp.PrivilegeCount = 1;
    LookupPrivilegeValueW(nullptr, SE_DEBUG_NAME, &tp.Privileges[0].Luid);
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    const bool ok = AdjustTokenPrivileges(token, FALSE, &tp, sizeof tp, nullptr, nullptr) == TRUE;
    CloseHandle(token);
    return ok && GetLastError() == ERROR_SUCCESS;
}

// wildcard match, supports '*' only
static bool wildcard(const wchar_t* text, const wchar_t* pattern)
{
    while (*pattern)
    {
        if (*pattern == L'*')
        {
            while (*pattern == L'*') ++pattern;
            if (!*pattern) return true;
            while (*text) { if (wildcard(text, pattern)) return true; ++text; }
            return false;
        }
        if (towlower(*text) != towlower(*pattern)) return false;
        ++text; ++pattern;
    }
    return *text == 0;
}

// FiveM spawns FiveM_b<build>_GTAProcess.exe - that is the real game process
static const wchar_t* kTargets[] = {
    L"FiveM_b*_GTAProcess.exe",
    L"FiveM.exe",
};

static DWORD find_process()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof pe;

    DWORD best = 0;
    for (auto pattern : kTargets)
    {
        if (Process32FirstW(snap, &pe))
        {
            do
            {
                if (wildcard(pe.szExeFile, pattern))
                {
                    best = pe.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snap, &pe));
        }
        if (best) break;
    }

    CloseHandle(snap);
    return best;
}

static bool module_loaded(DWORD pid, const wchar_t* dllName)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return false;

    MODULEENTRY32W me{};
    me.dwSize = sizeof me;

    bool found = false;
    if (Module32FirstW(snap, &me))
        do
        {
            if (wildcard(me.szModule, dllName)) { found = true; break; }
        } while (Module32NextW(snap, &me));

    CloseHandle(snap);
    return found;
}

static bool inject(DWORD pid, const std::wstring& dll)
{
    HANDLE proc = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);

    if (!proc)
    {
        printf("  OpenProcess failed (error %lu)\n", GetLastError());
        return false;
    }

    const size_t bytes = (dll.size() + 1) * sizeof(wchar_t);

    void* remote = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote)
    {
        printf("  VirtualAllocEx failed (error %lu)\n", GetLastError());
        CloseHandle(proc);
        return false;
    }

    if (!WriteProcessMemory(proc, remote, dll.c_str(), bytes, nullptr))
    {
        printf("  WriteProcessMemory failed (error %lu)\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    const auto loadLib = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));

    HANDLE thread = CreateRemoteThread(proc, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!thread)
    {
        printf("  CreateRemoteThread failed (error %lu)\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    WaitForSingleObject(thread, 15000);

    DWORD exitCode = 0;
    GetExitCodeThread(thread, &exitCode);

    CloseHandle(thread);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);

    return exitCode != 0;
}

static std::wstring self_dir()
{
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);

    std::wstring s(path);
    const auto pos = s.find_last_of(L"\\/");
    return pos == std::wstring::npos ? L"." : s.substr(0, pos);
}

int main()
{
    g_con = GetStdHandle(STD_OUTPUT_HANDLE);

    printf("\n");
    say(C_DEF, "  ==========================================");
    say(C_DEF, "    Arya Native - Launcher");
    say(C_DEF, "  ==========================================");
    printf("\n");

    if (!is_admin())
    {
        say(C_WARN, "  Elevation required - relaunching as administrator...");
        if (!elevate())
            say(C_ERR, "  Elevation cancelled. Run this file as administrator.");
        else
            Sleep(400);
        return 0;
    }

    if (!enable_debug_privilege())
        say(C_DIM, "  note: SeDebugPrivilege not enabled (may still work)");

    const auto dir = self_dir();
    const auto dll = dir + L"\\arya.dll";

    if (GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        say(C_ERR, "  arya.dll is missing next to the launcher.");
        say(C_DIM, "  Keep AryaLauncher.exe and arya.dll in the same folder.");
        printf("\n  press enter to exit...");
        getchar();
        return 1;
    }

    say(C_DIM, "  waiting for FiveM... (start the game if it is closed)");

    DWORD pid = 0;
    for (int i = 0; i < 180 && !pid; ++i)
    {
        pid = find_process();
        if (!pid)
        {
            if (i % 10 == 0) printf("  ... searching (%ds)\n", i);
            Sleep(500);
        }
    }

    if (!pid)
    {
        say(C_ERR, "  FiveM process not found after 90 seconds.");
        printf("\n  press enter to exit...");
        getchar();
        return 1;
    }

    printf("\n");
    say(C_OK, "  process found");
    printf("  pid: %lu\n", pid);

    Sleep(1500); // let the game finish loading its modules

    if (module_loaded(pid, L"arya.dll"))
    {
        say(C_WARN, "  arya.dll is already loaded - reinjecting anyway");
    }

    say(C_DIM, "  injecting...");

    if (!inject(pid, dll))
    {
        say(C_ERR, "  injection failed.");
        printf("\n  press enter to exit...");
        getchar();
        return 1;
    }

    Sleep(800);

    if (module_loaded(pid, L"arya.dll"))
        say(C_OK, "  injected successfully - press INSERT in game");
    else
        say(C_WARN, "  thread returned but module not listed yet - check in game");

    printf("\n  press enter to close...");
    getchar();
    return 0;
}