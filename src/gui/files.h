#ifndef ITURHFPROP_GUI_FILES_H_
#define ITURHFPROP_GUI_FILES_H_

#include <filesystem>
#include <string>

namespace gui {

// Returns the folder of the program. The command line may hold only its name.
std::filesystem::path ProgramFolder(const char* program);

// Looks for the coefficient files near the program, then in the source folder.
// Returns the folder with a slash at the end, or an empty string.
std::string FindData(std::filesystem::path folder);

// Returns the settings file, or an empty string. It is in the folder of the
// user, or next to a portable program.
std::string FindSettings(const std::filesystem::path& program_folder);

// Returns the file for ITU's map of the ground, next to the settings.
std::string FindGroundMap(const std::string& settings);

// Returns the folder for NOAA's files, next to the settings.
std::string FindSpaceWeather(const std::string& settings);

}  // namespace gui

#endif  // ITURHFPROP_GUI_FILES_H_
