# A project may name members outside its folder, as VB6 writes them
# (`Module=Shared; ..\\common\\Shared.bas`): a built program carries them, with
# the .frx beside a form, and runs when the sources are gone (REQ-0303).
# Usage: cmake -DWFC=<wfc> -DFIXTURE=<folder with app and common> -DWORK=<dir>
#   -P run_outside_test.cmake
file(REMOVE_RECURSE "${WORK}")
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
  file(MAKE_DIRECTORY "${place}/src" "${place}/bin")
  file(COPY "${FIXTURE}/" DESTINATION "${place}/src")
  set(bundle "")
  if(link STREQUAL "dynamic")
    set(bundle --bundle)
  endif()
  execute_process(
    COMMAND
      "${WFC}" build "${place}/src/app/Outside.vbp" -o "${place}/bin/built.exe"
      --${code} --link ${link} ${bundle} --console
    RESULT_VARIABLE built
    ERROR_VARIABLE errors
  )
  if(NOT built EQUAL 0)
    message(FATAL_ERROR "${kind}: build failed (${built}): ${errors}")
  endif()
  file(REMOVE_RECURSE "${place}/src")
  execute_process(
    COMMAND "${place}/bin/built.exe"
    WORKING_DIRECTORY "${place}/bin"
    RESULT_VARIABLE ran
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
  )
  string(REPLACE "\r\n" "\n" output "${output}")
  if(NOT ran EQUAL 0 OR NOT output STREQUAL "shared 82\n66 Line one|Line two\n")
    message(FATAL_ERROR "${kind}: ended with ${ran}: ${output}${errors}")
  endif()
endforeach()
