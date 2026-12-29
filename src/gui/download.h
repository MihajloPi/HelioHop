#ifndef ITURHFPROP_GUI_DOWNLOAD_H_
#define ITURHFPROP_GUI_DOWNLOAD_H_

#include <atomic>
#include <string>

namespace gui {

// Downloads a file with the program curl, which is part of Windows and macOS
// and common on Linux. Returns its exit code, -1 if it can't start or -2 if it
// was cancelled. `url` must not contain quotes.
int RunCurl(const std::string& url, const std::string& path, int most_seconds,
            const std::atomic<bool>& cancelled);

}  // namespace gui

#endif  // ITURHFPROP_GUI_DOWNLOAD_H_
