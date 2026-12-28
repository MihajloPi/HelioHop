# Run one sample input and compare the result with its reference output,
# ignoring the lines that hold versions, build dates and the run time.
file(MAKE_DIRECTORY ${OUT_DIR})
set(out ${OUT_DIR}/${SAMPLE}.out)
file(REMOVE ${out})

execute_process(COMMAND ${EXE} ${SAMPLE}.in ${out}
  WORKING_DIRECTORY ${SAMPLE_DIR} RESULT_VARIABLE rc OUTPUT_VARIABLE log ERROR_VARIABLE log)
if(NOT rc EQUAL 0 OR NOT EXISTS ${out})
  message(FATAL_ERROR "heliohop-cli failed (${rc}):\n${log}")
endif()

function(normalized file var)
  file(READ ${file} text)
  string(REPLACE "\r" "" text "${text}")
  string(REGEX REPLACE "[^\n]*(Ver |Version|Analysis Prepared|Compile)[^\n]*\n" "" text "${text}")
  set(${var} "${text}" PARENT_SCOPE)
endfunction()

normalized(${out} actual)
normalized(${SAMPLE_DIR}/${SAMPLE}.out expected)
if(actual STREQUAL "" OR NOT actual STREQUAL expected)
  message(FATAL_ERROR "${out} differs from ${SAMPLE_DIR}/${SAMPLE}.out")
endif()
