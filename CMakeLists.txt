cmake_minimum_required(VERSION 3.16)
project(ITURHFProp VERSION 14.3 LANGUAGES C
        DESCRIPTION "ITU-R P.533 HF propagation and P.372 radio noise")

include(GNUInstallDirs)
include(CTest)

get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 11)

# Export only what the headers mark as P372_API or P533_API, on every platform.
set(CMAKE_C_VISIBILITY_PRESET hidden)

# Programs and libraries go to one directory: <build>/bin (<build>/bin/<config>
# with Visual Studio).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
  # Keep the default DLL runtime (/MD): FILE* and heap memory cross the DLL
  # boundaries, which is only safe when all modules share one C runtime.
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
  add_compile_options(/W3)
else()
  add_compile_options(-Wall -Wextra)
endif()

add_library(P372 SHARED
  src/P372/InitializeNoise.c
  src/P372/MakeNoise.c
  src/P372/Noise.c
  src/P372/NoiseMemory.c)

add_library(P533 SHARED
  src/P533/Between7000kmand9000km.c
  src/P533/CalculateCPParameters.c
  src/P533/CircuitReliability.c
  src/P533/ELayerScreeningFrequency.c
  src/P533/Geometry.c
  src/P533/InitializePath.c
  src/P533/InputDump.c
  src/P533/Magfit.c
  src/P533/MedianAvailableReceiverPower.c
  src/P533/MedianSkywaveFieldStrengthLong.c
  src/P533/MedianSkywaveFieldStrengthShort.c
  src/P533/MUFBasic.c
  src/P533/MUFOperational.c
  src/P533/MUFVariability.c
  src/P533/P533.c
  src/P533/PathMemory.c
  src/P533/ReadIonParameters.c
  src/P533/ReadP1239.c
  src/P533/ReadType13.c
  src/P533/ValidatePath.c)

add_executable(ITURHFProp
  src/ITURHFProp/DumpPathData.c
  src/ITURHFProp/ITURHFProp.c
  src/ITURHFProp/ReadInputConfiguration.c
  src/ITURHFProp/Report.c
  src/ITURHFProp/ValidateITURHFP.c)

add_executable(ITURNoise src/ITURNoise/ITURNoise.c)

target_include_directories(P372 PUBLIC $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>)
target_link_libraries(P533 PUBLIC P372)
target_link_libraries(ITURHFProp PRIVATE P533)
target_link_libraries(ITURNoise PRIVATE P372)

set(targets P372 P533 ITURHFProp ITURNoise)

if(NOT WIN32)
  set_target_properties(P372 PROPERTIES OUTPUT_NAME p372)
  set_target_properties(P533 PROPERTIES OUTPUT_NAME p533)
  target_link_libraries(P372 PUBLIC m)

  # Find the libraries next to the programs, without LD_LIBRARY_PATH
  if(APPLE)
    set(origin "@loader_path")
  else()
    set(origin "$ORIGIN")
  endif()
  file(RELATIVE_PATH bin_to_lib ${CMAKE_INSTALL_FULL_BINDIR} ${CMAKE_INSTALL_FULL_LIBDIR})
  set_target_properties(P372 P533 PROPERTIES INSTALL_RPATH "${origin}")
  set_target_properties(ITURHFProp ITURNoise PROPERTIES INSTALL_RPATH "${origin}/${bin_to_lib}")
endif()

# ---- Install -----------------------------------------------------------------
install(TARGETS ${targets}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES include/Common.h include/Noise.h include/P533.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/iturhfprop)
install(DIRECTORY ITURHFProp/Data/ DESTINATION ${CMAKE_INSTALL_DATADIR}/iturhfprop/data
  FILES_MATCHING PATTERN "*.txt" PATTERN "*.bin" PATTERN "*.BIN"
  PATTERN "Antenna" EXCLUDE)
if(NOT WIN32)
  install(FILES Docs/ITURHFProp.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
endif()

# ---- Tests: run the sample inputs and compare with the reference outputs -----
if(BUILD_TESTING)
  foreach(sample IN ITEMS 1-5-85 1-5-85_01 1-8-84 164-1-78 itu_old itu_old22012020
          caracas_201805_10_31_B4 moscow_201805_10_31_B4 sydney_201805_10_31_B4)
    add_test(NAME ${sample} COMMAND ${CMAKE_COMMAND}
      -DEXE=$<TARGET_FILE:ITURHFProp> -DSAMPLE=${sample}
      -DSAMPLE_DIR=${CMAKE_SOURCE_DIR}/ITURHFProp/Bin
      -DOUT_DIR=${CMAKE_BINARY_DIR}/test-output
      -P ${CMAKE_SOURCE_DIR}/cmake/RunSample.cmake)
  endforeach()
endif()
