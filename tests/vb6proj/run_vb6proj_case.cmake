# Runs vb6proj (tools/vb6proj, ADR-0014) on the fixtures and compares what it
# prints with the expected text.
# Usage: cmake -DWFC=<wfc> -DTOOL=<vb6proj.vbp> -DCASE=<name.args>
#   -DEXPECTED=<file> -DFIXTURES=<dir> [-DWORK=<dir>] -P run_vb6proj_case.cmake
# CASE holds the arguments, one per line; @FIXTURES@ stands for the fixture
# folder. Without WORK the project runs through wfc (`wfc vb6proj.vbp --
# ...`); with WORK it is built there first (`wfc build`) and the program runs
# on its own.
file(STRINGS "${CASE}" lines)
set(arguments "")
foreach(line IN LISTS lines)
  string(REPLACE "@FIXTURES@" "${FIXTURES}" line "${line}")
  list(APPEND arguments "${line}")
endforeach()
if(DEFINED WORK)
  file(MAKE_DIRECTORY "${WORK}")
  execute_process(
    COMMAND "${WFC}" build "${TOOL}" -o "${WORK}/vb6proj.exe"
    OUTPUT_VARIABLE built
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
  )
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "wfc build exited with ${result}: ${built}${errors}")
  endif()
  set(command "${WORK}/vb6proj.exe" ${arguments})
else()
  set(command "${WFC}" "${TOOL}" -- ${arguments})
endif()
execute_process(
  COMMAND ${command}
  OUTPUT_VARIABLE actual
  ERROR_VARIABLE errors
  RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "vb6proj exited with ${result}: ${errors}")
endif()
file(READ "${EXPECTED}" expected)
string(REPLACE "\r\n" "\n" actual "${actual}")
string(REPLACE "\r\n" "\n" expected "${expected}")
string(STRIP "${actual}" actual)
string(STRIP "${expected}" expected)
if(NOT actual STREQUAL expected)
  message(
    FATAL_ERROR
    "output mismatch\n--- expected ---\n${expected}\n--- actual ---\n${actual}"
  )
endif()
