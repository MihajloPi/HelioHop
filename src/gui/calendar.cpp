#include "calendar.h"

#include <algorithm>
#include <cstdio>

#include "imgui.h"
#include "sky.h"

namespace gui {

bool DateButton(const char* id, int* days, int today, float width) {
  bool chosen = false;
  ImGui::PushID(id);
  ImGuiStorage* storage = ImGui::GetStateStorage();
  const ImGuiID shown_id = ImGui::GetID("month");  // The month in the calendar
  if (ImGui::Button(FormatDate(*days).c_str(), ImVec2(width, 0.0f))) {
    const Date date = ToDate(*days);
    storage->SetInt(shown_id, date.year * 12 + date.month);
    ImGui::OpenPopup("calendar");
  }
  const ImVec2 low = ImGui::GetItemRectMin();
  ImGui::SetItemTooltip("Open the calendar");
  ImGui::SetNextWindowPos(ImVec2(low.x, ImGui::GetItemRectMax().y),
                          ImGuiCond_Appearing);
  // The popup has its own storage, so keep that of the window.
  if (ImGui::BeginPopup("calendar")) {
    int shown = storage->GetInt(shown_id);
    const float font = ImGui::GetFontSize();
    const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
    const ImVec2 cell(font * 2.1f, font * 1.7f);
    const float across = 7.0f * cell.x + 6.0f * gap;
    const float arrow = ImGui::GetFrameHeight();

    if (ImGui::ArrowButton("##before", ImGuiDir_Left)) --shown;
    ImGui::SameLine(0.0f, gap);
    int month = shown % 12;
    int year = shown / 12;
    const float rest = across - 2.0f * arrow - 3.0f * gap;
    ImGui::SetNextItemWidth(rest * .6f);
    if (ImGui::BeginCombo("##month", MonthName(month),
                          ImGuiComboFlags_HeightLargest)) {
      for (int i = 0; i < 12; ++i) {
        if (ImGui::Selectable(MonthName(i), i == month)) shown += i - month;
      }
      ImGui::EndCombo();
    }
    ImGui::SameLine(0.0f, gap);
    ImGui::SetNextItemWidth(rest * .4f);
    ImGui::InputInt("##year", &year, 0);
    if (ImGui::IsItemDeactivatedAfterEdit()) shown = year * 12 + shown % 12;
    ImGui::SameLine(0.0f, gap);
    if (ImGui::ArrowButton("##after", ImGuiDir_Right)) ++shown;
    shown = std::clamp(shown, kFirstYear * 12, kLastYear * 12 + 11);
    storage->SetInt(shown_id, shown);

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
    const float left = ImGui::GetCursorPosX();
    constexpr const char* kDays[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    for (int i = 0; i < 7; ++i) {
      if (i > 0) ImGui::SameLine();
      ImGui::SetCursorPosX(left + i * (cell.x + gap) +
                           (cell.x - ImGui::CalcTextSize(kDays[i]).x) * .5f);
      ImGui::TextDisabled("%s", kDays[i]);
    }
    const int first = ToDays({shown / 12, shown % 12, 1});
    const int count = DaysInMonth(shown / 12, shown % 12);
    for (int i = 0; i < count; ++i) {
      const int column = Weekday(first + i);
      if (i > 0 && column > 0) ImGui::SameLine();
      ImGui::SetCursorPosX(left + column * (cell.x + gap));
      char name[8];
      std::snprintf(name, sizeof(name), "%d", i + 1);
      const bool selected = first + i == *days;
      ImGui::PushStyleColor(
          ImGuiCol_Button, selected
                               ? ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive)
                               : ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
      if (ImGui::Button(name, cell)) {
        chosen = !selected;
        *days = first + i;
        ImGui::CloseCurrentPopup();
      }
      ImGui::PopStyleColor();
      if (first + i == today) {
        ImGui::GetWindowDrawList()->AddRect(
            ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
            ImGui::GetColorU32(ImGuiCol_CheckMark),
            ImGui::GetStyle().FrameRounding, 0, font * .1f);
      }
    }
    ImGui::PopStyleVar();
    ImGui::Spacing();
    if (ImGui::Button("Today", ImVec2(across, 0.0f))) {
      chosen = today != *days;
      *days = today;
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }
  ImGui::PopID();
  return chosen;
}

}  // namespace gui
