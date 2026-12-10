#pragma once
#include "../pch.h"

namespace ui
{
    bool Toggle(const char* label, bool* value);
    bool Slider(const char* label, float* value, float min, float max, const char* suffix = "");
    bool Button(const char* label);
    void Separator(const char* label);
    bool Scroll(const char* label, const char** items, int count, int* index);
    void SectionTitle(const char* label);
    void Footer(const char* brand, int page, int total);
}