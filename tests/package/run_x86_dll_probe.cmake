# A diagnostic, not a check (ADR-0013): on x86, `wfc build` with
# WFC_X86_CODE_DLL packages the code as a DLL of its own, which failed in CI
# before. This builds and runs such programs (static and dynamic links, and
# a second project) and reports what happened; the report is in the test's
# output (the JUnit results of CI). It always passes.
# Usage: cmake -DWFC=<wfc> -DPROJECT=<.vbp> -DPACKAGE_TESTS=<tests/package>
#   -DWORK=<dir> -P <this>
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(ENV{WFC_X86_CODE_DLL} 1)
set(ENV{WFC_CRASH_STACK} 1)

function(probe label project)
  file(MAKE_DIRECTORY "${WORK}/${label}")
  execute_process(
    COMMAND
      "${WFC}" build "${project}" -o "${WORK}/${label}/app.exe" --native ${ARGN}
    RESULT_VARIABLE built
    OUTPUT_VARIABLE build_output
    ERROR_VARIABLE build_errors
  )
  message(STATUS "${label} build: ${built}\n${build_output}${build_errors}")
  if(NOT built EQUAL 0)
    return()
  endif()
  execute_process(
    COMMAND "${WORK}/${label}/app.exe"
    RESULT_VARIABLE ran
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
  )
  message(
    STATUS
    "${label} run: ${ran}\n--- stdout\n${output}\n--- stderr\n${errors}"
  )
endfunction()

probe(static "${PROJECT}" --pdb)
probe(dynamic "${PROJECT}" --link dynamic --bundle)
if(PACKAGE_TESTS)
  probe(second "${PACKAGE_TESTS}/version-fixture/Versioned.vbp")
endif()
