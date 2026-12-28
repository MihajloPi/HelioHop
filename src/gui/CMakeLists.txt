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

add_executable(ITURHFPropGUI WIN32
  antennas.cpp
  app.cpp
  coastlines.cpp
  engine.cpp
  ground.cpp
  ionosphere.cpp
  main.cpp
  map_view.cpp
  metric.cpp
  place.cpp
  profile_view.cpp
  texture.cpp
  theme.cpp)
target_compile_definitions(ITURHFPropGUI PRIVATE
  GUI_SOURCE_DATA="${PROJECT_SOURCE_DIR}/ITURHFProp/Data"
  GUI_INSTALLED_DATA="${CMAKE_INSTALL_FULL_DATADIR}/iturhfprop/data")
target_link_libraries(ITURHFPropGUI PRIVATE P533 imgui Threads::Threads)
if(MSVC)
  target_sources(ITURHFPropGUI PRIVATE
    ${PROJECT_SOURCE_DIR}/packaging/iturhfprop.manifest
    ${PROJECT_SOURCE_DIR}/packaging/iturhfprop.rc)
  target_compile_options(ITURHFPropGUI PRIVATE /utf-8)
  target_link_options(ITURHFPropGUI PRIVATE /ENTRY:mainCRTStartup)
endif()
install(TARGETS ITURHFPropGUI
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Runtime)
