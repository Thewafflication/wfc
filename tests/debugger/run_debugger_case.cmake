# Runs `wfc debug` on a program with a command script on stdin and compares
# the transcript with the expected one (ADR-0013).
# Usage: cmake -DWFC=<wfc> -DINPUT=<program> -DCOMMANDS=<script>
#   -DEXPECTED=<transcript> [-DNATIVE=1] [-DREMOTE=<wfc_remote_tests>]
#   -P run_debugger_case.cmake
# With REMOTE the program runs in a server on the loopback address and the
# debugger is its client (ADR-0017); the transcript is the same.
set(mode "")
if(NATIVE)
  set(mode "--native") # the program compiled to machine code
endif()
set(command "${WFC}" debug)
if(REMOTE)
  set(command "${REMOTE}" session "${WFC}")
  if(COMMANDS MATCHES "01-break-step")
    list(APPEND mode "--gui") # an option goes along, as WFC Editor sends it
  endif()
endif()
execute_process(
  COMMAND ${command} ${mode} "${INPUT}"
  INPUT_FILE "${COMMANDS}"
  # Not the build folder: its `Debug` folder would be taken for the input.
  WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  RESULT_VARIABLE result
)
file(READ "${EXPECTED}" expected)
string(REPLACE "\r\n" "\n" out "${out}")
string(REPLACE "\r\n" "\n" expected "${expected}")
if(NOT out STREQUAL expected)
  message(
    FATAL_ERROR
    "transcript differs (exit code ${result})\n--- got\n${out}\n"
    "--- expected\n${expected}\n--- stderr\n${err}"
  )
endif()
