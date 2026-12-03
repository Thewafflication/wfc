# A diagnostic, not a check (ADR-0013): on x86, `wfc build` with
# WFC_X86_CODE_DLL packages the code as a DLL of its own, which does not run
# yet. This builds and runs such a program and reports what happened; the
# report is in the test's output (the JUnit results of CI). It always passes.
# Usage: cmake -DWFC=<wfc> -DPROJECT=<.vbp> -DWORK=<dir> -P <this>
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(ENV{WFC_X86_CODE_DLL} 1)
set(ENV{WFC_CRASH_STACK} 1)
execute_process(
  COMMAND "${WFC}" build "${PROJECT}" -o "${WORK}/app.exe" --native --pdb
  RESULT_VARIABLE built
  OUTPUT_VARIABLE build_output
  ERROR_VARIABLE build_errors
)
message(STATUS "build: ${built}\n${build_output}${build_errors}")
if(NOT built EQUAL 0)
  return()
endif()
execute_process(
  COMMAND "${WORK}/app.exe"
  RESULT_VARIABLE ran
  OUTPUT_VARIABLE output
  ERROR_VARIABLE errors
)
message(STATUS "run: ${ran}\n--- stdout\n${output}\n--- stderr\n${errors}")
