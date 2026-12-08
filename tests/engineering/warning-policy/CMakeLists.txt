cmake_minimum_required(VERSION 3.28)
project(WfcWarningPolicyCheck LANGUAGES CXX)

# The control compiles the same file using the same warning policy. A
# compiler or fixture setup failure must not count as the expected failure.
foreach(kind IN ITEMS clean deprecated)
  try_compile(
    accepted
    PROJECT WfcWarningFixture
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/fixture"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/${kind}"
    TARGET warning_fixture
    NO_CACHE
    CMAKE_FLAGS "-DFIXTURE_KIND:STRING=${kind}"
    OUTPUT_VARIABLE transcript
  )
  if(kind STREQUAL "clean")
    if(NOT accepted)
      message(FATAL_ERROR "Clean warning-policy control failed:\n${transcript}")
    endif()
  elseif(accepted OR NOT transcript MATCHES "wfc_deprecated_probe")
    message(
      FATAL_ERROR
      "Expected a diagnostic for wfc_deprecated_probe:\n${transcript}"
    )
  elseif(MSVC AND NOT transcript MATCHES "(C4996|deprecated-declarations)")
    message(FATAL_ERROR "Expected an MSVC deprecation error:\n${transcript}")
  elseif(
    NOT MSVC
    AND NOT transcript MATCHES "Werror[=,-]deprecated-declarations"
  )
    message(FATAL_ERROR "Expected a deprecation error:\n${transcript}")
  endif()
endforeach()
message(STATUS "Clean control passed; deprecated use was rejected")
