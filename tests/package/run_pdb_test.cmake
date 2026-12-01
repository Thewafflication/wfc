# `wfc build --pdb` (ADR-0013): the program still runs, and a PDB lies beside
# it (an MSF 7.00 file of whole 4096-byte blocks).
# Usage: cmake -DWFC=<wfc> -DPROJECT=<.vbp> -DWORK=<dir> -P run_pdb_test.cmake
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(
  COMMAND "${WFC}" build "${PROJECT}" -o "${WORK}/app.exe" --native --pdb
  RESULT_VARIABLE built
  ERROR_VARIABLE errors
)
if(NOT built EQUAL 0)
  message(FATAL_ERROR "build failed (${built}): ${errors}")
endif()
if(NOT EXISTS "${WORK}/app.pdb")
  message(FATAL_ERROR "--pdb wrote no app.pdb")
endif()
file(READ "${WORK}/app.pdb" magic LIMIT 32)
string(FIND "${magic}" "Microsoft C/C++ MSF 7.00" at)
if(NOT at EQUAL 0)
  message(FATAL_ERROR "app.pdb is not an MSF 7.00 file: '${magic}'")
endif()
file(SIZE "${WORK}/app.pdb" size)
math(EXPR remainder "${size} % 4096")
if(NOT remainder EQUAL 0)
  message(FATAL_ERROR "app.pdb is ${size} bytes, not whole blocks")
endif()
execute_process(
  COMMAND "${WORK}/app.exe"
  RESULT_VARIABLE ran
  OUTPUT_VARIABLE output
  ERROR_VARIABLE errors
)
if(NOT ran EQUAL 0)
  message(FATAL_ERROR "the program failed (${ran}): ${output}${errors}")
endif()
