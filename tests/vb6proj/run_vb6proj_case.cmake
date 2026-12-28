# Runs vb6proj (tools/vb6proj, ADR-0014) on the fixtures and compares what it
# prints with the expected text.
# Usage: cmake -DWFC=<wfc> -DTOOL=<vb6proj.vbp> -DCASE=<name.args|name.steps>
#   -DEXPECTED=<file> -DFIXTURES=<dir> [-DWORK=<dir>] [-DSCRATCH=<dir>]
#   [-DPROGRAM=<packaged exe>] [-DACTUAL=<file>] -P run_vb6proj_case.cmake
# A .args case holds the arguments of one run, one per line; @FIXTURES@
# stands for the fixture folder. Without WORK the project runs through wfc
# (`wfc vb6proj.vbp -- ...`); with WORK it is built there first (`wfc build`)
# and the program runs on its own.
# A .steps case edits a fresh copy of the fixtures in SCRATCH (@WORK@): each
# line is one run's command line ("quotes" group words), or
# `same <file>`, which checks that the copy of <file> is still byte for byte
# the fixture. The output of all runs is compared.
# A .ui case drives the forms program (FORM_PROJECT, or vb6projw.vbp
# beside TOOL) with a
# wfc UI script on a fresh copy of the fixtures (@WORK@); its `same <file>`
# lines are checked after the run.
# ACTUAL, when given, receives the output (to write a new expected file).
if(DEFINED PROGRAM)
  set(program "${PROGRAM}")
elseif(DEFINED WORK)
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
function(run_tool)
  execute_process(
    COMMAND ${program} ${ARGN}
    TIMEOUT 60
    OUTPUT_VARIABLE printed
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
  )
  if(NOT result STREQUAL "0")
    message(FATAL_ERROR "vb6proj exited with ${result}: ${errors}")
  endif()
  set(actual "${actual}${printed}" PARENT_SCOPE)
endfunction()

set(actual "")
if(CASE MATCHES "\\.ui$")
  file(REMOVE_RECURSE "${SCRATCH}")
  file(COPY "${FIXTURES}/" DESTINATION "${SCRATCH}")
  file(STRINGS "${CASE}" lines)
  set(script "")
  set(checks "")
  foreach(line IN LISTS lines)
    if(line MATCHES "^same (.+)$")
      list(APPEND checks "${CMAKE_MATCH_1}")
    else()
      string(REPLACE [[@WORK@]] "${SCRATCH}" line "${line}")
      string(APPEND script "${line}\n")
    endif()
  endforeach()
  file(WRITE "${SCRATCH}/case.ui" "${script}")
  if(NOT DEFINED PROGRAM)
    if(NOT DEFINED FORM_PROJECT)
      get_filename_component(tool_dir "${TOOL}" DIRECTORY)
      set(FORM_PROJECT "${tool_dir}/vb6projw.vbp")
    endif()
    set(program "${WFC}" "${FORM_PROJECT}")
  endif()
  # WFC Editor: its own settings, not the user's.
  set(ENV{WFC_EDITOR_SETTINGS} "${SCRATCH}/settings.ini")
  run_tool(--ui-script "${SCRATCH}/case.ui")
  foreach(name IN LISTS checks)
    file(SHA256 "${FIXTURES}/${name}" original)
    file(SHA256 "${SCRATCH}/${name}" copy)
    if(NOT original STREQUAL copy)
      message(FATAL_ERROR "${name} is not byte for byte the fixture")
    endif()
    string(APPEND actual "\nsame ${name}")
  endforeach()
elseif(CASE MATCHES "\\.steps$")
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
      string(REPLACE [[@WORK@]] "${SCRATCH}" line "${line}")
      separate_arguments(words UNIX_COMMAND "${line}")
      run_tool(${words})
    endif()
  endforeach()
else()
  file(STRINGS "${CASE}" lines)
  set(arguments "")
  foreach(line IN LISTS lines)
    string(REPLACE [[@FIXTURES@]] "${FIXTURES}" line "${line}")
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
