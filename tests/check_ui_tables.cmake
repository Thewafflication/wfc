# Fails when a generated source was generated from different evidence than
# the one now in the repository. Line endings are normalized first so a
# checkout that converts them still matches.
# Usage: cmake -DEVIDENCE=<json> -DTABLES=<source> [-DPREFIX=<comment>]
#        [-DSCRIPT=<generator>] -P check_ui_tables.cmake
# PREFIX is the comment marker that starts the hash line (default "//"; "'"
# for Basic); SCRIPT names the generator in the failure message.
if(NOT DEFINED PREFIX)
  set(PREFIX "//")
endif()
if(NOT DEFINED SCRIPT)
  set(SCRIPT "scripts/New-UiControlTables.ps1")
endif()
file(READ "${EVIDENCE}" evidence_text)
string(REPLACE "\r\n" "\n" evidence_text "${evidence_text}")
string(SHA256 actual_hash "${evidence_text}")
file(STRINGS "${TABLES}" lines)
set(recorded_hash "")
foreach(line IN LISTS lines)
  string(FIND "${line}" "${PREFIX}" at)
  if(at EQUAL 0)
    string(LENGTH "${PREFIX}" prefix_length)
    string(SUBSTRING "${line}" ${prefix_length} -1 rest)
    string(STRIP "${rest}" rest)
    if(rest MATCHES "^SHA256: (.*)$")
      set(recorded_hash "${CMAKE_MATCH_1}")
      break()
    endif()
  endif()
endforeach()
if(recorded_hash STREQUAL "")
  message(FATAL_ERROR "${TABLES} has no SHA256 line")
endif()
string(STRIP "${recorded_hash}" recorded_hash)
if(NOT recorded_hash STREQUAL actual_hash)
  message(FATAL_ERROR "${TABLES} is stale: regenerate it with ${SCRIPT}")
endif()
