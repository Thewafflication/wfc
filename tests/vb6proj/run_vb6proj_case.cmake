# Runs vb6proj (tools/vb6proj, ADR-0014) on the fixtures and compares what it
# prints with the expected text.
# Usage: cmake -DWFC=<wfc> -DTOOL=<vb6proj.vbp> -DCASE=<name.args|name.steps>
#   -DEXPECTED=<file> -DFIXTURES=<dir> [-DWORK=<dir>] [-DSCRATCH=<dir>]
#   [-DACTUAL=<file>] -P run_vb6proj_case.cmake
# A .args case holds the arguments of one run, one per line; @FIXTURES@
# stands for the fixture folder. Without WORK the project runs through wfc
# (`wfc vb6proj.vbp -- ...`); with WORK it is built there first (`wfc build`)
# and the program runs on its own.
# A .steps case edits a fresh copy of the fixtures in SCRATCH (@WORK@): each
# line is one run's command line ("quotes" group words), or
# `same <file>`, which checks that the copy of <file> is still byte for byte
# the fixture. The output of all runs is compared.
# ACTUAL, when given, receives the output (to write a new expected file).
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
  set(program "${WORK}/vb6proj.exe")
else()
  set(program "${WFC}" "${TOOL}" --)
endif()

# Runs the tool with the arguments and appends what it prints to `actual`.
macro(run_tool)
  execute_process(
    COMMAND ${program} ${ARGN}
    OUTPUT_VARIABLE printed
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
  )
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "vb6proj exited with ${result}: ${errors}")
  endif()
  string(APPEND actual "${printed}")
endmacro()

set(actual "")
if(CASE MATCHES "\\.steps$")
  file(REMOVE_RECURSE "${SCRATCH}")
  file(COPY "${FIXTURES}/" DESTINATION "${SCRATCH}")
  file(STRINGS "${CASE}" lines)
  foreach(line IN LISTS lines)
    if(line MATCHES "^same (.+)$")
      set(name "${CMAKE_MATCH_1}")
      file(SHA256 "${FIXTURES}/${name}" original)
      file(SHA256 "${SCRATCH}/${name}" copy)
      if(NOT original STREQUAL copy)
        message(FATAL_ERROR "${name} is not byte for byte the fixture")
      endif()
      string(APPEND actual "same ${name}\n")
    elseif(NOT line STREQUAL "")
      string(REPLACE "@WORK@" "${SCRATCH}" line "${line}")
      separate_arguments(words UNIX_COMMAND "${line}")
      run_tool(${words})
    endif()
  endforeach()
else()
  file(STRINGS "${CASE}" lines)
  set(arguments "")
  foreach(line IN LISTS lines)
    string(REPLACE "@FIXTURES@" "${FIXTURES}" line "${line}")
    list(APPEND arguments "${line}")
  endforeach()
  run_tool(${arguments})
endif()

if(DEFINED ACTUAL)
  file(WRITE "${ACTUAL}" "${actual}")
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
