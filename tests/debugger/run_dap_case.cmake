# Runs `wfc debug --dap` with the requests of a script (one JSON request per
# line, framed here with Content-Length) and compares what it sends back, one
# message per line with the case folder written <dir>, with the expected text
# (ADR-0013).
# Usage: cmake -DWFC=<wfc> -DSCRIPT=<requests> -DEXPECTED=<messages>
#   -DWORK=<scratch folder> [-DUPDATE=1] -P run_dap_case.cmake
file(STRINGS "${SCRIPT}" requests)
set(framed "")
foreach(request IN LISTS requests)
  string(LENGTH "${request}" length)
  string(APPEND framed "Content-Length: ${length}\r\n\r\n${request}")
endforeach()
file(MAKE_DIRECTORY "${WORK}")
get_filename_component(name "${SCRIPT}" NAME_WE)
set(input "${WORK}/${name}.in")
file(WRITE "${input}" "${framed}")
get_filename_component(case_dir "${SCRIPT}" DIRECTORY)
execute_process(
  COMMAND "${WFC}" debug --dap
  INPUT_FILE "${input}"
  WORKING_DIRECTORY "${case_dir}"
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  RESULT_VARIABLE result
)
string(REGEX REPLACE "Content-Length: [0-9]+\r?\n\r?\n" "\n" out "${out}")
file(TO_NATIVE_PATH "${case_dir}" native_dir)
string(REPLACE "\\" "\\\\" json_dir "${native_dir}")
string(REPLACE "${json_dir}" "<dir>" out "${out}")
# The expected paths are written as on Windows.
string(REPLACE "<dir>/" "<dir>\\\\" out "${out}")
string(STRIP "${out}" out)
if(UPDATE)
  # -DUPDATE=1 writes the transcript as the expected one.
  file(WRITE "${EXPECTED}" "${out}\n")
  return()
endif()
file(READ "${EXPECTED}" expected)
string(REPLACE "\r\n" "\n" expected "${expected}")
string(STRIP "${expected}" expected)
if(NOT out STREQUAL expected)
  message(
    FATAL_ERROR
    "messages differ (exit code ${result})\n--- got\n${out}\n"
    "--- expected\n${expected}\n--- stderr\n${err}"
  )
endif()
