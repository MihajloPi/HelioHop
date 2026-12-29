# The parts of HelioHop without a window, which both programs use
find_package(Threads REQUIRED)
set(gui ${PROJECT_SOURCE_DIR}/src/gui)
add_library(HelioHopCore STATIC
  ${gui}/antennas.cpp
  ${gui}/choices.cpp
  ${gui}/coastlines.cpp
  ${gui}/download.cpp
  ${gui}/engine.cpp
  ${gui}/files.cpp
  ${gui}/ground.cpp
  ${gui}/ionosphere.cpp
  ${gui}/place.cpp
  ${gui}/sky.cpp
  ${gui}/space_weather.cpp
  ${gui}/values.cpp)
target_compile_definitions(HelioHopCore PRIVATE
  HELIOHOP_SOURCE_DATA="${PROJECT_SOURCE_DIR}/ITURHFProp/Data"
  HELIOHOP_INSTALLED_DATA="${CMAKE_INSTALL_FULL_DATADIR}/iturhfprop/data")
target_include_directories(HelioHopCore PUBLIC ${gui})
target_link_libraries(HelioHopCore PUBLIC P533 Threads::Threads)

add_executable(HelioHopShell
  main.cpp
  picture.cpp
  shell.cpp
  terminal.cpp)
set_target_properties(HelioHopShell PROPERTIES OUTPUT_NAME heliohop-shell)
target_link_libraries(HelioHopShell PRIVATE HelioHopCore)
if(MSVC)
  target_compile_options(HelioHopCore PRIVATE /utf-8)
  target_compile_options(HelioHopShell PRIVATE /utf-8)
endif()
install(TARGETS HelioHopShell
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Runtime)
