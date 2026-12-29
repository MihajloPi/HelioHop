# Packages: run "cpack" in the build folder.
#   Windows: a portable .zip and an installer (needs NSIS)
#   Linux:   a .deb and a .tar.gz

file(STRINGS ${PROJECT_SOURCE_DIR}/src/p533/p533.cpp version_line
  REGEX "P533Version\\(\\) *{ *return")
string(REGEX MATCH "\"([^\"]+)\"" _ "${version_line}")
set(CPACK_PACKAGE_VERSION ${CMAKE_MATCH_1})
if(NOT CPACK_PACKAGE_VERSION)
  message(FATAL_ERROR "Can't find the version in src/p533/p533.cpp")
endif()

if(WIN32)
  set(docs_folder .)
  set(licenses_folder licenses)
else()
  set(docs_folder ${CMAKE_INSTALL_DOCDIR})
  set(licenses_folder ${docs_folder}/licenses)
endif()
install(FILES ${PROJECT_SOURCE_DIR}/README.md ${PROJECT_SOURCE_DIR}/CHANGELOG.md
  DESTINATION ${docs_folder} COMPONENT Runtime)
if(ITURHFPROP_GUI)
  FetchContent_GetProperties(imgui SOURCE_DIR imgui_folder)
  FetchContent_GetProperties(glfw SOURCE_DIR glfw_folder)
  install(FILES ${imgui_folder}/LICENSE.txt
    DESTINATION ${licenses_folder} RENAME DearImGui.txt COMPONENT Runtime)
  install(FILES ${glfw_folder}/LICENSE.md
    DESTINATION ${licenses_folder} RENAME GLFW.txt COMPONENT Runtime)
  if(UNIX AND NOT APPLE)
    install(FILES heliohop.desktop
      DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT Runtime)
    install(FILES heliohop.png
      DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
      COMPONENT Runtime)
  endif()
  install(FILES portable.txt DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT Portable EXCLUDE_FROM_ALL)
endif()

# The package has the name of the window program, when it is in it.
if(ITURHFPROP_GUI)
  set(package HelioHop)
else()
  set(package ITURHFProp)
endif()
set(CPACK_PACKAGE_NAME ${package})
set(CPACK_PACKAGE_VENDOR "MihajloPi")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Shortwave radio predictions by ITU-R P.533")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/MihajloPi/HelioHop")
set(CPACK_PACKAGE_DIRECTORY ${PROJECT_BINARY_DIR}/packages)
set(CPACK_PACKAGE_INSTALL_DIRECTORY ${package})
set(CPACK_STRIP_FILES ON)
set(CPACK_PROJECT_CONFIG_FILE ${CMAKE_CURRENT_SOURCE_DIR}/CPackOptions.cmake)
# The libraries and their headers are not in the packages.
set(CPACK_INSTALL_CMAKE_PROJECTS "${PROJECT_BINARY_DIR};ITURHFProp;Runtime;/")

if(WIN32)
  set(CPACK_GENERATOR ZIP NSIS64)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(CPACK_GENERATOR ZIP NSIS)
    set(system windows-x86)
  else()
    set(system windows-x64)
  endif()
else()
  string(TOLOWER "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}" system)
  string(REPLACE x86_64 x64 system ${system})
  set(CPACK_GENERATOR TGZ)
  if(CMAKE_SYSTEM_NAME STREQUAL Linux)
    list(APPEND CPACK_GENERATOR DEB)
  endif()
endif()
set(CPACK_PACKAGE_FILE_NAME ${package}-${CPACK_PACKAGE_VERSION}-${system})

# Windows installer
set(CPACK_NSIS_DISPLAY_NAME "${package} ${CPACK_PACKAGE_VERSION}")
set(CPACK_NSIS_PACKAGE_NAME ${package})
set(CPACK_NSIS_IGNORE_LICENSE_PAGE ON)
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_EXECUTABLES_DIRECTORY ${CMAKE_INSTALL_BINDIR})
set(CPACK_NSIS_URL_INFO_ABOUT ${CPACK_PACKAGE_HOMEPAGE_URL})
file(TO_NATIVE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/heliohop.ico icon)
string(REPLACE "\\" "\\\\" icon "${icon}")
set(CPACK_NSIS_MUI_ICON "${icon}")
set(CPACK_NSIS_MUI_UNIICON "${icon}")
if(ITURHFPROP_GUI)
  set(CPACK_PACKAGE_EXECUTABLES HelioHop HelioHop heliohop-shell "HelioHop shell")
  set(CPACK_CREATE_DESKTOP_LINKS HelioHop)
  set(CPACK_NSIS_INSTALLED_ICON_NAME ${CMAKE_INSTALL_BINDIR}/HelioHop.exe)
  set(CPACK_NSIS_MUI_FINISHPAGE_RUN HelioHop.exe)
endif()

# Debian package
string(TOLOWER ${package} debian_name)
set(CPACK_DEBIAN_PACKAGE_NAME ${debian_name})
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER
  "MihajloPi <MihajloPi@users.noreply.github.com>")
set(CPACK_DEBIAN_PACKAGE_SECTION hamradio)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
if(ITURHFPROP_GUI)
  # The name of this package up to 14.3-yt1gs.3
  set(CPACK_DEBIAN_PACKAGE_CONFLICTS iturhfprop)
  set(CPACK_DEBIAN_PACKAGE_REPLACES iturhfprop)
  # GLFW opens these while it runs, so dpkg-shlibdeps can't find them.
  set(CPACK_DEBIAN_PACKAGE_DEPENDS "libgl1, libegl1, libx11-6, libxcursor1, \
libxext6, libxi6, libxinerama1, libxrandr2, libxkbcommon0, libwayland-client0, \
libwayland-cursor0, libwayland-egl1")
  set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "curl, fonts-dejavu-core, libdecor-0-0")
endif()

include(CPack)
