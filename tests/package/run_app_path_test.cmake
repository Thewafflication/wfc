# A built program knows where it is, as one built by VB6 does: App.Path is the
# folder of the executable, not the temporary folder its files are unpacked to
# and not the folder it was built from; CurDir is the folder it was started in;
# App.EXEName is the name its file has now, without the extension. Options that
# wfc does not know are the program's, in Command$ with the rest.
# Each kind of build (machine code or interpreted, static or dynamic) runs from
# a folder that is not its own.
# Usage: cmake -DWFC=<wfc> -DPROJECT=<.vbp> -DWORK=<dir>
#   -P run_app_path_test.cmake
file(REMOVE_RECURSE "${WORK}")
get_filename_component(project_dir "${PROJECT}" DIRECTORY)
get_filename_component(project_name "${PROJECT}" NAME)

# The value of the line `<name>=<value>` the program printed, as a CMake path.
function(expect_path output name wanted)
  string(REGEX MATCH "${name}=([^\r\n]*)" ignored "${output}")
  set(printed "${CMAKE_MATCH_1}")
  string(REPLACE "\\" "/" found "${printed}")
  string(TOLOWER "${found}" found)
  string(TOLOWER "${wanted}" wanted)
  if(NOT found STREQUAL wanted)
    message(FATAL_ERROR "${kind}: ${name} is '${printed}', not '${wanted}'")
  endif()
endfunction()

foreach(
  kind
  "native;static"
  "native;dynamic"
  "interpret;static"
  "interpret;dynamic"
)
  list(GET kind 0 code)
  list(GET kind 1 link)
  set(place "${WORK}/${code}-${link}")
  file(MAKE_DIRECTORY "${place}/src" "${place}/bin" "${place}/elsewhere")
  file(COPY "${project_dir}/" DESTINATION "${place}/src")
  set(bundle "")
  if(link STREQUAL "dynamic")
    set(bundle --bundle)
  endif()
  execute_process(
    COMMAND
      "${WFC}" build "${place}/src/${project_name}" -o "${place}/bin/built.exe"
      --${code} --link ${link} ${bundle} --console
    RESULT_VARIABLE built
    ERROR_VARIABLE build_errors
  )
  if(NOT built EQUAL 0)
    message(FATAL_ERROR "${kind}: build failed (${built}): ${build_errors}")
  endif()
  # The folder it was built from goes away, and the program gets another name.
  file(REMOVE_RECURSE "${place}/src")
  file(RENAME "${place}/bin/built.exe" "${place}/bin/My Probe.v2.exe")
  execute_process(
    COMMAND "${place}/bin/My Probe.v2.exe" --rules all --exit-after 60000 other
    WORKING_DIRECTORY "${place}/elsewhere"
    RESULT_VARIABLE ran
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
  )
  if(NOT ran EQUAL 0)
    message(FATAL_ERROR "${kind}: ended with ${ran}: ${output}${errors}")
  endif()
  expect_path("${output}" command "--rules all --exit-after 60000 other")
  expect_path("${output}" path "${place}/bin")
  expect_path("${output}" curdir "${place}/elsewhere")
  expect_path("${output}" exename "My Probe.v2")
endforeach()
