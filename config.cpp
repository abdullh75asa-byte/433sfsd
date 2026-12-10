#include "../pch.h"
#include "config.hpp"
#include "state.hpp"

namespace config
{
    static const char* kPath = "arya.cfg";

    void save()
    {
        std::ofstream f(kPath);
        f << "noclip=" << g.noclip << "\n"
            << "godmode=" << g.godmode << "\n"
            << "esp=" << g.esp.enabled << "\n"
            << "espbox=" << g.esp.box << "\n"
            << "espskel=" << g.esp.skeleton << "\n"
            << "espdist=" << g.esp.maxDistance << "\n"
            << "scale=" << g.uiScale << "\n"
            << "alpha=" << g.contentAlpha << "\n"
            << "accent=" << g.accent.x << "," << g.accent.y << "," << g.accent.z << "\n";
    }

    void load()
    {
        std::ifstream f(kPath);
        if (!f) return;

        std::string line;
        while (std::getline(f, line))
        {
            const auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            const auto k = line.substr(0, eq);
            const auto v = line.substr(eq + 1);

            if (k == "noclip") g.noclip = v == "1";
            else if (k == "godmode") g.godmode = v == "1";
            else if (k == "esp") g.esp.enabled = v == "1";
            else if (k == "espbox") g.esp.box = v == "1";
            else if (k == "espskel") g.esp.skeleton = v == "1";
            else if (k == "espdist") g.esp.maxDistance = std::stof(v);
            else if (k == "scale") g.uiScale = std::stof(v);
            else if (k == "alpha") g.contentAlpha = std::stof(v);
            else if (k == "accent")
            {
                float a, b, c;
                if (sscanf(v.c_str(), "%f,%f,%f", &a, &b, &c) == 3) g.accent = ImVec4(a, b, c, 1.f);
            }
        }
    }

    void reset()
    {
        g = Settings{};
    }
}