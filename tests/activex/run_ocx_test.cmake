# Builds the ActiveX control of tests/fixtures/activex/control with
# `wfc build` and shows it in another program (REQ-0328).
# Usage: cmake -DWFC=<wfc> -DCLIENT=<ocx_client> -DINSTALLER=<dll_client>
#   -DMODE=<static|dynamic|form> -DWORK=<folder> -P run_ocx_test.cmake
# static, dynamic: in the C++ container, with a manifest instead of a
# registration. form: on a form of WFC that finds it by its ProgID,
# registered for this user and taken back at the end.
set(root "${CMAKE_CURRENT_LIST_DIR}/../..")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(control "${WORK}/Gadgets.ocx")

# Runs a program that must succeed; its output goes to `output`.
function(run_step name)
  execute_process(
    COMMAND ${ARGN}
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    RESULT_VARIABLE result
    TIMEOUT 120
  )
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "${name}: exit code ${result}\n${out}\n${err}")
  endif()
  string(REPLACE "\r\n" "\n" out "${out}")
  set(output "${out}" PARENT_SCOPE)
endfunction()

function(expect_recorded name)
  file(READ "${root}/tests/activex/${name}.txt" expected)
  string(REPLACE "\r\n" "\n" expected "${expected}")
  if(NOT output STREQUAL expected)
    file(WRITE "${WORK}/${name}.actual.txt" "${output}")
    message(
      FATAL_ERROR
      "expected\n${expected}\n--- but got\n${output}\n(${WORK})"
    )
  endif()
endfunction()

set(link --link static)
if(MODE STREQUAL "dynamic")
  set(link --link dynamic --bundle)
endif()
run_step(
  build
  "${WFC}"
  build
  "${root}/tests/fixtures/activex/control/Gadgets.vbp"
  --manifest
  ${link}
  -o
  "${control}"
)
if(MODE STREQUAL "form")
  run_step(
    build
    "${WFC}"
    build
    "${root}/tests/fixtures/activex/control_host/Host.vbp"
    --native
    -o
    "${WORK}/Host.exe"
  )
  set(ENV{WFC_OCX_LOG} "${WORK}/control.txt")
  execute_process(
    COMMAND "${INSTALLER}" --install "${control}"
    OUTPUT_VARIABLE installed
    RESULT_VARIABLE install_result
  )
  execute_process(
    COMMAND "${WORK}/Host.exe"
    WORKING_DIRECTORY "${WORK}"
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
    TIMEOUT 120
  )
  execute_process(
    COMMAND "${INSTALLER}" --uninstall "${control}"
    OUTPUT_VARIABLE removed
  )
  if(NOT installed MATCHES "install 00000000")
    message(FATAL_ERROR "not installed: ${installed}")
  endif()
  # (The installer's own words are about the class of another test.)
  execute_process(
    COMMAND reg query "HKCU\\Software\\Classes\\Gadgets.Meter"
    OUTPUT_QUIET
    ERROR_QUIET
    RESULT_VARIABLE query_result
  )
  if(NOT removed MATCHES "uninstall 00000000" OR query_result EQUAL 0)
    message(FATAL_ERROR "not removed: ${removed}")
  endif()
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "exit code ${result}\n${errors}")
  endif()
  file(READ "${WORK}/Host.txt" output)
  file(READ "${WORK}/control.txt" log)
  string(REPLACE "\r\n" "\n" output "${output}--- control\n${log}")
  expect_recorded(ocx_form)
else()
  run_step(client "${CLIENT}" "${control}" "${WORK}/Gadgets.assembly.manifest")
  expect_recorded(ocx_client)
endif()
file(REMOVE_RECURSE "${WORK}")
