# Runs a program in real windows and compares what it wrote down with what the
# same program, compiled by Visual Basic 6, wrote (<case>.vb6.txt).
# Usage: cmake -DWFC=<wfc> -DDESKTOP=<wfc_private_desktop> -DCASE=<name>
#   -DMODE=<interpret|native> -DWORK=<folder> -P run_recorded.cmake
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(ENV{WFC_PROBE_LOG} "${WORK}/${CASE}.txt")
execute_process(
  COMMAND
    "${DESKTOP}" "${WFC}" "--${MODE}" "${CMAKE_CURRENT_LIST_DIR}/${CASE}.vbp"
    --gui
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output
  RESULT_VARIABLE result
  TIMEOUT 80
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "exit code ${result}\n${output}")
endif()
file(READ "${WORK}/${CASE}.txt" written)
file(READ "${CMAKE_CURRENT_LIST_DIR}/${CASE}.vb6.txt" expected)
string(REPLACE "\r\n" "\n" written "${written}")
string(REPLACE "\r\n" "\n" expected "${expected}")
if(NOT written STREQUAL expected)
  message(
    FATAL_ERROR
    "Visual Basic 6 wrote\n${expected}\n--- but WFC\n${written}\n(${WORK})"
  )
endif()
file(REMOVE_RECURSE "${WORK}")
