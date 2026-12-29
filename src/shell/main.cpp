// heliohop-shell - HF predictions in a terminal.
//
//   heliohop-shell [--data FOLDER] [--settings FILE] [--fresh] [COMMAND]...
//
// Without a command, it asks for commands until "quit" and keeps the settings.
// Each COMMAND is one argument, for example:
//   heliohop-shell "tx KN03xh" "rx IO91wm" hour
// Commands also come from a pipe or a file: heliohop-shell < commands.txt

#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "files.h"
#include "shell.h"
#include "terminal.h"

namespace {

namespace fs = std::filesystem;

constexpr const char* kUsage =
    "Usage: heliohop-shell [--data FOLDER] [--settings FILE] [--fresh] "
    "[COMMAND]...\n"
    "\n"
    "Without a command, the program asks for commands and keeps the settings.\n"
    "Each command is one argument: heliohop-shell \"tx KN03xh\" \"rx IO91wm\" "
    "hour\n"
    "\n"
    "  --data FOLDER    The folder with the coefficient files\n"
    "  --settings FILE  Another settings file\n"
    "  --fresh          Starts with the defaults, for scripts\n"
    "\n"
    "Commands:\n";

}  // namespace

int main(int argc, char* argv[]) {
  std::string data;
  std::string settings;
  bool fresh = false;
  bool help = false;
  std::vector<std::string> commands;
  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--fresh") {
      fresh = true;
    } else if (argument == "--help" || argument == "-h") {
      help = true;
    } else if ((argument == "--data" || argument == "--settings") &&
               i + 1 < argc) {
      (argument == "--data" ? data : settings) = argv[++i];
    } else if (argument.rfind("-", 0) == 0) {
      std::fputs(kUsage, stderr);
      std::fprintf(stderr, "  (see --help)\n");
      return 2;
    } else {
      commands.push_back(argument);
    }
  }
  const fs::path folder = gui::ProgramFolder(argv[0]);
  if (data.empty()) {
    data = gui::FindData(folder);
  } else if (data.back() != '/' && data.back() != '\\') {
    data += '/';
  }
  // The files from NOAA and ITU are those of the window program.
  const std::string shared = gui::FindSettings(folder);
  if (settings.empty() && !shared.empty()) {
    settings = (fs::path(shared).parent_path() / "shell.txt").string();
  }

  shell::Terminal terminal;
  shell::Shell shell(&terminal, data, gui::FindGroundMap(shared),
                     gui::FindSpaceWeather(shared));
  if (help) {
    std::fputs(kUsage, stdout);
    shell.Run("help");
    return 0;
  }
  std::error_code error;
  const bool known = !settings.empty() && fs::exists(settings, error);
  if (known && !fresh && !shell.Load(settings)) {
    std::fprintf(stderr, "Some lines of %s were skipped.\n", settings.c_str());
  }
  if (!commands.empty()) {
    for (const std::string& command : commands) {
      if (!shell.Run(command)) return 1;
      if (shell.finished()) break;
    }
    return 0;
  }

  // A script stops at the first mistake. A person can try again.
  const bool typed = terminal.typed();
  if (typed) {
    std::puts("HelioHop shell: HF predictions by ITU-R P.533");
    if (known && !fresh) {
      std::puts("Write help for the commands.");
    } else {
      std::puts("Write setup to begin, or help for the commands.");
    }
  }
  while (!shell.finished()) {
    if (typed) {
      std::fputs("heliohop> ", stdout);
      std::fflush(stdout);
    }
    std::string line;
    if (!std::getline(std::cin, line)) {
      if (typed) std::puts("");
      break;
    }
    if (!shell.Run(line) && !typed) return 1;
  }
  if (typed && !settings.empty() && !shell.Save(settings)) {
    std::fprintf(stderr, "Can't write %s\n", settings.c_str());
    return 1;
  }
  return 0;
}
