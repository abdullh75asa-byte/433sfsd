#include "../pch.h"
#include "widgets.hpp"
#include "theme.hpp"

namespace ui
{
    static void RowBegin()
    {
        ImGui::PushID((int)ImGui::GetCursorScreenPos().y);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x, h = theme::U(2.72f);

        ImGui::InvisibleButton("##row", ImVec2(w, h));
        const bool hovered = ImGui::IsItemHovered();
        if (hovered) dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(145, 145, 145, 51));

        ImGui::SetCursorScreenPos(ImVec2(p.x + theme::U(0.55f), p.y + theme::U(0.48f)));
    }

    static void RowEnd()
    {
        ImGui::PopID();
        ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y + theme::U(0.4f)));
    }

    bool Toggle(const char* label, bool* value)
    {
        RowBegin();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 start = ImGui::GetCursorScreenPos();
        ImGui::TextUnformatted(label);

        const float w = theme::U(3.45f), h = theme::U(1.65f), knob = theme::U(1.28f);
        const ImVec2 p(start.x + ImGui::GetContentRegionAvail().x - w - theme::U(0.85f), start.y - theme::U(0.1f));

        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(85, 85, 85, 255), h * 0.5f);

        const float t = *value ? 1.f : 0.f;
        const ImVec2 kp(p.x + theme::U(0.17f) + t * (w - knob - theme::U(0.34f)), p.y + (h - knob) * 0.5f);
        dl->AddCircleFilled(ImVec2(kp.x + knob * 0.5f, kp.y + knob * 0.5f), knob * 0.5f,
            *value ? theme::accent() : IM_COL32(255, 255, 255, 255));

        const bool clicked = ImGui::IsItemClicked();
        if (clicked) *value = !*value;
        RowEnd();
        return clicked;
    }

    bool Slider(const char* label, float* value, float min, float max, const char* suffix)
    {
        RowBegin();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 start = ImGui::GetCursorScreenPos();
        ImGui::TextUnformatted(label);

        char buf[64]; snprintf(buf, sizeof buf, "%.1f%s", *value, suffix);

        const float tw = theme::U(6.5f), th = theme::U(0.24f);
        const ImVec2 p(start.x + ImGui::GetContentRegionAvail().x - tw - theme::U(3.4f), start.y + theme::U(0.6f));

        dl->AddRectFilled(p, ImVec2(p.x + tw, p.y + th), IM_COL32(46, 46, 46, 255), th);
        const float pct = (*value - min) / (max - min);
        dl->AddRectFilled(p, ImVec2(p.x + tw * pct, p.y + th), IM_COL32(255, 255, 255, 255), th);
        dl->AddCircleFilled(ImVec2(p.x + tw * pct, p.y + th * 0.5f), theme::U(0.32f), IM_COL32(255, 255, 255, 255));

        ImGui::SetCursorScreenPos(ImVec2(p.x + tw + theme::U(0.4f), start.y));
        ImGui::TextUnformatted(buf);

        ImGui::SetCursorScreenPos(p);
        ImGui::InvisibleButton("##sl", ImVec2(tw, theme::U(1.6f)));

        bool changed = false;
        if (ImGui::IsItemActive())
        {
            float t = (ImGui::GetIO().MousePos.x - p.x) / tw;
            *value = min + std::clamp(t, 0.f, 1.f) * (max - min);
            changed = true;
        }
        RowEnd();
        return changed;
    }

    bool Button(const char* label)
    {
        RowBegin();
        ImGui::TextUnformatted(label);
        const bool clicked = ImGui::IsItemClicked();
        RowEnd();
        return clicked;
    }

    void Separator(const char* label)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x, cy = p.y + theme::U(1.1f);
        const ImVec2 ts = ImGui::CalcTextSize(label);
        const float tx = p.x + (w - ts.x) * 0.5f;

        dl->AddLine(ImVec2(p.x + theme::U(1.15f), cy), ImVec2(tx - theme::U(0.55f), cy), IM_COL32(255, 255, 255, 230), 1.f);
        dl->AddLine(ImVec2(tx + ts.x + theme::U(0.55f), cy), ImVec2(p.x + w - theme::U(1.15f), cy), IM_COL32(255, 255, 255, 230), 1.f);

        ImGui::SetCursorScreenPos(ImVec2(tx, p.y + theme::U(0.55f)));
        ImGui::TextUnformatted(label);
        ImGui::SetCursorScreenPos(ImVec2(p.x, cy + theme::U(0.6f)));
    }

    bool Scroll(const char* label, const char** items, int count, int* index)
    {
        RowBegin();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - theme::U(6.5f));
        ImGui::TextColored(ImVec4(1, 1, 1, 0.75f), "<  %s  >", items[*index]);
        const bool changed = ImGui::IsItemClicked();
        if (changed) *index = (*index + (ImGui::GetIO().KeyShift ? -1 : 1) + count) % count;
        RowEnd();
        return changed;
    }

    void SectionTitle(const char* label)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x, h = theme::U(2.72f);

        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(0, 0, 0, 255));
        const ImVec2 ts = ImGui::CalcTextSize(label);
        dl->AddText(ImVec2(p.x + (w - ts.x) * 0.5f, p.y + (h - ts.y) * 0.5f), IM_COL32(255, 255, 255, 255), label);
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
    }

    void Footer(const char* brand, int page, int total)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x, h = theme::U(2.35f);

        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(0, 0, 0, 235), theme::U(0.85f));
        dl->AddText(ImVec2(p.x + theme::U(0.7f), p.y + theme::U(0.7f)), IM_COL32(255, 255, 255, 255), brand);

        char pg[32]; snprintf(pg, sizeof pg, "%d / %d", page, total);
        const ImVec2 ts = ImGui::CalcTextSize(pg);
        dl->AddText(ImVec2(p.x + w - ts.x - theme::U(0.85f), p.y + theme::U(0.7f)), IM_COL32(255, 255, 255, 255), pg);

        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
    }
}