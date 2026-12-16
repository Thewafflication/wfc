# Builds the ActiveX DLL of tests/fixtures/activex/shop with `wfc build` and
# uses it from another program (ADR-0015).
# Usage: cmake -DWFC=<wfc> -DCLIENT=<dll_client> -DMODE=<mode> -DWORK=<folder>
#   [-DWFCRT=<wfcrt.dll>] -P run_dll_test.cmake
# Modes: static, dynamic, limits, manifest, compatible, registered.
set(root "${CMAKE_CURRENT_LIST_DIR}/../..")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(COPY "${root}/tests/fixtures/activex/shop" DESTINATION "${WORK}")
set(project "${WORK}/shop/Shop.vbp")
set(dll "${WORK}/Shop.dll")

# Runs a program; its output goes to `output`.
function(run name expected)
  execute_process(
    COMMAND ${ARGN}
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    RESULT_VARIABLE result
    TIMEOUT 120
  )
  if(expected STREQUAL "0" AND NOT result EQUAL 0)
    message(FATAL_ERROR "${name}: exit code ${result}\n${out}\n${err}")
  elseif(NOT expected STREQUAL "0" AND result EQUAL 0)
    message(FATAL_ERROR "${name}: expected a failure\n${out}\n${err}")
  endif()
  string(REPLACE "\r\n" "\n" out "${out}")
  string(REPLACE "\r\n" "\n" err "${err}")
  set(output "${out}" PARENT_SCOPE)
  set(errors "${err}" PARENT_SCOPE)
endfunction()

function(expect name expected)
  if(NOT output STREQUAL expected)
    file(WRITE "${WORK}/${name}.expected.txt" "${expected}")
    file(WRITE "${WORK}/${name}.actual.txt" "${output}")
    message(
      FATAL_ERROR
      "${name}: expected\n${expected}\n--- but got\n${output}\n(${WORK})"
    )
  endif()
endfunction()

function(expect_file name)
  file(READ "${root}/tests/activex/${name}.txt" expected)
  string(REPLACE "\r\n" "\n" expected "${expected}")
  string(REGEX REPLACE "(Where: 8:)[^|]*[|]" "\\1<folder>|" output "${output}")
  expect("${name}" "${expected}")
endfunction()

if(MODE STREQUAL "static")
  run(
    build
    0
    "${WFC}"
    build
    "${project}"
    -o
    "${dll}"
  )
  run(client 0 "${CLIENT}" "${dll}")
  expect_file(dll_client)
elseif(MODE STREQUAL "dynamic")
  run(
    build
    0
    "${WFC}"
    build
    "${project}"
    --link
    dynamic
    --bundle
    -o
    "${dll}"
  )
  if(NOT EXISTS "${WORK}/wfcrt.dll")
    message(FATAL_ERROR "--bundle left no wfcrt.dll beside the DLL")
  endif()
  run(client 0 "${CLIENT}" "${dll}")
  expect_file(dll_client)
elseif(MODE STREQUAL "limits")
  # Where a DLL of Visual Basic 6 ends the process.
  run(
    build
    0
    "${WFC}"
    build
    "${project}"
    -o
    "${dll}"
  )
  run(thread 0 "${CLIENT}" --thread "${dll}")
  expect(thread "Count: fails 8001010E\ncreate 8001010E\nCount: 3:0\n")
  run(deep 0 "${CLIENT}" --deep "${dll}")
  string(
    CONCAT expected
    "Deep: raises 800A001C Shop: Out of stack space ( 1000028)\n"
    "Nest: raises 80040005 Shop: deep ( 0)\n"
    "Count: 3:0\n"
  )
  expect(deep "${expected}")
elseif(MODE STREQUAL "manifest")
  run(
    build
    0
    "${WFC}"
    build
    "${project}"
    --manifest
    -o
    "${dll}"
  )
  run(client 0 "${CLIENT}" --manifest "${WORK}/Shop.assembly.manifest")
  expect(manifest "Shop.Cart 00000000\nAdd: 3:1\n")
elseif(MODE STREQUAL "compatible")
  # The ids come from the type library that Visual Basic 6 made.
  file(
    COPY "${root}/evidence/reference/activex-dll/Shop.tlb"
    DESTINATION "${WORK}/shop"
  )
  file(READ "${project}" text)
  string(
    REPLACE "CompatibleMode=\"0\""
    "CompatibleMode=\"2\"\nCompatibleEXE32=\"Shop.tlb\""
    text
    "${text}"
  )
  file(WRITE "${project}" "${text}")
  run(
    build
    0
    "${WFC}"
    build
    "${project}"
    --manifest
    -o
    "${dll}"
  )
  file(READ "${WORK}/Shop.assembly.manifest" manifest)
  if(NOT manifest MATCHES "8EC528AB-1671-4F15-A22D-ECA307A485C3")
    message(FATAL_ERROR "the class id of Cart was not kept:\n${manifest}")
  endif()
  run(client 0 "${CLIENT}" "${dll}")
  expect_file(dll_client)
  run(records 0 "${CLIENT}" --records "${dll}")
  string(
    CONCAT expected
    "Pair {A802EF09-63FB-4F28-A463-7D5DDC8848D0}\n"
    "Page {67245208-52A2-44D5-8B25-2D874B60689A}\n"
  )
  expect(records "${expected}")
  # A type with another field breaks the compatibility.
  file(READ "${WORK}/shop/Ledger.cls" original)
  string(REPLACE "    Last As Byte" "    Last As Long" text "${original}")
  file(WRITE "${WORK}/shop/Ledger.cls" "${text}")
  run(
    retype
    1
    "${WFC}"
    build
    "${project}"
    -o
    "${WORK}/Broken.dll"
  )
  if(NOT errors MATCHES "the type 'page' is gone or has changed")
    message(FATAL_ERROR "not the expected error:\n${errors}")
  endif()
  file(WRITE "${WORK}/shop/Ledger.cls" "${original}")
  # So does a member that is gone.
  file(READ "${WORK}/shop/Cart.cls" text)
  string(REPLACE "Public Sub Quiet" "Public Sub Silent" text "${text}")
  file(WRITE "${WORK}/shop/Cart.cls" "${text}")
  run(
    break
    1
    "${WFC}"
    build
    "${project}"
    -o
    "${WORK}/Broken.dll"
  )
  if(NOT errors MATCHES "the member 'Quiet' of the class 'Cart' is gone")
    message(FATAL_ERROR "not the expected error:\n${errors}")
  endif()
elseif(MODE STREQUAL "registered")
  # Registers the DLL for this user and takes it back at the end. The client
  # is a Visual Basic program that names the classes of the type library.
  run(
    build
    0
    "${WFC}"
    build
    "${project}"
    -o
    "${dll}"
  )
  file(COPY "${root}/tests/fixtures/activex/client/" DESTINATION "${WORK}")
  run(
    client
    0
    "${WFC}"
    build
    "${WORK}/Client.vbp"
    --console
    -o
    "${WORK}/Client.exe"
  )
  execute_process(
    COMMAND "${CLIENT}" --install "${dll}"
    OUTPUT_VARIABLE installed
    RESULT_VARIABLE install_result
  )
  execute_process(
    COMMAND "${WORK}/Client.exe"
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
    TIMEOUT 120
  )
  execute_process(
    COMMAND "${WFC}" --interpret "${WORK}/Client.vbp"
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE interpreted
    ERROR_VARIABLE interpreter_errors
    RESULT_VARIABLE interpreter_result
    TIMEOUT 120
  )
  execute_process(
    COMMAND "${CLIENT}" --uninstall "${dll}"
    OUTPUT_VARIABLE removed
    RESULT_VARIABLE remove_result
  )
  string(REPLACE "\r\n" "\n" output "${output}")
  if(NOT install_result EQUAL 0)
    message(FATAL_ERROR "not installed: ${installed}")
  endif()
  if(NOT remove_result EQUAL 0 OR NOT removed MATCHES "gone")
    message(FATAL_ERROR "not removed: ${removed}")
  endif()
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "exit code ${result}\n${output}\n${errors}")
  endif()
  expect_file(wfc_client)
  # The interpreter uses the interfaces of the objects as compiled code does.
  if(NOT interpreter_result EQUAL 0)
    message(
      FATAL_ERROR
      "interpreted: exit code ${interpreter_result}\n${interpreter_errors}"
    )
  endif()
  string(REPLACE "\r\n" "\n" interpreted "${interpreted}")
  string(REGEX REPLACE "^.*\nIShape\n" "" expected "${output}")
  string(REGEX REPLACE "^.*\nIShape\n" "" output "${interpreted}")
  expect(interpreted "${expected}")
else()
  message(FATAL_ERROR "unknown mode ${MODE}")
endif()
file(REMOVE_RECURSE "${WORK}")
