include(FetchContent)

# Fixed versions, so that every build uses the same code.
FetchContent_Declare(imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG 144727fad6ded3055d388dadc4072c9c25ee1891)  # v1.93.1-docking
FetchContent_Declare(glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG d9d6f0f1f967807ffade6598ea9a631ebaf37a56)  # 3.5.1
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(imgui glfw)
find_package(Threads REQUIRED)

add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp)
target_include_directories(imgui SYSTEM PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
  ${imgui_SOURCE_DIR}/misc/cpp)
target_link_libraries(imgui PUBLIC glfw ${CMAKE_DL_LIBS})

# For the splash screen: one file to read a .jpg, and the picture as C++.
set(generated ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(DOWNLOAD
  https://raw.githubusercontent.com/nothings/stb/21866938dc8288aec83f31bb02e655a0d3847cd7/stb_image.h
  ${generated}/stb/stb_image.h
  EXPECTED_HASH SHA256=dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020)
set(splash ${PROJECT_SOURCE_DIR}/packaging/splash.jpg)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${splash})
file(READ ${splash} bytes HEX)
string(REGEX REPLACE "(................................)" "\\1\n" bytes "${bytes}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
file(CONFIGURE OUTPUT ${generated}/splash_picture.h CONTENT
"// Made by CMake from packaging/splash.jpg
constexpr unsigned char kSplashPicture[] = {
${bytes}};
")

add_executable(HelioHop WIN32
  antennas.cpp
  app.cpp
  calendar.cpp
  coastlines.cpp
  download.cpp
  engine.cpp
  ground.cpp
  ionosphere.cpp
  main.cpp
  map_view.cpp
  metric.cpp
  place.cpp
  profile_view.cpp
  sky.cpp
  space_weather.cpp
  splash.cpp
  texture.cpp
  theme.cpp)
target_compile_definitions(HelioHop PRIVATE
  GUI_SOURCE_DATA="${PROJECT_SOURCE_DIR}/ITURHFProp/Data"
  GUI_INSTALLED_DATA="${CMAKE_INSTALL_FULL_DATADIR}/iturhfprop/data")
target_include_directories(HelioHop PRIVATE ${generated})
target_include_directories(HelioHop SYSTEM PRIVATE ${generated}/stb)
target_link_libraries(HelioHop PRIVATE P533 imgui Threads::Threads)
if(MSVC)
  target_sources(HelioHop PRIVATE
    ${PROJECT_SOURCE_DIR}/packaging/heliohop.manifest
    ${PROJECT_SOURCE_DIR}/packaging/heliohop.rc)
  target_compile_options(HelioHop PRIVATE /utf-8)
  target_link_options(HelioHop PRIVATE /ENTRY:mainCRTStartup)
endif()
install(TARGETS HelioHop
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Runtime)
