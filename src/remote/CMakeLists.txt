# Remote debugging (ADR-0017): the server and client of `wfc debug --listen`
# and `--connect` as a library, and the client alone as the program wfc-remote.
#
# WFC adds this folder. It also builds alone, with any C++20 compiler, where
# the rest of WFC does not (a Linux or macOS machine without Wine):
#   cmake -S src/remote -B out/remote && cmake --build out/remote
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.22)
  project(wfc-remote LANGUAGES CXX)
  if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
  endif()
  option(WFC_BUILD_TESTS "Build the tests" ON)
  include(CTest)
  list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
  include(WfcWarnings)
endif()
find_package(Threads REQUIRED)

add_library(
  wfc_remote
  STATIC
  ../debugger/json.cpp
  ../debugger/json.hpp
  channel.cpp
  channel.hpp
  child.cpp
  child.hpp
  client.cpp
  client.hpp
  files.cpp
  files.hpp
  protocol.cpp
  protocol.hpp
  server.cpp
  server.hpp
  socket.cpp
  socket.hpp
  stream.cpp
  stream.hpp
)
target_compile_features(wfc_remote PUBLIC cxx_std_20)
target_include_directories(
  wfc_remote
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
)
target_link_libraries(wfc_remote PUBLIC Threads::Threads)
if(WIN32)
  target_link_libraries(wfc_remote PUBLIC ws2_32)
endif()
wfc_enable_strict_warnings(wfc_remote)
if(COMMAND wsp_enable_hardening)
  wsp_enable_hardening(wfc_remote)
endif()

add_executable(wfc-remote main.cpp)
target_include_directories(
  wfc-remote
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
)
target_link_libraries(wfc-remote PRIVATE wfc_remote)
wfc_enable_strict_warnings(wfc-remote)
if(COMMAND wsp_enable_hardening)
  wsp_enable_hardening(wfc-remote)
endif()

if(BUILD_TESTING AND WFC_BUILD_TESTS)
  add_executable(
    wfc_remote_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/remote/remote_tests.cpp"
  )
  target_link_libraries(wfc_remote_tests PRIVATE wfc_remote)
  wfc_enable_strict_warnings(wfc_remote_tests)
  if(COMMAND wsp_enable_hardening)
    wsp_enable_hardening(wfc_remote_tests)
  endif()
  add_test(NAME TC-ADR0017-remote-unit COMMAND wfc_remote_tests)
  set_tests_properties(
    TC-ADR0017-remote-unit
    PROPERTIES LABELS "unit;debugger" TIMEOUT 180
  )
endif()
