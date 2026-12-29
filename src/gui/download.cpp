#include "download.h"

#include <chrono>
#include <filesystem>
#include <thread>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace gui {

int RunCurl(const std::string& url, const std::string& path, int most_seconds,
            const std::atomic<bool>& cancelled) {
  const std::string seconds = std::to_string(most_seconds);
#if defined(_WIN32)
  wchar_t folder[MAX_PATH];
  if (GetSystemDirectoryW(folder, MAX_PATH) == 0) return -1;
  const std::wstring program = std::wstring(folder) + L"\\curl.exe";
  std::wstring command =
      L"\"" + program + L"\" -f -s -L --proto =https --max-time " +
      std::wstring(seconds.begin(), seconds.end()) + L" -o \"" +
      std::filesystem::path(path).wstring() + L"\" \"" +
      std::wstring(url.begin(), url.end()) + L"\"";
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE,
                      CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
    return -1;
  }
  DWORD code = 0;
  bool stopped = false;
  while (WaitForSingleObject(process.hProcess, 100) == WAIT_TIMEOUT) {
    if (cancelled && !stopped) {
      TerminateProcess(process.hProcess, 1);
      stopped = true;
    }
  }
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return stopped ? -2 : static_cast<int>(code);
#else
  const char* arguments[] = {
      "curl",    "-f",         "-s",         "-L",
      "--proto", "=https",     "--max-time", seconds.c_str(),
      "-o",      path.c_str(), url.c_str(),  nullptr};
  pid_t process = 0;
  if (posix_spawnp(&process, "curl", nullptr, nullptr,
                   const_cast<char* const*>(arguments), environ) != 0) {
    return -1;
  }
  int status = 0;
  bool stopped = false;
  while (waitpid(process, &status, WNOHANG) == 0) {
    if (cancelled && !stopped) {
      kill(process, SIGTERM);
      stopped = true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  if (stopped) return -2;
  // A shell reports a missing program as 127.
  if (!WIFEXITED(status) || WEXITSTATUS(status) == 127) return -1;
  return WEXITSTATUS(status);
#endif
}

}  // namespace gui
