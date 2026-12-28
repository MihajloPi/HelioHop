#include "theme.h"

#include <algorithm>
#include <cmath>

namespace gui {
namespace {

// The colours of the modes were checked for colour-blind readers: all four
// stay different, because any two can touch on the map.
constexpr Theme kAll[kThemes] = {
    {"Light",  false,    false,
     false,    4.0f,     Backdrop::kNone,
     false,    0,        {0x8a3fd1, 0x19a3e6, 0xf28c00, 0x12823b},
     0xfafafa, 0xffffff, 0xd0d0d0,
     0xb0b0b0, 0x000000, 0x666666,
     0x4296fa, 0xc23a12, 0x141414,
     0xffffff, 0xd91e1e, 0x257de0,
     0xf0ece0, 0xcedce6, 0x141414,
     0xffcd28, 0xffffff, 0x000000,
     0xd91e1e, 0x257de0},
    {"Dark",   true,     false,
     false,    4.0f,     Backdrop::kNone,
     false,    0,        {0xa06cf0, 0x35b6f2, 0xffa630, 0x2a9a55},
     0x1b1d21, 0x2a2d33, 0x101114,
     0x44474f, 0xf2f2f2, 0x9a9da5,
     0x4296fa, 0xff8a65, 0xffffff,
     0x101010, 0xff4d4d, 0x5aaeff,
     0x596166, 0x263645, 0xe6e6e6,
     0xffcd28, 0xffffff, 0x000000,
     0xff4d4d, 0x5aaeff},
    {"Vaporwave", true,     true,
     false,       8.0f,     Backdrop::kSunset,
     false,       5,        {0x8a63ff, 0xff5fc8, 0xffc15c, 0x00a88f},
     0x1a1036,    0x2d1c58, 0x25134a,
     0x6b3fa8,    0xffe9fb, 0xb79ae0,
     0xff5fc8,    0xffa07a, 0xffffff,
     0x1a1036,    0x2af5ff, 0xff7ad5,
     0x4a2f7d,    0x1d1245, 0xffd6f5,
     0xffe066,    0x2af5ff, 0x1a1036,
     0xff3f8f,    0x2af5ff},
    {"Sci-fi", true,     true,
     true,     0.0f,     Backdrop::kStars,
     false,    6,        {0x6a5cff, 0x35d6ff, 0xff7a3c, 0xa6f56a},
     0x07131f, 0x0d2536, 0x0a1c2b,
     0x1d5a78, 0xd4f4ff, 0x6fa3b8,
     0x24c8f0, 0xff9466, 0xffffff,
     0x07131f, 0xffee33, 0x35d6ff,
     0x17394a, 0x081a28, 0x9be8ff,
     0xffb84d, 0xffffff, 0x07131f,
     0xff6a3c, 0x8dfa7a},
    {"Amber terminal",
     true,
     true,
     true,
     0.0f,
     Backdrop::kGrid,
     true,
     7,
     {0xb8452a, 0xff9d1e, 0xffe9a0, 0x2f7f86},
     0x140d04,
     0x2a1b08,
     0x1f1406,
     0x6e480f,
     0xffc766,
     0xb58236,
     0xff9d1e,
     0xff8060,
     0xfff6dc,
     0x140d04,
     0x7dff6a,
     0xffb000,
     0x3d2a10,
     0x1a1206,
     0xffd890,
     0xfff0b8,
     0xfff6dc,
     0x140d04,
     0xff5a36,
     0x7dff6a},
};

ImVec4 ToVec4(unsigned rgb, float alpha = 1.0f) {
  return ImVec4((rgb >> 16) / 255.0f, (rgb >> 8 & 255) / 255.0f,
                (rgb & 255) / 255.0f, alpha);
}

ImVec4 Mix(unsigned from, unsigned to, float amount) {
  const ImVec4 a = ToVec4(from);
  const ImVec4 b = ToVec4(to);
  return ImVec4(a.x + (b.x - a.x) * amount, a.y + (b.y - a.y) * amount,
                a.z + (b.z - a.z) * amount, 1.0f);
}

}  // namespace

const Theme& GetTheme(int theme) { return kAll[theme]; }

ImU32 ToColor32(unsigned rgb, int alpha) {
  return IM_COL32(rgb >> 16, rgb >> 8 & 255, rgb & 255, alpha);
}

void ApplyTheme(const Theme& theme, ImGuiStyle* style) {
  if (theme.dark) {
    ImGui::StyleColorsDark(style);
  } else {
    ImGui::StyleColorsLight(style);
  }
  // Letters of a fixed width need more room.
  style->FontSizeBase = theme.mono ? 14.0f : 16.0f;
  style->WindowRounding = theme.rounding;
  style->PopupRounding = theme.rounding;
  style->FrameRounding = theme.rounding;
  style->GrabRounding = theme.rounding;
  style->TabRounding = theme.rounding;
  style->FrameBorderSize = 1.0f;
  ImVec4* colors = style->Colors;
  if (!theme.own_panels) {
    colors[ImGuiCol_WindowBg] = ToVec4(theme.window);
    colors[ImGuiCol_TextDisabled] = ToVec4(theme.muted);
    if (theme.dark) colors[ImGuiCol_FrameBg] = ToVec4(theme.frame);
    return;
  }

  // Give everything that is blue in Dear ImGui the accent of the style.
  for (int i = 0; i < ImGuiCol_COUNT; ++i) {
    ImVec4& color = colors[i];
    if (color.z < color.x + .1f) continue;
    color = color.w < 1.0f ? ToVec4(theme.accent, color.w)
                           : Mix(theme.window, theme.accent, .4f);
  }
  colors[ImGuiCol_WindowBg] = ToVec4(theme.window);
  colors[ImGuiCol_Text] = ToVec4(theme.text);
  colors[ImGuiCol_TextDisabled] = ToVec4(theme.muted);
  colors[ImGuiCol_PopupBg] = Mix(theme.window, theme.frame, .5f);
  colors[ImGuiCol_Border] = ToVec4(theme.border);
  colors[ImGuiCol_FrameBg] = ToVec4(theme.frame);
  colors[ImGuiCol_FrameBgHovered] = Mix(theme.frame, theme.accent, .2f);
  colors[ImGuiCol_FrameBgActive] = Mix(theme.frame, theme.accent, .3f);
  colors[ImGuiCol_TitleBg] = ToVec4(theme.title);
  colors[ImGuiCol_TitleBgActive] = Mix(theme.title, theme.accent, .2f);
  colors[ImGuiCol_TitleBgCollapsed] = ToVec4(theme.title);
  colors[ImGuiCol_MenuBarBg] = ToVec4(theme.title);
  colors[ImGuiCol_DockingEmptyBg] = ToVec4(theme.window);
  colors[ImGuiCol_ScrollbarBg] = ToVec4(theme.window);
  colors[ImGuiCol_ScrollbarGrab] = ToVec4(theme.border);
  colors[ImGuiCol_ScrollbarGrabHovered] = Mix(theme.border, theme.accent, .4f);
  colors[ImGuiCol_ScrollbarGrabActive] = ToVec4(theme.accent);
  colors[ImGuiCol_Button] = Mix(theme.window, theme.accent, .28f);
  colors[ImGuiCol_ButtonHovered] = Mix(theme.window, theme.accent, .4f);
  colors[ImGuiCol_ButtonActive] = Mix(theme.window, theme.accent, .5f);
  colors[ImGuiCol_Header] = Mix(theme.window, theme.accent, .28f);
  colors[ImGuiCol_HeaderHovered] = Mix(theme.window, theme.accent, .4f);
  colors[ImGuiCol_HeaderActive] = Mix(theme.window, theme.accent, .5f);
  colors[ImGuiCol_CheckMark] = ToVec4(theme.accent);
  colors[ImGuiCol_CheckboxSelectedBg] = ToVec4(theme.frame);
  colors[ImGuiCol_SliderGrab] = ToVec4(theme.accent);
  colors[ImGuiCol_SliderGrabActive] = ToVec4(theme.text);
  colors[ImGuiCol_Separator] = ToVec4(theme.border);
  colors[ImGuiCol_InputTextCursor] = ToVec4(theme.text);
  colors[ImGuiCol_Tab] = ToVec4(theme.title);
  colors[ImGuiCol_TabHovered] = Mix(theme.window, theme.accent, .4f);
  colors[ImGuiCol_TabSelected] = Mix(theme.window, theme.accent, .32f);
  colors[ImGuiCol_TabSelectedOverline] = ToVec4(theme.accent);
  colors[ImGuiCol_TabDimmed] = ToVec4(theme.title);
  colors[ImGuiCol_TabDimmedSelected] = Mix(theme.window, theme.accent, .2f);
  colors[ImGuiCol_PlotHistogram] = Mix(theme.window, theme.accent, .5f);
  colors[ImGuiCol_TableHeaderBg] = Mix(theme.frame, theme.accent, .12f);
  colors[ImGuiCol_TableBorderStrong] = ToVec4(theme.border);
  colors[ImGuiCol_TableBorderLight] = ToVec4(theme.border, .5f);
}

void DrawBackdrop(const Theme& theme, ImDrawList* list, ImVec2 origin,
                  ImVec2 size, ImVec2 middle, float radius) {
  const ImVec2 end(origin.x + size.x, origin.y + size.y);
  switch (theme.backdrop) {
    case Backdrop::kNone:
      return;
    case Backdrop::kStars: {
      unsigned random = 2463534242u;  // The same stars in every frame
      const auto next = [&random] {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        return static_cast<float>(random % 10000) / 10000.0f;
      };
      for (int i = 0; i < 260; ++i) {
        const float x = origin.x + next() * size.x;
        const float y = origin.y + next() * size.y;
        const float bright = next();
        list->AddCircleFilled(
            ImVec2(x, y), .5f + bright * bright * 1.1f,
            ToColor32(theme.text, static_cast<int>(50 + bright * 170)));
      }
      break;
    }
    case Backdrop::kSunset: {
      const float horizon = origin.y + size.y * .62f;
      const ImU32 high = ToColor32(theme.window);
      const ImU32 low = ToColor32(0x8c2f8f);
      list->AddRectFilledMultiColor(origin, ImVec2(end.x, horizon), high, high,
                                    low, low);
      list->AddRectFilled(ImVec2(origin.x, horizon), end, ToColor32(0x12092b));
      const ImU32 grid = ToColor32(theme.accent, 120);
      for (int i = 1; i < 12; ++i) {
        const float t = i / 11.0f;
        const float y = horizon + (end.y - horizon) * t * t;
        list->AddLine(ImVec2(origin.x, y), ImVec2(end.x, y), grid);
      }
      const float center = origin.x + size.x / 2.0f;
      for (int i = -24; i <= 24; ++i) {
        list->AddLine(ImVec2(center + i * size.x * .03f, horizon),
                      ImVec2(center + i * size.x * .14f, end.y), grid);
      }
      list->AddLine(ImVec2(origin.x, horizon), ImVec2(end.x, horizon),
                    ToColor32(theme.accent), 2.0f);
      break;
    }
    case Backdrop::kGrid: {
      const float step = std::max(size.y / 12.0f, 8.0f);
      const ImU32 grid = ToColor32(theme.border, 80);
      for (float x = origin.x; x < end.x; x += step) {
        list->AddLine(ImVec2(x, origin.y), ImVec2(x, end.y), grid);
      }
      for (float y = origin.y; y < end.y; y += step) {
        list->AddLine(ImVec2(origin.x, y), ImVec2(end.x, y), grid);
      }
      break;
    }
  }
  // A glow around the globe
  for (int i = 1; i <= 10; ++i) {
    list->AddCircle(middle, radius + i * 1.5f,
                    ToColor32(theme.accent, 66 - 6 * i), 128, 2.0f);
  }
}

void DrawScanLines(float scale) {
  const ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImDrawList* list = ImGui::GetForegroundDrawList();
  const ImVec2 start = viewport->Pos;
  const float step = std::max(3.0f, std::round(3.0f * scale));
  for (float y = 0.0f; y < viewport->Size.y; y += step) {
    list->AddRectFilled(
        ImVec2(start.x, start.y + y),
        ImVec2(start.x + viewport->Size.x, start.y + y + step / 3.0f),
        IM_COL32(0, 0, 0, 46));
  }
}

}  // namespace gui
