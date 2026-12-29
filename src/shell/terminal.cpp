#include "terminal.h"

#include <cstdio>
#include <cstdlib>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace shell {

Terminal::Terminal() {
  const char* off = std::getenv("NO_COLOR");  // https://no-color.org
  const bool wanted = off == nullptr || *off == '\0';
#if defined(_WIN32)
  input_ = _isatty(_fileno(stdin)) != 0;
  const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD mode = 0;
  output_ = GetConsoleMode(out, &mode) != 0;
  if (!output_) return;
  old_mode_ = mode;
  old_page_ = GetConsoleOutputCP();
  SetConsoleOutputCP(CP_UTF8);
  colors_ =
      SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0 &&
      wanted;
#else
  input_ = isatty(STDIN_FILENO) != 0;
  output_ = isatty(STDOUT_FILENO) != 0;
  const char* term = std::getenv("TERM");
  colors_ = output_ && wanted && term != nullptr && std::string(term) != "dumb";
#endif
}

Terminal::~Terminal() {
#if defined(_WIN32)
  if (!output_) return;
  std::fflush(stdout);
  SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), old_mode_);
  SetConsoleOutputCP(old_page_);
#endif
}

int Terminal::Columns() const {
  constexpr int kDefault = 120;
  if (!output_) return kDefault;
#if defined(_WIN32)
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
    return kDefault;
  }
  return info.srWindow.Right - info.srWindow.Left + 1;
#else
  winsize size = {};
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) != 0 || size.ws_col == 0) {
    return kDefault;
  }
  return size.ws_col;
#endif
}

std::string Terminal::On(unsigned rgb, const std::string& text) const {
  if (!colors_) return text;
  const int r = rgb >> 16 & 255;
  const int g = rgb >> 8 & 255;
  const int b = rgb & 255;
  char start[64];
  std::snprintf(
      start, sizeof(start), "\x1b[48;2;%d;%d;%dm\x1b[%sm", r, g, b,
      3 * r + 6 * g + b > 1300 ? "38;2;20;20;20" : "38;2;255;255;255");
  return start + text + "\x1b[0m";
}

std::string Terminal::Bold(const std::string& text) const {
  return colors_ ? "\x1b[1m" + text + "\x1b[0m" : text;
}

std::string Terminal::Dim(const std::string& text) const {
  return colors_ ? "\x1b[90m" + text + "\x1b[0m" : text;
}

}  // namespace shell
