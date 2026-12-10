#pragma once
#include "../pch.h"
#include "invoker.hpp"

struct Settings
{
    bool  noclip = false;            float noclipSpeed = 3.f;
    bool  godmode = false;           bool noRagdoll = false;      bool superJump = false;
    bool  infiniteStamina = false;   bool fastRun = false;        bool invisible = false;
    bool  superPunch = false;        bool tinyPed = false;        bool laserEyes = false;
    bool  antiCarry = false;         bool antiTeleport = false;

    bool  vehicleGod = false;        bool unlimitedFuel = false;  bool autoFix = false;

    bool  killAll = false;           bool tazeAll = false;

    bool  spectate = false;          int  spectateTarget = -1;
    int   selectedPlayer = -1;       std::string searchPlayer;

    // Misc
    bool  blackHole = false;         float blackHolePower = 40.f;
    bool  silentHeli = false;        int   crashAmount = 60;

    // Laser
    bool  laserBeam2d = false;
    int   laserTarget = -1;
    Vec3  laserL{}, laserR{}, laserEnd{};
    float laserRange = 300.f;

    // Attach
    char  attachModel[64] = "prop_roadcone02a";
    int   attachBone = 0;
    float attachOffset[3] = { 0.f, 0.f, 0.f };
    float attachRot[3] = { 0.f, 0.f, 0.f };

    // Auth
    char  licenseKey[64] = "";
    int   authState = 0;   // 0 = لا شي، 1 = جاري، 2 = مقبول، 3 = مرفوض، 4 = أوفلاين

    // ESP
    struct
    {
        bool  enabled = false, skeleton = true, box = true, health = true;
        bool  name = true, distance = true, snapline = false, self = false;
        float maxDistance = 250.f;
        ImVec4 color = ImVec4(0.569f, 0.569f, 0.569f, 1.f);
    } esp;

    // UI
    bool   open = false;
    int    tab = 0;
    ImVec4 accent = ImVec4(0.569f, 0.569f, 0.569f, 1.f);
    float  uiScale = 1.f;
    float  contentAlpha = 0.80f;

    // Triggers
    char eventName[64] = "arya:event";
    char eventArgs[128] = "";
};

inline Settings g;
inline std::atomic<bool> g_running{ true };

struct PlayerEntry { int id; std::string name; float dist; };
inline std::vector<PlayerEntry> g_players;
inline std::mutex g_playersMutex;

inline std::vector<int> g_blackHoleObjs;
inline std::vector<int> g_attached;
inline std::mutex g_attachedMutex;