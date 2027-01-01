# --fullscreen on a build makes a Windows-subsystem program that carries the
# option, so it runs scaled to the screen like `wfc run --fullscreen`.
# Usage: cmake -DWFC=<wfc> -DPROJECT=<.vbp> -DWORK=<dir>
#   -P run_fullscreen_test.cmake
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# The 32-bit number (little endian) at `offset` of a file.
function(read_number file offset result)
  file(READ "${file}" bytes OFFSET ${offset} LIMIT 4 HEX)
  string(REGEX REPLACE "(..)(..)(..)(..)" "0x\\4\\3\\2\\1" bytes "${bytes}")
  math(EXPR number "${bytes}")
  set(${result} "${number}" PARENT_SCOPE)
endfunction()

foreach(case plain fullscreen)
  set(options "")
  if(case STREQUAL "fullscreen")
    set(options --fullscreen)
  endif()
  execute_process(
    COMMAND "${WFC}" --build "${PROJECT}" -o "${WORK}/${case}.exe" ${options}
    RESULT_VARIABLE built
    ERROR_VARIABLE build_errors
  )
  if(NOT built EQUAL 0)
    message(FATAL_ERROR "--build (${case}) failed (${built}): ${build_errors}")
  endif()
  # The option sits in the payload, which can be of any size. The end of the
  # program is "WFCPKG01" and the size of the payload before it
  # (src/package.cpp). The payload starts with a version, the number of options
  # and each option with its length; the files of the project follow.
  set(program "${WORK}/${case}.exe")
  file(SIZE "${program}" size)
  math(EXPR footer "${size} - 16")
  file(READ "${program}" magic OFFSET ${footer} LIMIT 8 HEX)
  if(NOT magic STREQUAL "574643504b473031")
    message(FATAL_ERROR "the ${case} build has no payload at its end")
  endif()
  math(EXPR at "${footer} + 8")
  read_number("${program}" ${at} payload)
  math(EXPR at "${footer} - ${payload} + 4")
  read_number("${program}" ${at} left)
  math(EXPR at "${at} + 4")
  # (In hex: as text, CMake adds a line end to what it reads.)
  set(carried "")
  while(left GREATER 0)
    read_number("${program}" ${at} length)
    math(EXPR at "${at} + 4")
    file(READ "${program}" option OFFSET ${at} LIMIT ${length} HEX)
    list(APPEND carried "${option}")
    math(EXPR at "${at} + ${length}")
    math(EXPR left "${left} - 1")
  endwhile()
  # "--fullscreen"
  list(FIND carried "2d2d66756c6c73637265656e" found)
  if(case STREQUAL "fullscreen" AND found EQUAL -1)
    message(FATAL_ERROR "the --fullscreen build does not carry the option")
  endif()
  if(case STREQUAL "plain" AND NOT found EQUAL -1)
    message(FATAL_ERROR "a build without --fullscreen carries the option")
  endif()
endforeach()
