# Runs the Select Case probe under WFC and compares what it measured with the
# answer of Visual Basic 6.
#
# Usage: cmake -DWFC=<wfc> -DPWSH=<pwsh> -DGENERATOR=<New-SelectCaseProbe.ps1>
#   -DREFERENCE=<vb6-reference.txt> -DWORK=<folder> -DMODE=interpret|native
#   -DPROJECT=<the .vbp the generator writes> -DOUTPUT=<the file it writes>
#   -P run_probe.cmake
#
# Every line of the reference must be reproduced, including those of the module
# that has `Option Compare Text` (the option belongs to one module) and the one
# where `On Error Resume Next` goes on in the Case body after an error. The same
# script runs the Select Case probe and the operator probe. With -DKNOWN=<file>
# the lines whose label (the text before " = ") is listed there may differ.
# With -DLIBRARY=<name> the generator is run with -Library <name> (the control
# probe of MSCOMCT2). With -DSOURCE=<folder> instead of -DPWSH and -DGENERATOR
# the project is copied from there. With -DGUI=ON it runs with real windows.
# A folder `clips` in <folder> goes along.
# With -DDESKTOP=<wfc_private_desktop> it runs on a desktop of its own, where
# no window of another program can break off a press of the mouse.
# With -DLOOPBACK=ON its sockets use the loopback address only
# (WFC_LAN_ADDRESS), for a socket that listens on every address makes Windows
# ask about its firewall for each new path of wfc. The lines that need another
# address are listed in <folder>/loopback-differences.txt, if there is one.
# With -DREQUIRE_NATIVE=ON the native mode fails when the program cannot be
# compiled; without it WFC falls back to the interpreter and says nothing.
# -DSEPARATOR=<text> is what ends a label instead of " = ".
# -DNO_FEBRUARY=<line> is the answer on a day that February does not have this
# year (the 29th to the 31st) to a line that puts today in February. The
# reference was measured on the 7th. -DDAY=<1 to 31> sets the day, for a test.
# -DYEAR_LINES=<file> lists the lines whose answer depends on the year, because
# their dates are written without one (a comment there says how).

# Preserve empty list entries and enable IN_LIST in script mode.
cmake_policy(SET CMP0007 NEW)
cmake_policy(SET CMP0057 NEW)

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
if(DEFINED SOURCE)
  file(
    GLOB sources
    "${SOURCE}/*.vbp"
    "${SOURCE}/*.frm"
    "${SOURCE}/*.bas"
    "${SOURCE}/*.cls"
  )
  file(COPY ${sources} DESTINATION "${WORK}")
  # The files a program opens (the clips of the Animation probe).
  if(EXISTS "${SOURCE}/clips")
    file(COPY "${SOURCE}/clips" DESTINATION "${WORK}")
  endif()
else()
  set(generator_options "")
  if(DEFINED LIBRARY)
    set(generator_options -Library "${LIBRARY}")
  endif()
  execute_process(
    COMMAND
      "${PWSH}" -NoProfile -File "${GENERATOR}" ${generator_options} -Output
      "${WORK}"
    RESULT_VARIABLE generated
    OUTPUT_QUIET
  )
  if(NOT generated EQUAL 0)
    message(FATAL_ERROR "the generator failed (${generated})")
  endif()
endif()
set(gui_option "")
if(GUI)
  set(gui_option --gui)
endif()
set(interpret_option "")
if(MODE STREQUAL "interpret")
  set(interpret_option --interpret)
elseif(REQUIRE_NATIVE)
  set(interpret_option run --native)
endif()
if(LOOPBACK)
  set(ENV{WFC_LAN_ADDRESS} 127.0.0.1)
endif()
string(TIMESTAMP year_before "%Y")
execute_process(
  COMMAND
    ${DESKTOP} "${WFC}" ${interpret_option} "${WORK}/${PROJECT}" ${gui_option}
  RESULT_VARIABLE ran
  OUTPUT_VARIABLE output
  ERROR_VARIABLE errors
)
if(NOT ran EQUAL 0)
  message(FATAL_ERROR "wfc exited with ${ran}: ${errors}${output}")
endif()
file(STRINGS "${WORK}/${OUTPUT}" measured)
file(STRINGS "${REFERENCE}" wanted)
list(LENGTH wanted wanted_count)
list(LENGTH measured measured_count)
if(NOT wanted_count EQUAL measured_count)
  message(
    FATAL_ERROR
    "the probe wrote ${measured_count} lines, "
    "Visual Basic wrote ${wanted_count}"
  )
endif()
if(wanted_count EQUAL 0)
  message(FATAL_ERROR "The Visual Basic reference is empty")
endif()
set(known "")
if(DEFINED KNOWN)
  file(STRINGS "${KNOWN}" known)
endif()
if(LOOPBACK AND EXISTS "${SOURCE}/loopback-differences.txt")
  file(STRINGS "${SOURCE}/loopback-differences.txt" loopback)
  list(APPEND known ${loopback})
endif()
if(NOT DEFINED SEPARATOR)
  set(SEPARATOR " = ")
endif()
if(DEFINED NO_FEBRUARY)
  if(NOT DEFINED DAY)
    string(TIMESTAMP DAY "%d")
  endif()
  string(TIMESTAMP year "%Y")
  # No century year without a leap day comes before 2100.
  math(EXPR year_of_four "${year} % 4")
  set(last_of_february 28)
  if(year_of_four EQUAL 0)
    set(last_of_february 29)
  endif()
  if(DAY GREATER last_of_february)
    string(FIND "${NO_FEBRUARY}" "${SEPARATOR}" split)
    string(SUBSTRING "${NO_FEBRUARY}" 0 ${split} late_label)
    set(late_lines 0)
    set(late_wanted "")
    foreach(want IN LISTS wanted)
      string(FIND "${want}" "${late_label}${SEPARATOR}" at)
      if(at EQUAL 0)
        math(EXPR late_lines "${late_lines} + 1")
        set(want "${NO_FEBRUARY}")
      endif()
      list(APPEND late_wanted "${want}")
    endforeach()
    if(NOT late_lines EQUAL 1)
      message(FATAL_ERROR "${late_lines} lines have the label ${late_label}")
    endif()
    set(wanted "${late_wanted}")
  endif()
endif()
# The program may have run into the next year: either one is right then.
string(TIMESTAMP year_after "%Y")
set(year_labels "")
if(DEFINED YEAR_LINES)
  file(STRINGS "${YEAR_LINES}" year_lines)
  set(year_recorded "")
  foreach(line IN LISTS year_lines)
    if(line MATCHES "^recorded in ([0-9]+)$")
      set(year_recorded "${CMAKE_MATCH_1}")
    elseif(NOT line MATCHES "^#")
      string(FIND "${line}" "${SEPARATOR}" split)
      string(SUBSTRING "${line}" 0 ${split} label)
      list(APPEND year_labels "${label}")
      set("year_line_${label}" "${line}")
    endif()
  endforeach()
  if(year_recorded STREQUAL "" OR year_labels STREQUAL "")
    message(FATAL_ERROR "${YEAR_LINES} names no year or no lines")
  endif()
endif()
# Sets <result> to the line with its <year>, <January d> and
# <leap year> (True or False) filled in.
function(line_in_year line year result)
  string(REPLACE "<year>" "${year}" line "${line}")
  # No century year without a leap day comes before 2100.
  math(EXPR year_of_four "${year} % 4")
  set(leap False)
  if(year_of_four EQUAL 0)
    set(leap True)
  endif()
  string(REPLACE "<leap year>" "${leap}" line "${line}")
  # The day number of January 1st.
  math(EXPR first "365 * (${year} - 1900) + (${year} - 1901) / 4 + 2")
  while(line MATCHES "<January ([0-9]+)>")
    math(EXPR serial "${first} + ${CMAKE_MATCH_1} - 1")
    string(REPLACE "${CMAKE_MATCH_0}" "${serial}" line "${line}")
  endwhile()
  set(${result} "${line}" PARENT_SCOPE)
endfunction()
set(year_found 0)
set(different 0)
set(report "")
# Expand each list once while pairing corresponding records.
foreach(want have IN ZIP_LISTS wanted measured)
  string(FIND "${want}" "${SEPARATOR}" split)
  string(SUBSTRING "${want}" 0 ${split} label)
  # An empty line has an empty label, and CMake finds that in an empty list.
  set(may_differ FALSE)
  set(has_year FALSE)
  if(NOT label STREQUAL "")
    if(label IN_LIST known)
      set(may_differ TRUE)
    endif()
    if(label IN_LIST year_labels)
      set(has_year TRUE)
    endif()
  endif()
  if(has_year)
    math(EXPR year_found "${year_found} + 1")
    set(pattern "${year_line_${label}}")
    line_in_year("${pattern}" "${year_recorded}" recorded)
    if(NOT recorded STREQUAL want)
      message(
        FATAL_ERROR
        "${YEAR_LINES} does not give the reference for ${year_recorded}:\n"
        "  ${recorded}\n  ${want}"
      )
    endif()
    line_in_year("${pattern}" "${year_before}" want)
    if(NOT want STREQUAL have)
      line_in_year("${pattern}" "${year_after}" want)
    endif()
  endif()
  if(NOT want STREQUAL have AND NOT may_differ)
    math(EXPR different "${different} + 1")
    if(different LESS_EQUAL 10)
      string(APPEND report "\n  Visual Basic: ${want}\n  WFC:          ${have}")
    endif()
  endif()
endforeach()
list(LENGTH year_labels year_count)
if(NOT year_found EQUAL year_count)
  message(
    FATAL_ERROR
    "${year_found} lines of the reference have the ${year_count} labels of "
    "${YEAR_LINES}"
  )
endif()
if(different GREATER 0)
  message(
    FATAL_ERROR
    "${different} of ${wanted_count} lines differ from Visual Basic 6:${report}"
  )
endif()
message(STATUS "all ${wanted_count} lines are those of Visual Basic 6")
