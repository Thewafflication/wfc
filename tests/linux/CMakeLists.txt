# The tests of a Linux build without Wine (ADR-0016): the same corpus as on
# Windows, interpreted and as machine code, less what skipped.txt names.
set(wfc_root "${PROJECT_SOURCE_DIR}")

set(linux_skipped "")
file(STRINGS skipped.txt skipped_lines REGEX "^[^#].*[|]")
foreach(line IN LISTS skipped_lines)
  string(REGEX REPLACE " *[|].*" "" name "${line}")
  list(APPEND linux_skipped "${name}")
endforeach()
set_property(
  DIRECTORY
  APPEND
  PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/skipped.txt"
)

add_executable(wfc_pty_tests pty_tests.cpp)
target_compile_features(wfc_pty_tests PRIVATE cxx_std_20)
target_link_libraries(wfc_pty_tests PRIVATE util)
wfc_enable_strict_warnings(wfc_pty_tests)
set(text_form "${wfc_root}/lib/wfc-brun71/tests/corpus/320-text-form.vbp")
add_test(
  NAME TC-ADR0016-terminal-form
  COMMAND wfc_pty_tests "$<TARGET_FILE:wfc>" "${text_form}"
)
add_test(
  NAME TC-ADR0016-terminal-form-interpreted
  COMMAND wfc_pty_tests "$<TARGET_FILE:wfc>" --interpret "${text_form}"
)

# Windows: the drawn host on a display in memory, then forms on an X server
# (the running one, or Xvfb; skipped where there is neither).
add_executable(wfc_drawn_host_tests drawn_host_tests.cpp)
target_include_directories(wfc_drawn_host_tests PRIVATE "${wfc_root}/src")
target_link_libraries(wfc_drawn_host_tests PRIVATE wfc_frontend)
wfc_enable_strict_warnings(wfc_drawn_host_tests)
add_test(NAME TC-ADR0016-drawn-host COMMAND wfc_drawn_host_tests)
add_test(
  NAME TC-ADR0016-window
  COMMAND
    sh "${CMAKE_CURRENT_SOURCE_DIR}/window_test.sh" "$<TARGET_FILE:wfc>"
    "${CMAKE_CURRENT_BINARY_DIR}/window-test"
)
set_tests_properties(
  TC-ADR0016-drawn-host
  TC-ADR0016-window
  PROPERTIES LABELS "integration;linux" TIMEOUT 120 SKIP_RETURN_CODE 77
)

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" processor)
if(processor MATCHES "^(aarch64|arm64)$")
  set(linux_target linux-arm64)
else()
  set(linux_target linux-x64)
endif()
add_test(
  NAME TC-ADR0016-build
  COMMAND
    sh "${CMAKE_CURRENT_SOURCE_DIR}/build_test.sh" "$<TARGET_FILE:wfc>"
    "${CMAKE_CURRENT_BINARY_DIR}/build-test" "${linux_target}"
)
set_tests_properties(
  TC-ADR0016-terminal-form
  TC-ADR0016-terminal-form-interpreted
  TC-ADR0016-build
  PROPERTIES LABELS "integration;linux" TIMEOUT 120
)

file(
  GLOB linux_expected
  CONFIGURE_DEPENDS
  "${wfc_root}/tests/corpus/*.expected"
  "${wfc_root}/lib/*/tests/corpus/*.expected"
)
foreach(expected_file IN LISTS linux_expected)
  get_filename_component(name "${expected_file}" NAME_WE)
  get_filename_component(directory "${expected_file}" DIRECTORY)
  if(name IN_LIST linux_skipped)
    continue()
  endif()
  set(input "${directory}/${name}.bas")
  if(EXISTS "${directory}/${name}.vbp")
    set(input "${directory}/${name}.vbp")
  endif()
  set(options "")
  if(EXISTS "${directory}/${name}.debug")
    list(APPEND options "-DDEBUG_EXPECTED=${directory}/${name}.debug")
  endif()
  if(EXISTS "${directory}/${name}.keys")
    list(APPEND options "-DKEYS=${directory}/${name}.keys")
  endif()
  add_test(
    NAME TC-ADR0016-corpus-${name}
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DINPUT=${input}"
      "-DEXPECTED=${expected_file}" ${options} -P
      "${wfc_root}/tests/corpus/run_corpus_case.cmake"
  )
  set_tests_properties(
    TC-ADR0016-corpus-${name}
    PROPERTIES
      LABELS "integration;linux;corpus"
      TIMEOUT 120
      RESOURCE_LOCK "corpus-${name}"
  )
  if(NOT directory MATCHES "/lib/wfc-brun71/")
    continue()
  endif()
  add_test(
    NAME TC-ADR0016-corpus-${name}-native
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DINPUT=${input}"
      "-DEXPECTED=${expected_file}" -DPACKAGED=1 ${options} -P
      "${wfc_root}/tests/corpus/run_corpus_case.cmake"
  )
  set_tests_properties(
    TC-ADR0016-corpus-${name}-native
    PROPERTIES
      LABELS "integration;linux;corpus;native"
      TIMEOUT 120
      RESOURCE_LOCK "corpus-${name}"
  )
endforeach()

file(
  GLOB linux_native
  CONFIGURE_DEPENDS
  "${wfc_root}/tests/native/*.bas"
  "${wfc_root}/tests/native/*/*.vbp"
)
foreach(program IN LISTS linux_native)
  get_filename_component(name "${program}" NAME_WE)
  if(program MATCHES "[.]vbp$")
    get_filename_component(directory "${program}" DIRECTORY)
    get_filename_component(name "${directory}" NAME)
  endif()
  if(name IN_LIST linux_skipped)
    continue()
  endif()
  add_test(
    NAME TC-ADR0016-native-${name}
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPROGRAM=${program}" -P
      "${wfc_root}/tests/native/run_native_compare.cmake"
  )
  set_tests_properties(
    TC-ADR0016-native-${name}
    PROPERTIES LABELS "integration;linux;native" TIMEOUT 300
  )
endforeach()

file(
  GLOB linux_debugger
  CONFIGURE_DEPENDS
  "${wfc_root}/tests/debugger/*.gdb"
  "${wfc_root}/tests/debugger/*.dap"
)
foreach(script IN LISTS linux_debugger)
  get_filename_component(name "${script}" NAME_WE)
  get_filename_component(directory "${script}" DIRECTORY)
  set(expected "${directory}/${name}.expected")
  if(script MATCHES "[.]dap$")
    set(test_name TC-ADR0016-dap-${name})
    set(
      arguments
      "-DSCRIPT=${script}"
      "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/dap-cases"
      -P
      "${directory}/run_dap_case.cmake"
    )
  else()
    set(test_name TC-ADR0016-debugger-${name})
    set(input "${directory}/${name}.bas")
    if(EXISTS "${directory}/${name}.vbp")
      set(input "${directory}/${name}.vbp")
    endif()
    # NN-name.native.gdb: the same program debugged as machine code.
    set(native "")
    if(script MATCHES "[.]native[.]gdb$")
      string(APPEND test_name "-native")
      set(native "-DNATIVE=1")
      set(expected "${directory}/${name}.native.expected")
    endif()
    set(
      arguments
      ${native}
      "-DINPUT=${input}"
      "-DCOMMANDS=${script}"
      -P
      "${directory}/run_debugger_case.cmake"
    )
  endif()
  add_test(
    NAME ${test_name}
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DEXPECTED=${expected}"
      ${arguments}
  )
  set_tests_properties(
    ${test_name}
    PROPERTIES LABELS "integration;linux;debugger" TIMEOUT 120
  )
  # The same through `wfc debug --listen` and `--connect` (ADR-0017).
  string(REPLACE "ADR0016" "ADR0017-remote" remote_name "${test_name}")
  add_test(
    NAME ${remote_name}
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DREMOTE=$<TARGET_FILE:wfc_remote_tests>" "-DEXPECTED=${expected}"
      ${arguments}
  )
  set_tests_properties(
    ${remote_name}
    PROPERTIES LABELS "integration;linux;debugger" TIMEOUT 120
  )
endforeach()

# Output, pause, a new breakpoint, disconnect and a dropped connection while a
# program runs that never ends (ADR-0017), interpreted and as machine code.
foreach(mode IN ITEMS interpreted native)
  set(mode_option "")
  if(mode STREQUAL "native")
    set(mode_option --native)
  endif()
  add_test(
    NAME TC-ADR0017-remote-running-${mode}
    COMMAND
      wfc_remote_tests running "$<TARGET_FILE:wfc>"
      "${wfc_root}/tests/remote/Loop.bas" ${mode_option}
    # Not the build folder: a `debug` folder there would be taken for the
    # input.
    WORKING_DIRECTORY "${wfc_root}/tests/remote"
  )
  set_tests_properties(
    TC-ADR0017-remote-running-${mode}
    PROPERTIES LABELS "integration;linux;debugger" TIMEOUT 120
  )
endforeach()

# This test of the library steps past the C constant LONG_MAX, which has 64
# bits here and overflows the 64-bit sums of the model. A Long of a program
# has 32 bits everywhere.
set_tests_properties(
  wfc-mscomctl2-TC-0002-updown-model
  DIRECTORY "${wfc_root}/lib/wfc-mscomctl2"
  PROPERTIES DISABLED TRUE
)
