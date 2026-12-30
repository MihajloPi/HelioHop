cmake_minimum_required(VERSION 3.16)
project(ITURHFProp VERSION 14.3 LANGUAGES CXX
        DESCRIPTION "ITU-R P.533 HF propagation and P.372 radio noise")

include(GNUInstallDirs)
include(CTest)

option(ITURHFPROP_GUI "Build HelioHop, the window program. Downloads Dear ImGui and GLFW" OFF)

get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Programs go to <build>/bin (<build>/bin/<config> with Visual Studio).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
  add_compile_options(/W3)
else()
  # The coefficient files are read without checking every line.
  add_compile_options(-Wall -Wextra -Wno-unused-result)
endif()

add_library(P372 STATIC
  src/p372/initialize_noise.cpp
  src/p372/make_noise.cpp
  src/p372/noise.cpp
  src/p372/noise_memory.cpp)

add_library(P533 STATIC
  src/p533/between_7000km_and_9000km.cpp
  src/p533/calculate_cp_parameters.cpp
  src/p533/circuit_reliability.cpp
  src/p533/e_layer_screening_frequency.cpp
  src/p533/geometry.cpp
  src/p533/initialize_path.cpp
  src/p533/input_dump.cpp
  src/p533/magfit.cpp
  src/p533/median_available_receiver_power.cpp
  src/p533/median_skywave_field_strength_long.cpp
  src/p533/median_skywave_field_strength_short.cpp
  src/p533/muf_basic.cpp
  src/p533/muf_operational.cpp
  src/p533/muf_variability.cpp
  src/p533/p533.cpp
  src/p533/path_memory.cpp
  src/p533/read_ion_parameters.cpp
  src/p533/read_p1239.cpp
  src/p533/read_type13.cpp
  src/p533/validate_path.cpp)

add_executable(ITURHFProp
  src/iturhfprop/dump_path_data.cpp
  src/iturhfprop/iturhfprop.cpp
  src/iturhfprop/read_input_configuration.cpp
  src/iturhfprop/report.cpp
  src/iturhfprop/validate_iturhfp.cpp)

add_executable(ITURNoise src/iturnoise/iturnoise.cpp)

target_include_directories(P372
  PUBLIC $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  PRIVATE src)
target_compile_features(P372 PUBLIC cxx_std_17)
target_include_directories(P533 PRIVATE src)
target_link_libraries(P533 PUBLIC P372)
target_link_libraries(ITURHFProp PRIVATE P533)
target_link_libraries(ITURNoise PRIVATE P372)

set_target_properties(ITURHFProp PROPERTIES OUTPUT_NAME heliohop-cli)
set_target_properties(ITURNoise PROPERTIES OUTPUT_NAME heliohop-noise)
if(NOT WIN32)
  set_target_properties(P372 PROPERTIES OUTPUT_NAME p372)
  set_target_properties(P533 PROPERTIES OUTPUT_NAME p533)
endif()

add_subdirectory(src/shell)
if(ITURHFPROP_GUI)
  add_subdirectory(src/gui)
endif()

# ---- Install -----------------------------------------------------------------
install(TARGETS P372 P533 ITURHFProp ITURNoise
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT Runtime
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT Development)
install(FILES include/common.h include/noise.h include/p533.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iturhfprop COMPONENT Development)
install(DIRECTORY ITURHFProp/Data/ DESTINATION ${CMAKE_INSTALL_DATADIR}/iturhfprop/data
  COMPONENT Runtime
  FILES_MATCHING PATTERN "*.txt" PATTERN "*.bin" PATTERN "*.BIN"
  PATTERN "Antenna" EXCLUDE
  PATTERN "GroundConductivity" EXCLUDE)
if(NOT WIN32)
  install(FILES docs/heliohop-cli.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1
    COMPONENT Runtime)
endif()
add_subdirectory(packaging)

# ---- Tests: run the sample inputs and compare with the reference outputs -----
if(BUILD_TESTING)
  foreach(sample IN ITEMS 1-5-85 1-5-85_01 1-8-84 164-1-78 itu_old itu_old22012020
          caracas_201805_10_31_B4 moscow_201805_10_31_B4 sydney_201805_10_31_B4)
    add_test(NAME ${sample} COMMAND ${CMAKE_COMMAND}
      -DEXE=$<TARGET_FILE:ITURHFProp> -DSAMPLE=${sample}
      -DSAMPLE_DIR=${PROJECT_SOURCE_DIR}/ITURHFProp/Bin
      -DOUT_DIR=${CMAKE_BINARY_DIR}/test-output
      -P ${PROJECT_SOURCE_DIR}/cmake/RunSample.cmake)
  endforeach()
  # The shell program, with fixed settings and without a download
  set(shell $<TARGET_FILE:HelioHopShell> --fresh
    --data ${PROJECT_SOURCE_DIR}/ITURHFProp/Data
    "tx KN03xh" "rx IO91wm" "date 2027-01-15" "time 12:00" "sunspots 49")
  add_test(NAME shell_results COMMAND ${shell}
    "bands 40 20 bc31" hour table "day 20" "hops 20" "map 20 modes")
  set_tests_properties(shell_results PROPERTIES PASS_REGULAR_EXPRESSION
    "20 m +85% +22 dB.*2F2.*T transmitter")
  add_test(NAME shell_mistake COMMAND ${shell} "bands 99")
  set_tests_properties(shell_mistake PROPERTIES WILL_FAIL TRUE)
endif()
