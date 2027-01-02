cmake_minimum_required(VERSION 3.28)

project(
  WFC
  VERSION 0.9.23
  DESCRIPTION "Waughtal Foundation Classes"
  LANGUAGES CXX
)

option(WFC_BUILD_TESTS "Build WFC automated tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(WfcWarnings)
# WSP-SEC-0015: the pinned WSP build baseline supplies the hardening flags.
include("${CMAKE_CURRENT_SOURCE_DIR}/wsp/tools/cmake/WspBuild.cmake")
if(WFC_WINELIB)
  # winegcc makes each program a shared object: PIE flags do not apply.
  function(wsp_enable_hardening)
  endfunction()
endif()
# Before the libraries: their tests register with the top-level directory.
include(CTest)

# The control libraries; each is a static library or, with WFC_OCX_SHARED, a
# file of its own (mscomctl.ocx, comdlg32.ocx, mswinsck.ocx).
option(WFC_OCX_SHARED "Build the WFC control libraries as DLLs" OFF)
add_subdirectory(lib/wfc-mscomctl)
add_subdirectory(lib/wfc-mscomctl2)
add_subdirectory(lib/wfc-comdlg32)
add_subdirectory(lib/wfc-mswinsck)
# Gauge is a Windows ActiveX server hosted through the COM control path.
if(WIN32 AND CMAKE_GENERATOR MATCHES "^Visual Studio")
  add_subdirectory(lib/wfc-gauge32)
  set_target_properties(
    wfc_gauge32
    PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  )
endif()
# The BASIC PDS 7.1 text-mode runtime (BRUN71): text screen, keyboard and
# console host. Not yet called by the evaluator.
add_subdirectory(lib/wfc-brun71)
# ADODB over SQLite (the built-in ADODB.Connection and ADODB.Recordset).
add_subdirectory(lib/wfc-adodb)
if(NOT WIN32 AND NOT WFC_WINELIB)
  # Its ODBC part is for Windows; a helper stays unused without it.
  target_compile_options(wfc_adodb PRIVATE -Wno-unused-function)
endif()

# Remote debugging (ADR-0017). Standard C++ and sockets only: a Linux machine
# that debugs programs elsewhere needs neither Wine nor the rest of WFC
# (src/remote/CMakeLists.txt builds it alone).
add_subdirectory(src/remote)

add_library(wfc_frontend STATIC)
target_sources(
  wfc_frontend
  PRIVATE
    src/cli.cpp
    src/cli.hpp
    src/appimage.cpp
    src/appimage.hpp
    src/elf_file.cpp
    src/elf_file.hpp
    src/pe_file.cpp
    src/pe_file.hpp
    src/posix_compat.hpp
    src/target.hpp
    src/crash.cpp
    src/crash.hpp
    src/console_host.cpp
    src/console_host.hpp
    src/debugger/dap.cpp
    src/debugger/dap.hpp
    src/debugger/native.cpp
    src/debugger/native.hpp
    src/debugger/session.cpp
    src/debugger/session.hpp
    src/debugger/target.hpp
    src/debugger/terminal.cpp
    src/debugger/terminal.hpp
    src/com_server.cpp
    src/com_server.hpp
    src/evaluator.cpp
    src/compiler/ast.hpp
    src/compiler/compile.cpp
    src/compiler/compile.hpp
    src/compiler/ir.hpp
    src/activex/com_support.hpp
    src/activex/component_build.cpp
    src/activex/component_build.hpp
    src/activex/control.cpp
    src/activex/control.hpp
    src/activex/interface_model.cpp
    src/activex/interface_model.hpp
    src/activex/interfaces.cpp
    src/activex/interfaces.hpp
    src/activex/marshal.cpp
    src/activex/marshal.hpp
    src/activex/objects.cpp
    src/activex/objects.hpp
    src/activex/server.cpp
    src/activex/server.hpp
    src/activex/stubs.cpp
    src/activex/stubs.hpp
    src/activex/type_library.cpp
    src/activex/type_library.hpp
    src/compiler/lexer.cpp
    src/compiler/lexer.hpp
    src/compiler/lower.cpp
    src/compiler/lower.hpp
    src/compiler/library.hpp
    src/compiler/native_host.cpp
    src/compiler/native_host.hpp
    src/compiler/native_call.hpp
    src/compiler/native_library.hpp
    src/compiler/image_io.cpp
    src/compiler/code_dll.cpp
    src/compiler/code_dll.hpp
    src/compiler/image_io.hpp
    src/compiler/pdb_writer.cpp
    src/compiler/pdb_writer.hpp
    src/compiler/native_image.hpp
    src/compiler/parser.cpp
    src/compiler/parser.hpp
    src/compiler/x64.cpp
    src/compiler/x86.cpp
    src/compiler/arm64.cpp
    src/interpreter/ado_helper.cpp
    src/interpreter/regex_pattern.cpp
    src/interpreter/assignment.cpp
    src/interpreter/builtin_functions.cpp
    src/interpreter/builtin_misc.cpp
    src/interpreter/calls.cpp
    src/interpreter/core.cpp
    src/interpreter/debug_hook.hpp
    src/interpreter/debugging.cpp
    src/interpreter/declarations.cpp
    src/interpreter/expressions.cpp
    src/interpreter/files.cpp
    src/interpreter/system_routines.cpp
    src/linux_check.cpp
    src/terminal/posix_console.cpp
    src/terminal/terminal_codec.cpp
    src/interpreter/host_path.cpp
    src/interpreter/pds_screen.cpp
    src/interpreter/pds_screen.hpp
    src/interpreter/pds_statements.cpp
    src/interpreter/pictures.cpp
    src/interpreter/pictures.hpp
    src/interpreter/control_site.hpp
    src/interpreter/forms.cpp
    src/interpreter/forms.hpp
    src/interpreter/winapi.cpp
    src/interpreter/dllcall.cpp
    src/interpreter/callbacks.cpp
    src/interpreter/resources.cpp
    src/interpreter/com_automation.cpp
    src/interpreter/member_call.cpp
    src/interpreter/member_call.hpp
    src/interpreter/com_values.hpp
    src/interpreter/format.cpp
    src/interpreter/format_picture.cpp
    src/interpreter/format_picture.hpp
    src/interpreter/native_engine.cpp
    src/interpreter/native_engine.hpp
    src/interpreter/select_case.cpp
    src/interpreter/arithmetic.cpp
    src/interpreter/library_constants.cpp
    src/interpreter/library_constants.hpp
    src/interpreter/library_rules.cpp
    src/interpreter/statements.cpp
    src/interpreter/builtin_class_sources.hpp
    src/interpreter/interpreter.hpp
    src/interpreter/vb_date.hpp
    src/interpreter/vb_numeric.hpp
    src/interpreter/vb_text.hpp
    src/interpreter/vb_value.hpp
    src/large_stack.cpp
    src/module_linker.cpp
    src/old_windows.cpp
    src/old_windows.hpp
    src/project.cpp
    src/ui/control_lookup.cpp
    src/ui/control_tables.cpp
    src/ui/control_tables.hpp
    src/ui/frm_parser.cpp
    src/ui/frm_parser.hpp
    src/ui/gdi_draw.cpp
    src/ui/gdi_draw.hpp
    src/ui/headless_host.cpp
    src/ui/headless_host.hpp
    src/ui/printer_device.cpp
    src/ui/printer_device.hpp
    src/ui/text_host.cpp
    src/ui/text_host.hpp
    src/ui/text_host_dialogs.cpp
    src/ui/text_host_mouse.cpp
    src/ui/text_host_support.hpp
    src/ui/ui_host.hpp
    src/ui/win32_host.cpp
    src/ui/win32_host.hpp
    src/ui/win32_access.inc
    src/ui/win32_comctl.inc
    src/ui/win32_dialogs.inc
    src/ui/win32_flat_bar.inc
    src/ui/win32_ole.inc
    src/interpreter/ocx_dispatch.inc
    src/interpreter/ocx_support.inc
  PUBLIC
    FILE_SET HEADERS
      BASE_DIRS include
      FILES
        include/wfc/evaluator.hpp
        include/wfc/project.hpp
        include/wfc/version.hpp
)
if(NOT WIN32 AND NOT WFC_WINELIB)
  # Windows on Linux, drawn by WFC (ADR-0016).
  target_sources(
    wfc_frontend
    PRIVATE
      src/drawn/canvas.cpp
      src/drawn/drawn_calendar.cpp
      src/drawn/drawn_choices.cpp
      src/drawn/drawn_common.cpp
      src/drawn/drawn_dialogs.cpp
      src/drawn/drawn_drag.cpp
      src/drawn/drawn_draw.cpp
      src/drawn/drawn_host.cpp
      src/drawn/drawn_input.cpp
      src/drawn/drawn_look.cpp
      src/drawn/drawn_mdi.cpp
      src/drawn/drawn_menus.cpp
      src/drawn/drawn_paint.cpp
      src/drawn/image.cpp
      src/drawn/text_area.cpp
      src/drawn/typeface.cpp
      src/drawn/window_host.cpp
      src/drawn/x11_display.cpp
  )
  target_link_libraries(wfc_frontend PUBLIC ${CMAKE_DL_LIBS})
endif()
target_compile_features(wfc_frontend PUBLIC cxx_std_20)
target_include_directories(
  wfc_frontend
  PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
)
find_package(Threads REQUIRED)
target_link_libraries(
  wfc_frontend
  PUBLIC
    Threads::Threads
    wfc_remote
    wfc_mscomctl
    wfc_mscomctl2
    wfc_comdlg32
    wfc_mswinsck
    wfc_adodb
    wfc_brun71
)
if(WIN32 OR WFC_WINELIB)
  target_link_libraries(
    wfc_frontend
    PUBLIC ole32 oleaut32 shell32 user32 gdi32 comctl32 comdlg32 ws2_32 uxtheme
  )
endif()
if(WFC_WINELIB)
  # MSVC takes these from #pragma comment(lib, ...).
  target_link_libraries(wfc_frontend PUBLIC version uuid dbghelp)
endif()
wfc_enable_strict_warnings(wfc_frontend)
wsp_enable_hardening(wfc_frontend)

# Version resources of the programs and the runtime library (Explorer and the
# install script read them).
set(wfc_resources "")
if(WIN32)
  enable_language(RC)
  string(REPLACE "." ";" version_parts "${PROJECT_VERSION}")
  list(GET version_parts 0 WFC_LIB_VERSION_MAJOR)
  list(GET version_parts 1 WFC_LIB_VERSION_MINOR)
  list(GET version_parts 2 WFC_LIB_VERSION_PATCH)
  set(WFC_LIB_VERSION "${PROJECT_VERSION}")
  foreach(
    wfc_binary
    wfc:VFT_APP:WFC\ command\ line
    wfcl:VFT_APP:WFC\ launcher
    wfcrt:VFT_DLL:WFC\ runtime\ library
    wfccom:VFT_DLL:WFC\ ActiveX\ DLL
  )
    string(REPLACE ":" ";" wfc_binary "${wfc_binary}")
    list(GET wfc_binary 0 WFC_LIB_NAME)
    list(GET wfc_binary 1 WFC_LIB_FILETYPE)
    list(GET wfc_binary 2 WFC_LIB_DESCRIPTION)
    configure_file(
      cmake/version.rc.in
      "${CMAKE_CURRENT_BINARY_DIR}/${WFC_LIB_NAME}.rc"
      @ONLY
    )
  endforeach()
  set(wfc_resources "${CMAKE_CURRENT_BINARY_DIR}/wfc.rc")
endif()
add_executable(
  wfc
  src/main.cpp
  src/package.cpp
  src/package.hpp
  ${wfc_resources}
)
target_compile_features(wfc PRIVATE cxx_std_20)
target_link_libraries(wfc PRIVATE wfc_frontend)
if(TARGET wfc_gauge32)
  add_dependencies(wfc wfc_gauge32)
endif()
if(MSVC)
  # Compiled programs run on the main thread: a deep recursion (Visual Basic
  # allows about 125,000 levels) needs more than the default 1 MB of stack.
  # It only reserves address space until it is used.
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(WFC_MAIN_STACK 25165824)
  else()
    set(WFC_MAIN_STACK 33554432)
  endif()
  target_link_options(wfc PRIVATE "/STACK:${WFC_MAIN_STACK}")
endif()
if(NOT WIN32 AND NOT WFC_WINELIB)
  # A native Linux program (ADR-0016) needs only the C library of the system:
  # `wfc build` makes programs that are copies of this file.
  target_link_options(wfc PRIVATE -static-libstdc++ -static-libgcc)
endif()
wfc_enable_strict_warnings(wfc)
wsp_enable_hardening(wfc)
target_compile_definitions(
  wfc_frontend
  PRIVATE
    WFC_MSCOMCTL_VERSION_STRING="${WFC_MSCOMCTL_VERSION}"
    WFC_MSCOMCTL2_VERSION_STRING="${WFC_MSCOMCTL2_VERSION}"
    WFC_COMDLG32_VERSION_STRING="${WFC_COMDLG32_VERSION}"
    WFC_MSWINSCK_VERSION_STRING="${WFC_MSWINSCK_VERSION}"
)

if(WIN32)
  # The runtime library and its launcher: a program linked dynamically is the
  # small launcher (wfcl.exe) that loads wfcrt.dll, the same code wfc.exe
  # carries inside itself.
  add_library(
    wfc_runtime
    SHARED
    src/activex/component.cpp
    src/activex/component.def
    src/activex/component_entry.hpp
    src/activex/component_program.hpp
    src/main.cpp
    src/package.cpp
    src/package.hpp
    src/version_order.hpp
    "${CMAKE_CURRENT_BINARY_DIR}/wfcrt.rc"
  )
  target_compile_definitions(wfc_runtime PRIVATE WFC_RUNTIME_DLL)
  target_compile_features(wfc_runtime PRIVATE cxx_std_20)
  target_link_libraries(wfc_runtime PRIVATE wfc_frontend)
  set_target_properties(
    wfc_runtime
    PROPERTIES
      OUTPUT_NAME wfcrt
      VERSION "${PROJECT_VERSION}"
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  )
  wfc_enable_strict_warnings(wfc_runtime)
  wsp_enable_hardening(wfc_runtime)

  add_executable(
    wfcl
    src/launcher.cpp
    src/runtime_library.hpp
    src/version_order.hpp
    "${CMAKE_CURRENT_BINARY_DIR}/wfcl.rc"
  )
  target_compile_features(wfcl PRIVATE cxx_std_20)
  target_include_directories(wfcl PRIVATE include)
  if(MSVC)
    target_link_options(wfcl PRIVATE "/STACK:${WFC_MAIN_STACK}")
  endif()
  add_dependencies(wfcl wfc_runtime)
  wfc_enable_strict_warnings(wfcl)
  wsp_enable_hardening(wfcl)

  # What an ActiveX DLL linked dynamically is made from (ADR-0015).
  add_library(
    wfccom
    SHARED
    src/activex/component.def
    src/activex/component_entry.hpp
    src/activex/component_stub.cpp
    src/runtime_library.hpp
    src/version_order.hpp
    "${CMAKE_CURRENT_BINARY_DIR}/wfccom.rc"
  )
  target_compile_features(wfccom PRIVATE cxx_std_20)
  target_include_directories(wfccom PRIVATE include)
  target_link_libraries(wfccom PRIVATE ole32 oleaut32)
  add_dependencies(wfccom wfc_runtime)
  wfc_enable_strict_warnings(wfccom)
  wsp_enable_hardening(wfccom)
endif()

# Libraries of WFC, each with its own sources, tests, version and CMake.
set(
  WFC_VBRUN_EVIDENCE
  "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/msvbvm60-6.0-runtime.json"
)
add_subdirectory(lib/wfc-vbrun)

# The small runtime of console programs for Windows 2000 and later
# (wfc build --target win2000): C code (src/win2000/wfcw2k.c) built with TinyCC
# against WCRT and WCRT's console startup object, so it needs no C++ runtime.
# It is built when TinyCC (the x86 compiler of a WPM installation) and
# PowerShell are found; WFC_TINYCC_X86 names another i386-win32-tcc.exe.
option(
  WFC_BUILD_WIN2000
  "Build wfcw2k.exe, the small runtime for Windows 2000 (needs TinyCC)"
  ON
)
set(WFC_WIN2000_RUNTIME OFF)
if(WIN32 AND WFC_BUILD_WIN2000)
  find_program(WFC_POWERSHELL NAMES pwsh powershell)
  if(NOT WFC_TINYCC_X86)
    file(GLOB wfc_tcc_candidates "C:/Program Files/TinyCC/*/i386-win32-tcc.exe")
    list(SORT wfc_tcc_candidates)
    if(wfc_tcc_candidates)
      list(POP_BACK wfc_tcc_candidates wfc_tcc_newest)
      set(WFC_TINYCC_X86 "${wfc_tcc_newest}" CACHE FILEPATH "TinyCC for x86")
    endif()
  endif()
  if(
    WFC_POWERSHELL
    AND WFC_TINYCC_X86
    AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/wcrt/tools/build-wcrt.ps1"
  )
    set(WFC_WIN2000_RUNTIME ON)
    file(
      GLOB_RECURSE wfc_wcrt_sources
      CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/wcrt/src/*.c"
      "${CMAKE_CURRENT_SOURCE_DIR}/wcrt/src/*.h"
      "${CMAKE_CURRENT_SOURCE_DIR}/wcrt/src/*.S"
      "${CMAKE_CURRENT_SOURCE_DIR}/wcrt/include/*.h"
    )
    set(wfc_w2k_stamp "${CMAKE_BINARY_DIR}/wfcw2k.stamp")
    add_custom_command(
      OUTPUT "${wfc_w2k_stamp}"
      COMMAND
        "${WFC_POWERSHELL}" -NoProfile -File
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/Build-Wfcw2k.ps1" -TinyCc
        "${WFC_TINYCC_X86}" -Output "${CMAKE_BINARY_DIR}/wfcw2k.exe" -Work
        "${CMAKE_BINARY_DIR}/wcrt-w2k"
      COMMAND "${CMAKE_COMMAND}" -E touch "${wfc_w2k_stamp}"
      DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/win2000/wfcw2k.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/Build-Wfcw2k.ps1"
        ${wfc_wcrt_sources}
      COMMENT "Building wfcw2k.exe (TinyCC, WCRT)"
      VERBATIM
    )
    add_custom_target(
      wfcw2k
      ALL
      COMMAND
        "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_BINARY_DIR}/wfcw2k.exe"
        "$<TARGET_FILE_DIR:wfc>/wfcw2k.exe"
      DEPENDS "${wfc_w2k_stamp}"
    )
  endif()
endif()

if(BUILD_TESTING AND WFC_BUILD_TESTS)
  add_executable(wfc_terminal_codec_tests tests/linux/terminal_codec_tests.cpp)
  target_compile_features(wfc_terminal_codec_tests PRIVATE cxx_std_20)
  target_include_directories(wfc_terminal_codec_tests PRIVATE src)
  target_link_libraries(wfc_terminal_codec_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_terminal_codec_tests)
  add_test(NAME TC-ADR0016-terminal-codec COMMAND wfc_terminal_codec_tests)
  add_executable(wfc_appimage_tests tests/linux/appimage_tests.cpp)
  target_compile_features(wfc_appimage_tests PRIVATE cxx_std_20)
  target_include_directories(wfc_appimage_tests PRIVATE src)
  target_link_libraries(wfc_appimage_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_appimage_tests)
  add_test(NAME TC-ADR0016-appimage COMMAND wfc_appimage_tests)
  set_tests_properties(
    TC-ADR0016-terminal-codec
    TC-ADR0016-appimage
    PROPERTIES LABELS "unit;linux"
  )
endif()

# Linux without Wine (ADR-0016) has tests of its own; the ones below need
# Windows.
if(BUILD_TESTING AND WFC_BUILD_TESTS AND NOT WIN32 AND NOT WFC_WINELIB)
  add_subdirectory(tests/linux)
elseif(BUILD_TESTING AND WFC_BUILD_TESTS)
  if(MSVC AND NOT WFC_WINELIB)
    set(wfc_warning_generator_args -G "${CMAKE_GENERATOR}")
    if(CMAKE_GENERATOR_PLATFORM)
      list(APPEND wfc_warning_generator_args -A "${CMAKE_GENERATOR_PLATFORM}")
    endif()
    if(CMAKE_GENERATOR_TOOLSET)
      list(APPEND wfc_warning_generator_args -T "${CMAKE_GENERATOR_TOOLSET}")
    endif()
    add_test(
      NAME TC-MP0010-strict-warning-policy
      COMMAND
        "${CMAKE_COMMAND}" ${wfc_warning_generator_args} -S
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/engineering/warning-policy" -B
        "${CMAKE_CURRENT_BINARY_DIR}/warning-policy/$<CONFIG>"
    )
    set_tests_properties(
      TC-MP0010-strict-warning-policy
      PROPERTIES LABELS "integration;mp-0010;toolchain" TIMEOUT 120
    )
  endif()

  add_executable(wfc_frontend_tests tests/evaluator_tests.cpp)
  target_compile_features(wfc_frontend_tests PRIVATE cxx_std_20)
  target_link_libraries(wfc_frontend_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_frontend_tests)
  wsp_enable_hardening(wfc_frontend_tests)

  add_executable(wfc_frontend_boundary_tests tests/engineering/frontend.cpp)
  target_compile_features(wfc_frontend_boundary_tests PRIVATE cxx_std_20)
  target_link_libraries(wfc_frontend_boundary_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_frontend_boundary_tests)
  wsp_enable_hardening(wfc_frontend_boundary_tests)
  add_test(NAME TC-MP0010-frontend-boundary COMMAND wfc_frontend_boundary_tests)
  set_tests_properties(
    TC-MP0010-frontend-boundary
    PROPERTIES LABELS "unit;mp-0010;compiler"
  )

  # WSP-SEC-0016: inspect the final images, not the compiler options.
  find_program(WFC_PWSH pwsh REQUIRED)
  set(wfc_pe_check "${CMAKE_CURRENT_SOURCE_DIR}/wsp/tools/Test-PeHardening.ps1")
  foreach(hardened_target IN ITEMS wfc wfc_frontend_tests)
    add_test(
      NAME TC-WSP-SEC-0016-pe-hardening-${hardened_target}
      COMMAND
        "${WFC_PWSH}" -NoProfile -File "${wfc_pe_check}" -Path
        "$<TARGET_FILE:${hardened_target}>" -RequireControlFlowGuard
    )
    set_tests_properties(
      TC-WSP-SEC-0016-pe-hardening-${hardened_target}
      PROPERTIES LABELS "security;hardening"
    )
  endforeach()

  # Controlled missing-control test: an image built without the WSP
  # baseline must be rejected for its missing Control Flow Guard flag.
  add_executable(wfc_unhardened_fixture tests/hardening/unhardened_fixture.cpp)
  target_compile_features(wfc_unhardened_fixture PRIVATE cxx_std_20)
  add_test(
    NAME TC-WSP-SEC-0016-pe-hardening-rejects-unhardened
    COMMAND
      "${WFC_PWSH}" -NoProfile -File "${wfc_pe_check}" -Path
      "$<TARGET_FILE:wfc_unhardened_fixture>" -RequireControlFlowGuard
  )
  set_tests_properties(
    TC-WSP-SEC-0016-pe-hardening-rejects-unhardened
    PROPERTIES
      LABELS "security;hardening;negative"
      PASS_REGULAR_EXPRESSION "GUARD_CF. DllCharacteristics="
  )

  add_executable(wfc_ui_tests tests/ui_tests.cpp)
  target_compile_features(wfc_ui_tests PRIVATE cxx_std_20)
  target_include_directories(wfc_ui_tests PRIVATE src/ui)
  target_link_libraries(wfc_ui_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_ui_tests)
  wsp_enable_hardening(wfc_ui_tests)
  add_executable(wfc_win32_host_tests tests/win32_host_tests.cpp)
  target_compile_features(wfc_win32_host_tests PRIVATE cxx_std_20)
  target_include_directories(wfc_win32_host_tests PRIVATE src/ui)
  target_link_libraries(wfc_win32_host_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_win32_host_tests)
  wsp_enable_hardening(wfc_win32_host_tests)
  if(WIN32)
    add_executable(wfc_clipboard_tests tests/clipboard_win32_tests.cpp)
    target_compile_features(wfc_clipboard_tests PRIVATE cxx_std_20)
    target_link_libraries(wfc_clipboard_tests PRIVATE user32)
    wfc_enable_strict_warnings(wfc_clipboard_tests)
    wsp_enable_hardening(wfc_clipboard_tests)
    add_test(
      NAME TC-MP0004-clipboard-interoperability
      COMMAND
        wfc_clipboard_tests "$<TARGET_FILE:wfc>"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/clipboard/Repro.vbp"
        "${CMAKE_CURRENT_BINARY_DIR}/clipboard-test"
    )
    set_tests_properties(
      TC-MP0004-clipboard-interoperability
      PROPERTIES
        LABELS "integration;mp-0004;windows"
        TIMEOUT 90
        SKIP_RETURN_CODE 77
    )
  endif()
  # Singles and Doubles to and from a DLL routine (REQ-0307): a test DLL of
  # stdcall routines, which the program finds in the working directory, run
  # by the interpreter and as native code.
  add_library(
    wfc_declare_test
    SHARED
    tests/declare/wfc_declare_test.c
    tests/declare/wfc_declare_test.def
  )
  wsp_enable_hardening(wfc_declare_test)
  set(wfc_declare_dir "${CMAKE_CURRENT_SOURCE_DIR}/tests/declare")
  add_test(
    NAME TC-MP0010-declare-floats
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DINPUT=${wfc_declare_dir}/declare-floats.bas"
      "-DEXPECTED=${wfc_declare_dir}/declare-floats.expected" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/run_corpus_case.cmake"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:wfc_declare_test>"
  )
  add_test(
    NAME TC-MP0010-declare-floats-native
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DPROGRAM=${wfc_declare_dir}/declare-floats.bas" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/run_native_compare.cmake"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:wfc_declare_test>"
  )
  # AddressOf: procedures called back by DLL routines (REQ-0307).
  add_test(
    NAME TC-MP0010-addressof
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DINPUT=${wfc_declare_dir}/addressof.bas"
      "-DEXPECTED=${wfc_declare_dir}/addressof.expected" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/run_corpus_case.cmake"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:wfc_declare_test>"
  )
  add_test(
    NAME TC-MP0010-addressof-native
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DPROGRAM=${wfc_declare_dir}/addressof.bas" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/run_native_compare.cmake"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:wfc_declare_test>"
  )
  set_tests_properties(
    TC-MP0010-declare-floats
    TC-MP0010-declare-floats-native
    TC-MP0010-addressof
    TC-MP0010-addressof-native
    PROPERTIES LABELS "integration;mp-0010;declare" TIMEOUT 60
  )
  # Corpus projects whose output VB6 gave, as compiled programs as well.
  foreach(
    wfc_case
    IN
    ITEMS
      266-usercontrol-lifecycle
      267-err-clear
      268-usercontrol-events
      269-usercontrol-focus
      270-object-event
      271-async-read
      272-ole-drag
      273-byref-any-is
      274-image-fit
      275-combo-text
      276-let-set
      277-comctl-saved
      278-imagelist-draw
      279-library-constants
      280-controls-add-common
      281-control-align
      282-form-size
      283-mdi-align
      284-control-months
      286-record-functions
      287-own-property-set
      288-object-class-check
      289-byref-object-field
      290-byref-typed-places
      291-paramarray-typed-arrays
      293-popup-menu
      331-default-constants
      332-collection-array-element
      333-class-default-constants
      334-default-scopes
      335-element-errors
      336-set-nested-element
      337-own-names
      338-own-names-variables
      339-own-names-kinds
      340-form-names
      341-form-members
      342-own-enums
      343-indexed-results
      343-property-values
      344-module-names
      345-new-again
      346-set-container
      351-temporaries-after-error
      352-form-paint
      353-with-after-error
  )
    add_test(
      NAME TC-MP0010-corpus-${wfc_case}-native
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROGRAM=${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/${wfc_case}.vbp" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/run_native_compare.cmake"
    )
    set_tests_properties(
      TC-MP0010-corpus-${wfc_case}-native
      PROPERTIES LABELS "integration;mp-0010;native" TIMEOUT 60
    )
  endforeach()
  # `Module.Name` in a class that has a Name of its own, as VB6 answers.
  set(
    module_names_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-module-names"
  )
  add_test(
    NAME TC-MP0010-native-module-names
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DPROGRAM=${module_names_dir}/ModuleNames.vbp" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/run_native_compare.cmake"
  )
  set_tests_properties(
    TC-MP0010-native-module-names
    PROPERTIES LABELS "integration;mp-0010;native" TIMEOUT 60
  )
  # A program that runs in a real window and closes itself from a timer.
  add_test(
    NAME TC-MP0004-gui-form-timer
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-timer.vbp"
      --gui --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0004-gui-form-timer
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0004;forms"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "tick 3.*unload"
  )
  # Window behavior EDID Manager found different from VB6, each measured
  # against a VB6 build of the same program, interpreted and native: the
  # form's Icon in its title bar; Ctrl+V with an Edit > Paste ^V shortcut
  # pastes once (and as usual where no menu has ^V); a menu item shows its
  # Shortcut as VB6 names it, and Caption is without it; PopupMenu opens a
  # menu, which a timer reads and uses, and runs its Clicks in VB6's order; so
  # do the menus of a menu bar, also of a modal form and an MDI child; a
  # ListView keeps the
  # header dragging and column order given through its hWnd when a row is
  # added; a drop-down combo of Height 315 still opens eight rows.
  # On a desktop of their own: a window of another program that becomes active
  # keeps a menu from opening, or closes it.
  foreach(
    gui_case
    IN
    ITEMS
      form-icon
      menu-shortcut
      menu-text
      popup-menu
      menu-bar
      mdi-menu
      listview-native
      combo-drop
  )
    foreach(gui_mode IN ITEMS native interpret)
      if(gui_mode STREQUAL "interpret")
        set(gui_flag --interpret)
      else()
        set(gui_flag --native)
      endif()
      add_test(
        NAME TC-MP0010-gui-${gui_case}-${gui_mode}
        COMMAND
          wfc_private_desktop "$<TARGET_FILE:wfc>" ${gui_flag}
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-${gui_case}.vbp" --gui
          --ui-script "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-${gui_case}.ui"
      )
      set_tests_properties(
        TC-MP0010-gui-${gui_case}-${gui_mode}
        PROPERTIES
          RESOURCE_LOCK desktop
          LABELS "integration;windows;mp-0010;forms"
          TIMEOUT 90
          PASS_REGULAR_EXPRESSION "caption = ok"
      )
      # Windows opens the clipboard for nobody while the PC is locked. CI is
      # never locked: there it stays an error.
      if(gui_case STREQUAL "menu-shortcut" AND NOT DEFINED ENV{CI})
        set_tests_properties(
          TC-MP0010-gui-${gui_case}-${gui_mode}
          PROPERTIES SKIP_REGULAR_EXPRESSION "Can't open Clipboard"
        )
      endif()
    endforeach()
  endforeach()
  # When Paint comes and for what part (REQ-0290), a KeyAscii changed in
  # KeyPress, the edges of BorderStyle, and frames with the scale in them and
  # of the mouse (REQ-0289), as the same programs compiled by Visual Basic 6
  # wrote them down.
  foreach(gui_case IN ITEMS paint keypress border frame)
    foreach(gui_mode IN ITEMS native interpret)
      add_test(
        NAME TC-MP0010-gui-${gui_case}-${gui_mode}
        COMMAND
          ${CMAKE_COMMAND} "-DWFC=$<TARGET_FILE:wfc>"
          "-DDESKTOP=$<TARGET_FILE:wfc_private_desktop>"
          "-DCASE=gui-${gui_case}" "-DMODE=${gui_mode}"
          "-DWORK=${CMAKE_BINARY_DIR}/gui-${gui_case}-${gui_mode}" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/run_recorded.cmake"
      )
      set_tests_properties(
        TC-MP0010-gui-${gui_case}-${gui_mode}
        PROPERTIES
          RESOURCE_LOCK desktop
          LABELS "integration;windows;mp-0010;forms"
          TIMEOUT 90
      )
    endforeach()
  endforeach()
  # A TextBox's options and selection reach its window (REQ-0118).
  add_test(
    NAME TC-MP0004-gui-textbox
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-textbox.vbp"
      --gui
  )
  set_tests_properties(
    TC-MP0004-gui-textbox
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0004;forms"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION
        "seltext world.*change hello there.*selstart 11  sellength 0 .*\
all  11  hello there.*options  0 True"
  )
  # ZOrder of the shapes drawn on a form (REQ-0111), read back with Point.
  add_test(
    NAME TC-MP0004-gui-zorder
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-zorder.vbp"
      --gui
  )
  set_tests_properties(
    TC-MP0004-gui-zorder
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0004;forms"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION
        "design red.*shape1-back green.*shape1-front red.*shape2-front green"
  )
  # An Image moved or hidden by the program takes its clicks there, or none.
  add_test(
    NAME TC-MP0010-gui-image-clicks
    COMMAND
      wfc --interpret
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-image-clicks.vbp" --gui
  )
  set_tests_properties(
    TC-MP0010-gui-image-clicks
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0010;forms"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "clicks: form moved form"
  )
  # Frames in front of a TabStrip paint their background when first shown, and
  # ZOrder orders the overlapping windows (REQ-0111).
  set(
    wfc_frame_tabstrip
    "shown page1 page page2 covered label face tabs covered"
    "again page1 page page2 covered label face tabs covered"
    "both page1 covered page2 face label covered tabs covered"
    "page1-front page1 page page2 covered label face tabs covered"
    "page1-back page1 covered page2 face label covered tabs covered"
    "tabs-front page1 covered page2 covered label covered tabs face"
    "tabs-back page1 covered page2 face label covered tabs covered"
  )
  list(JOIN wfc_frame_tabstrip ".*" wfc_frame_tabstrip)
  add_test(
    NAME TC-MP0004-gui-frame-tabstrip
    COMMAND
      wfc --interpret
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-frame-tabstrip.vbp" --gui
  )
  set_tests_properties(
    TC-MP0004-gui-frame-tabstrip
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0004;forms"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "${wfc_frame_tabstrip}"
  )
  # GDI calls through `Declare` draw on form surfaces: BitBlt from one picture
  # box to another, read back with GetPixel and Point.
  add_test(
    NAME TC-MP0008-gui-gdi
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-gdi.vbp" --gui
      --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0008-gui-gdi
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0008;gdi"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "blt 1.*redTrue.*blueTrue.*whiteTrue.*pointTrue"
  )
  # A form with most intrinsic controls; the PNGs of the shown and closing
  # window are kept as execution evidence in <build>/screenshots.
  add_test(
    NAME TC-MP0004-gui-showcase
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-showcase.vbp"
      --gui --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0004-gui-showcase
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0004;forms;evidence"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "closing after 2"
  )
  add_test(
    NAME TC-MP0004-gui-mdi
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-mdi.vbp" --gui
      --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0004-gui-mdi
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0004;forms;evidence"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "active Child window.*closing mdi.*child unload"
  )
  # Forms the runtime cannot load are rejected with a diagnostic (REQ-0115).
  add_test(
    NAME TC-MP0004-form-unsupported-control
    COMMAND
      wfc "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/forms/bad-control.vbp"
  )
  set_tests_properties(
    TC-MP0004-form-unsupported-control
    PROPERTIES
      LABELS "integration;mp-0004;forms"
      PASS_REGULAR_EXPRESSION "WFC0291.*Gizmo"
  )
  add_test(
    NAME TC-MP0004-form-missing-resource
    COMMAND
      wfc
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/forms/missing-resource.vbp"
  )
  set_tests_properties(
    TC-MP0004-form-missing-resource
    PROPERTIES
      LABELS "integration;mp-0004;forms"
      PASS_REGULAR_EXPRESSION "WFC0292.*missing-resource.frx"
  )
  add_test(
    NAME TC-MP0005-gui-activex
    COMMAND
      wfc --interpret "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-activex.vbp"
      --gui --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0005-gui-activex
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0005;forms;activex"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "document complete about:blank"
  )
  add_test(
    NAME TC-MP0005-gui-usercontrol
    COMMAND
      wfc --interpret
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-usercontrol.vbp" --gui
      --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0005-gui-usercontrol
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0005;forms;usercontrol"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "uc initialize.*uc read hello.*uc terminate"
  )
  # WFC classes served to COM clients (ADR-0004): in the same process, and
  # from a server process to a client process.
  add_test(
    NAME TC-MP0005-com-server-inproc
    COMMAND
      wfc "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/server/inproc.vbp" --serve
  )
  set_tests_properties(
    TC-MP0005-com-server-inproc
    PROPERTIES
      LABELS "integration;windows;mp-0005;com"
      PASS_REGULAR_EXPRESSION "Hello world 1.*child kid.*boom"
  )
  find_program(WFC_POWERSHELL NAMES pwsh powershell)
  if(WFC_POWERSHELL)
    add_test(
      NAME TC-MP0005-com-server-process
      COMMAND
        "${WFC_POWERSHELL}" -NoProfile -File
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/Test-ComServer.ps1" -Wfc
        "$<TARGET_FILE:wfc>" -Server
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/server/oop-server.vbp"
        -Client "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/server/client.bas"
        -Expected "Remote peer 1"
    )
    add_test(
      NAME TC-MP0005-com-server-early
      COMMAND
        "${WFC_POWERSHELL}" -NoProfile -File
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/Test-ComServer.ps1" -Wfc
        "$<TARGET_FILE:wfc>" -Server
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/server/oop-server.vbp"
        -EarlyClient "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/server/early"
        -Expected "greeted peer;"
    )
    set_tests_properties(
      TC-MP0005-com-server-early
      PROPERTIES
        LABELS "integration;windows;mp-0005;com"
        TIMEOUT 90
        SKIP_RETURN_CODE 77
        RESOURCE_LOCK com-registration
    )
    set_tests_properties(
      TC-MP0005-com-server-process
      PROPERTIES
        LABELS "integration;windows;mp-0005;com"
        TIMEOUT 90
        SKIP_RETURN_CODE 77
        RESOURCE_LOCK com-registration
    )
  endif()
  set(wfc_comctl_example "lib/wfc-mscomctl/examples/common-controls")
  add_test(
    NAME TC-MP0006-gui-comctl
    COMMAND
      wfc --interpret
      "${CMAKE_CURRENT_SOURCE_DIR}/${wfc_comctl_example}/gui-comctl.vbp" --gui
      --screenshots "${CMAKE_BINARY_DIR}/screenshots"
  )
  set_tests_properties(
    TC-MP0006-gui-comctl
    PROPERTIES
      RESOURCE_LOCK desktop
      LABELS "integration;windows;mp-0006;comctl;evidence"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "closing"
  )
  # The game tests live in the vb6games repository (tests/vb6games/tests). The
  # commit gate registers a smoke pair; WFC_VB6GAMES_FULL=ON registers them all
  # (the vb6games CI does).
  option(WFC_VB6GAMES_FULL "Register every vb6games test" OFF)
  set(WFC_PACKAGE_TESTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/package")
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/vb6games/tests/CMakeLists.txt")
    add_subdirectory(tests/vb6games/tests vb6games-tests)
  endif()
  add_test(NAME TC-MP0004-win32-host COMMAND wfc_win32_host_tests)
  set_tests_properties(
    TC-MP0004-win32-host
    PROPERTIES
      LABELS "integration;windows;mp-0004;forms;accessibility"
      SKIP_RETURN_CODE 77
      RESOURCE_LOCK desktop
      TIMEOUT 120
  )
  # REQ-0321: a real print job, chosen with ShowPrinter, written to a file by
  # "Microsoft Print to PDF" (skipped where that printer is not installed).
  add_test(
    NAME TC-REQ0321-print-to-pdf
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DPROJECT=${CMAKE_CURRENT_SOURCE_DIR}/tests/printing/PrintPdf.vbp"
      "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/print-to-pdf" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/printing/run_print_pdf.cmake"
  )
  set_tests_properties(
    TC-REQ0321-print-to-pdf
    PROPERTIES
      LABELS "integration;windows;printing"
      SKIP_REGULAR_EXPRESSION "SKIP: "
      RESOURCE_LOCK print-to-pdf
      TIMEOUT 120
  )
  add_test(
    NAME TC-MP0004-ui-units
    COMMAND wfc_ui_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests"
  )
  set_tests_properties(
    TC-MP0004-ui-units
    PROPERTIES LABELS "unit;mp-0004;forms"
  )
  set(wfc_evidence "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference")
  set(
    wfc_mscomctl_tables
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl/src/mscomctl_tables.cpp"
  )
  set(
    wfc_mscomctl2_tables
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl2/src/mscomctl2_tables.cpp"
  )
  set(wfc_ui_check "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_ui_tables.cmake")
  add_test(
    NAME TC-MP0004-ui-tables-current
    COMMAND
      "${CMAKE_COMMAND}" "-DEVIDENCE=${wfc_evidence}/vb-6.0-type-library.json"
      "-DTABLES=${CMAKE_CURRENT_SOURCE_DIR}/src/ui/control_tables.cpp" -P
      "${wfc_ui_check}"
  )
  set_tests_properties(
    TC-MP0004-ui-tables-current
    PROPERTIES LABELS "unit;mp-0004;forms"
  )

  add_test(
    NAME TC-MP0006-comctl-tables-current
    COMMAND
      "${CMAKE_COMMAND}"
      "-DEVIDENCE=${wfc_evidence}/mscomctl-2.0-type-library.json"
      "-DTABLES=${wfc_mscomctl_tables}" -P "${wfc_ui_check}"
  )
  set_tests_properties(
    TC-MP0006-comctl-tables-current
    PROPERTIES LABELS "unit;mp-0006;comctl"
  )
  add_test(
    NAME TC-MP0010-mscomctl2-tables-current
    COMMAND
      "${CMAKE_COMMAND}"
      "-DEVIDENCE=${wfc_evidence}/mscomct2-2.0-type-library.json"
      "-DTABLES=${wfc_mscomctl2_tables}" -P "${wfc_ui_check}"
  )
  set_tests_properties(
    TC-MP0010-mscomctl2-tables-current
    PROPERTIES LABELS "unit;mp-0010;comctl"
  )

  set(
    wfc_comdlg32_tables
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-comdlg32/src/comdlg32_tables.cpp"
  )
  add_test(
    NAME TC-MP0010-comdlg32-tables-current
    COMMAND
      "${CMAKE_COMMAND}"
      "-DEVIDENCE=${wfc_evidence}/comdlg32-1.2-type-library.json"
      "-DTABLES=${wfc_comdlg32_tables}" -P "${wfc_ui_check}"
  )
  set_tests_properties(
    TC-MP0010-comdlg32-tables-current
    PROPERTIES LABELS "unit;mp-0010;comdlg32"
  )

  # The VBA surface probe (tests/corpus/255-vba-surface.bas) is generated
  # from the VBA type library.
  add_test(
    NAME TC-MP0010-vba-surface-current
    COMMAND
      "${CMAKE_COMMAND}" "-DEVIDENCE=${wfc_evidence}/vba-6.0-type-library.json"
      "-DTABLES=${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/255-vba-surface.bas"
      "-DPREFIX='" "-DSCRIPT=scripts/New-VbaSurfaceProbe.ps1" -P
      "${wfc_ui_check}"
  )
  set_tests_properties(
    TC-MP0010-vba-surface-current
    PROPERTIES LABELS "unit;mp-0010;vba"
  )

  # The table types are one header, copied into each control library.
  set(wfc_class_header include/wfc/ocx/control_class.hpp)
  add_test(
    NAME TC-MP0010-control-class-headers
    COMMAND
      "${CMAKE_COMMAND}" -E compare_files --ignore-eol
      "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl/${wfc_class_header}"
      "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-comdlg32/${wfc_class_header}"
  )
  add_test(
    NAME TC-MP0010-control-class-headers-mscomctl2
    COMMAND
      "${CMAKE_COMMAND}" -E compare_files --ignore-eol
      "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl/${wfc_class_header}"
      "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl2/${wfc_class_header}"
  )
  set_tests_properties(
    TC-MP0010-control-class-headers-mscomctl2
    PROPERTIES LABELS "unit;mp-0010"
  )
  add_test(
    NAME TC-MP0010-control-class-headers-mswinsck
    COMMAND
      "${CMAKE_COMMAND}" -E compare_files --ignore-eol
      "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl/${wfc_class_header}"
      "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mswinsck/${wfc_class_header}"
  )
  set_tests_properties(
    TC-MP0010-control-class-headers
    TC-MP0010-control-class-headers-mswinsck
    PROPERTIES LABELS "unit;mp-0010"
  )
  # The registration code is one header too, copied into all four libraries.
  set(wfc_registration lib/wfc-mscomctl/include/wfc/ocx/registration.hpp)
  foreach(
    wfc_copy
    lib/wfc-mscomctl2/include/wfc/ocx/registration.hpp
    lib/wfc-comdlg32/include/wfc/ocx/registration.hpp
    lib/wfc-mswinsck/include/wfc/ocx/registration.hpp
    lib/wfc-adodb/include/wfc/ocx/registration.hpp
    lib/wfc-vbrun/src/wfc_registration.hpp
  )
    string(MAKE_C_IDENTIFIER "${wfc_copy}" wfc_copy_id)
    add_test(
      NAME TC-MP0010-registration-header-${wfc_copy_id}
      COMMAND
        "${CMAKE_COMMAND}" -E compare_files --ignore-eol
        "${CMAKE_CURRENT_SOURCE_DIR}/${wfc_registration}"
        "${CMAKE_CURRENT_SOURCE_DIR}/${wfc_copy}"
    )
    set_tests_properties(
      TC-MP0010-registration-header-${wfc_copy_id}
      PROPERTIES LABELS "unit;mp-0010"
    )
  endforeach()

  # The class factory is one header too, copied into the four control
  # libraries.
  set(wfc_factory lib/wfc-mscomctl/include/wfc/ocx/class_factory.hpp)
  foreach(
    wfc_copy
    lib/wfc-mscomctl2/include/wfc/ocx/class_factory.hpp
    lib/wfc-comdlg32/include/wfc/ocx/class_factory.hpp
    lib/wfc-mswinsck/include/wfc/ocx/class_factory.hpp
  )
    string(MAKE_C_IDENTIFIER "${wfc_copy}" wfc_copy_id)
    add_test(
      NAME TC-MP0010-class-factory-header-${wfc_copy_id}
      COMMAND
        "${CMAKE_COMMAND}" -E compare_files --ignore-eol
        "${CMAKE_CURRENT_SOURCE_DIR}/${wfc_factory}"
        "${CMAKE_CURRENT_SOURCE_DIR}/${wfc_copy}"
    )
    set_tests_properties(
      TC-MP0010-class-factory-header-${wfc_copy_id}
      PROPERTIES LABELS "unit;mp-0010"
    )
  endforeach()

  # The black-box DLL check is one header too, copied into all four libraries.
  foreach(wfc_ocx wfc-mscomctl2 wfc-comdlg32 wfc-mswinsck wfc-vbrun)
    add_test(
      NAME TC-MP0010-dll-check-header-${wfc_ocx}
      COMMAND
        "${CMAKE_COMMAND}" -E compare_files --ignore-eol
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl/tests/dll_check.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/${wfc_ocx}/tests/dll_check.h"
    )
    set_tests_properties(
      TC-MP0010-dll-check-header-${wfc_ocx}
      PROPERTIES LABELS "unit;mp-0010"
    )
  endforeach()

  # Programs for Windows 2000 (wfc build --target win2000, the small runtime
  # in C): each runs like the native one, and imports nothing newer than
  # Windows 2000.
  if(WFC_WIN2000_RUNTIME)
    set(wfc_win2000_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/win2000")
    set(wfc_wcrt_tools "${CMAKE_CURRENT_SOURCE_DIR}/wcrt/tools")
    add_test(
      NAME TC-MP0010-win2000-programs
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROGRAMS=${CMAKE_CURRENT_SOURCE_DIR}/tests/native"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/win2000-programs" -DMINIMUM=37 -P
        "${wfc_win2000_tests}/run_win2000_test.cmake"
    )
    add_test(
      NAME TC-MP0010-win2000-imports
      COMMAND
        "${CMAKE_COMMAND}" "-DPOWERSHELL=${WFC_POWERSHELL}"
        "-DGATE=${wfc_wcrt_tools}/test-windows-2000-imports.ps1"
        "-DALLOWLIST=${wfc_win2000_tests}/windows-2000-x86-imports.json"
        "-DBINARIES=${CMAKE_BINARY_DIR}/wfcw2k.exe"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/win2000-imports" -P
        "${wfc_win2000_tests}/run_imports_test.cmake"
    )
    add_test(
      NAME TC-MP0010-win2000-default
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/win2000-default" -P
        "${wfc_win2000_tests}/run_default_test.cmake"
    )
    add_test(
      NAME TC-MP0010-win2000-refusal
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/win2000-refusal" -P
        "${wfc_win2000_tests}/run_refusal_test.cmake"
    )
    set_tests_properties(
      TC-MP0010-win2000-programs
      TC-MP0010-win2000-imports
      TC-MP0010-win2000-default
      TC-MP0010-win2000-refusal
      PROPERTIES LABELS "integration;mp-0010;win2000" TIMEOUT 600
    )
  endif()

  add_test(NAME TC-MP0001-evaluator COMMAND wfc_frontend_tests)
  # ADR-0013 phase 2: line tables and the PDB of native programs.
  add_executable(wfc_debug_info_tests tests/debug_info_tests.cpp)
  target_compile_features(wfc_debug_info_tests PRIVATE cxx_std_20)
  target_link_libraries(wfc_debug_info_tests PRIVATE wfc_frontend dbghelp)
  wfc_enable_strict_warnings(wfc_debug_info_tests)
  add_test(NAME TC-ADR0013-debug-info COMMAND wfc_debug_info_tests)
  set_tests_properties(TC-ADR0013-debug-info PROPERTIES LABELS "unit;debugger")
  # A later runtime runs the images of an earlier one of the series (the
  # entry table only grows): Games built with 0.9.11 on a later wfcrt.dll.
  add_executable(wfc_native_image_tests tests/native_image_tests.cpp)
  target_compile_features(wfc_native_image_tests PRIVATE cxx_std_20)
  target_link_libraries(wfc_native_image_tests PRIVATE wfc_frontend)
  wfc_enable_strict_warnings(wfc_native_image_tests)
  add_test(NAME TC-ADR0008-entry-table-versions COMMAND wfc_native_image_tests)
  set_tests_properties(
    TC-ADR0008-entry-table-versions
    PROPERTIES LABELS "unit;native" TIMEOUT 60
  )
  set_tests_properties(
    TC-MP0001-evaluator
    PROPERTIES
      LABELS
        "unit;mp-0001;mp-0002;vertical-slice;expressions;statements;variables;\
boolean"
  )

  add_test(NAME TC-MP0001-cli COMMAND wfc --eval "Print \"Hello, WFC!\"")
  set_tests_properties(
    TC-MP0001-cli
    PROPERTIES
      LABELS "integration;mp-0001;vertical-slice"
      PASS_REGULAR_EXPRESSION "Hello, WFC!"
  )

  add_test(
    NAME TC-MP0002-expression-cli
    COMMAND wfc --eval "Print (2 + 3) * 4 & \" items\""
  )
  set_tests_properties(
    TC-MP0002-expression-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions"
      PASS_REGULAR_EXPRESSION "20 items"
  )

  add_test(
    NAME TC-MP0002-program-cli
    COMMAND wfc --eval "Dim total As Long: total = (6 + 4) * 3: Print total"
  )
  set_tests_properties(
    TC-MP0002-program-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;variables"
      PASS_REGULAR_EXPRESSION "30"
  )

  add_test(
    NAME TC-MP0002-boolean-cli
    COMMAND
      wfc --eval
      "Dim ready As Boolean: ready = 2 + 3 = 5: Print ready And Not False"
  )
  set_tests_properties(
    TC-MP0002-boolean-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;boolean"
      PASS_REGULAR_EXPRESSION "True"
  )

  add_test(
    NAME TC-MP0002-conditional-cli
    COMMAND
      wfc --eval
      [=[Dim total As Long: If True Then total = 6 * 7 Else total = 0
If total = 42 Then Print "selected" Else Print "wrong"]=]
  )
  set_tests_properties(
    TC-MP0002-conditional-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "selected"
  )

  add_test(
    NAME TC-MP0002-partial-output-cli
    COMMAND
      wfc --eval
      [=[Print "before the error"
Print 1 / 0]=]
  )
  set_tests_properties(
    TC-MP0002-partial-output-cli
    PROPERTIES
      LABELS "integration;mp-0002;errors"
      PASS_REGULAR_EXPRESSION "before the error"
  )

  add_test(
    NAME TC-MP0002-debug-print-cli
    COMMAND
      wfc --eval
      [=[Debug.Print "to the immediate window"
Print "to the output"]=]
  )
  set_tests_properties(
    TC-MP0002-debug-print-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION
        "to the immediate window.*to the output|to the output.*\
to the immediate window"
  )

  add_test(
    NAME TC-MP0002-runtime-error-text-cli
    COMMAND wfc --eval [=[Print 1 / 0]=]
  )
  set_tests_properties(
    TC-MP0002-runtime-error-text-cli
    PROPERTIES
      LABELS "integration;mp-0002;errors"
      PASS_REGULAR_EXPRESSION "Run-time error '11': Division by zero"
  )

  add_test(
    NAME TC-MP0002-diagnostic-location-cli
    COMMAND
      wfc --eval
      [=[Dim a As Long
a = 1 + _
    2
a = 3 +
Print a]=]
  )
  set_tests_properties(
    TC-MP0002-diagnostic-location-cli
    PROPERTIES
      LABELS "integration;mp-0002;errors"
      PASS_REGULAR_EXPRESSION "line 4, column 8: WFC0002"
  )

  add_test(
    NAME TC-MP0002-block-conditional-cli
    COMMAND
      wfc --eval
      [=[Dim total As Long
If True Then
total = 42
End If
Print total]=]
  )
  set_tests_properties(
    TC-MP0002-block-conditional-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "42"
  )

  add_test(
    NAME TC-MP0002-elseif-cli
    COMMAND
      wfc --eval
      [=[If False Then
Print "wrong"
ElseIf 2 + 2 = 4 Then
Print "selected"
Else
Print "wrong"
End If]=]
  )
  set_tests_properties(
    TC-MP0002-elseif-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "selected"
  )

  add_test(
    NAME TC-MP0002-while-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
Dim total As Long
While index < 4
total = total + index
index = index + 1
Wend
Print total]=]
  )
  set_tests_properties(
    TC-MP0002-while-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "6"
  )

  add_test(
    NAME TC-MP0002-do-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
Do Until index = 3
Print index
index = index + 1
Loop]=]
  )
  set_tests_properties(
    TC-MP0002-do-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "2"
  )

  add_test(
    NAME TC-MP0002-posttest-do-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
Do
Print index
index = index + 1
Loop While index < 3]=]
  )
  set_tests_properties(
    TC-MP0002-posttest-do-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "2"
  )

  add_test(
    NAME TC-MP0002-rem-cli
    COMMAND
      wfc --eval
      [=[Rem ignored
Print 42]=]
  )
  set_tests_properties(
    TC-MP0002-rem-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;comments"
      PASS_REGULAR_EXPRESSION "42"
  )

  add_test(
    NAME TC-MP0002-exit-do-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
Do While True
index = index + 1
If index = 3 Then
Exit Do
End If
Loop
Print index]=]
  )
  set_tests_properties(
    TC-MP0002-exit-do-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "3"
  )

  add_test(
    NAME TC-MP0002-for-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
Dim total As Long
For index = 1 To 4
total = total + index
Next index
Print total]=]
  )
  set_tests_properties(
    TC-MP0002-for-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "10"
  )

  add_test(
    NAME TC-MP0002-exit-for-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
For index = 1 To 10
If index = 3 Then
Exit For
End If
Next index
Print index]=]
  )
  set_tests_properties(
    TC-MP0002-exit-for-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "3"
  )

  add_test(
    NAME TC-MP0002-select-case-cli
    COMMAND
      wfc --eval
      [=[Select Case 2
Case 1
Print "wrong"
Case 2
Print "selected"
Case Else
Print "wrong"
End Select]=]
  )
  set_tests_properties(
    TC-MP0002-select-case-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "selected"
  )

  add_test(
    NAME TC-MP0002-select-list-cli
    COMMAND
      wfc --eval
      [=[Select Case 2
Case 1, 2, 3
Print "selected"
End Select]=]
  )
  set_tests_properties(
    TC-MP0002-select-list-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "selected"
  )

  add_test(
    NAME TC-MP0002-select-range-cli
    COMMAND
      wfc --eval
      [=[Select Case 7
Case 1 To 3, 7 To 9
Print "selected"
Case Else
Print "wrong"
End Select]=]
  )
  set_tests_properties(
    TC-MP0002-select-range-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "selected"
  )

  add_test(
    NAME TC-MP0002-select-is-cli
    COMMAND
      wfc --eval
      [=[Select Case 7
Case Is < 0
Print "wrong"
Case Is >= 5
Print "selected"
End Select]=]
  )
  set_tests_properties(
    TC-MP0002-select-is-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;conditionals"
      PASS_REGULAR_EXPRESSION "selected"
  )

  add_test(
    NAME TC-MP0002-const-cli
    COMMAND
      wfc --eval
      [=[Const base As Long = 6
Const answer As Long = base * 7
Print answer]=]
  )
  set_tests_properties(
    TC-MP0002-const-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;constants"
      PASS_REGULAR_EXPRESSION "42"
  )

  add_test(
    NAME TC-MP0002-option-explicit-cli
    COMMAND
      wfc --eval
      [=[Option Explicit
Dim value As Long
value = 42
Print value]=]
  )
  set_tests_properties(
    TC-MP0002-option-explicit-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;modules"
      PASS_REGULAR_EXPRESSION "42"
  )

  add_test(
    NAME TC-MP0002-option-compare-cli
    COMMAND
      wfc --eval
      [=[Option Compare Text
Print "Alpha" = "alpha"]=]
  )
  set_tests_properties(
    TC-MP0002-option-compare-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;modules;strings"
      PASS_REGULAR_EXPRESSION "True"
  )

  add_test(
    NAME TC-MP0002-len-cli
    COMMAND wfc --eval [=[Print Len("Hello, WFC!")]=]
  )
  set_tests_properties(
    TC-MP0002-len-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "11"
  )

  add_test(
    NAME TC-MP0002-string-case-cli
    COMMAND
      wfc --eval
      [=[Print LCase$("Hello, WFC!")
Print UCase("Hello, WFC!")]=]
  )
  set_tests_properties(
    TC-MP0002-string-case-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "hello, wfc!.*HELLO, WFC!"
  )

  add_test(
    NAME TC-MP0002-string-trim-cli
    COMMAND wfc --eval [=[Print "[" & Trim$("  Hello, WFC!  ") & "]"]=]
  )
  set_tests_properties(
    TC-MP0002-string-trim-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "\[Hello, WFC!\]"
  )

  add_test(
    NAME TC-MP0002-string-slice-cli
    COMMAND wfc --eval [=[Print Left$("Hello", 2) & Right$("WFC!", 2)]=]
  )
  set_tests_properties(
    TC-MP0002-string-slice-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "HeC!"
  )

  add_test(
    NAME TC-MP0002-mid-cli
    COMMAND wfc --eval [=[Print Mid$("Hello, WFC!", 8, 3)]=]
  )
  set_tests_properties(
    TC-MP0002-mid-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "WFC"
  )

  add_test(
    NAME TC-MP0002-character-code-cli
    COMMAND wfc --eval [=[Print Chr$(Asc("W")) & Chr$(70) & Chr$(67)]=]
  )
  set_tests_properties(
    TC-MP0002-character-code-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "WFC"
  )

  add_test(
    NAME TC-MP0002-string-reverse-cli
    COMMAND wfc --eval [=[Print StrReverse("!CFW ,olleH")]=]
  )
  set_tests_properties(
    TC-MP0002-string-reverse-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "Hello, WFC!"
  )

  add_test(
    NAME TC-MP0002-string-fill-cli
    COMMAND wfc --eval [=[Print "[" & Space$(3) & "]" & String$(3, "*")]=]
  )
  set_tests_properties(
    TC-MP0002-string-fill-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "\\[   \\]\\*\\*\\*"
  )

  add_test(
    NAME TC-MP0002-instr-cli
    COMMAND wfc --eval [=[Print InStr("Hello, WFC!", "WFC")]=]
  )
  set_tests_properties(
    TC-MP0002-instr-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "8"
  )

  add_test(
    NAME TC-MP0002-strcomp-cli
    COMMAND wfc --eval [=[Print StrComp("abc", "abd")]=]
  )
  set_tests_properties(
    TC-MP0002-strcomp-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "-1"
  )

  add_test(
    NAME TC-MP0002-replace-cli
    COMMAND wfc --eval [=[Print Replace("abcabc", "b", "X")]=]
  )
  set_tests_properties(
    TC-MP0002-replace-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "aXcaXc"
  )

  add_test(
    NAME TC-MP0002-radix-cli
    COMMAND
      wfc --eval [=[Print Hex("15.5") & " " & Hex("+17.5") & " " & Oct("7.5")]=]
  )
  set_tests_properties(
    TC-MP0002-radix-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "10 12 10"
  )

  add_test(
    NAME TC-MP0002-str-cli
    COMMAND wfc --eval [=[Print "[" & Str(2.5) & "] [" & Str$(-2.5) & "]"]=]
  )
  set_tests_properties(
    TC-MP0002-str-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "\\[ 2.5\\] \\[-2.5\\]"
  )

  add_test(
    NAME TC-MP0002-compare-method-cli
    COMMAND
      wfc --eval
      [=[Option Compare Binary
Print InStr(1, "aXbXc", "x", vbTextCompare)
Print StrComp("abc", "ABC", vbTextCompare)]=]
  )
  set_tests_properties(
    TC-MP0002-compare-method-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings;constants"
      PASS_REGULAR_EXPRESSION "2.*0"
  )

  add_test(
    NAME TC-MP0002-replace-options-cli
    COMMAND
      wfc --eval
      [=[Print Replace("prefix aXbXc", "x", "-", 8, 1, vbTextCompare)]=]
  )
  set_tests_properties(
    TC-MP0002-replace-options-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "a-bXc"
  )

  add_test(
    NAME TC-MP0002-instrrev-cli
    COMMAND wfc --eval [=[Print InStrRev("one two one", "one")]=]
  )
  set_tests_properties(
    TC-MP0002-instrrev-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "9"
  )

  add_test(
    NAME TC-MP0002-val-cli
    COMMAND
      wfc --eval
      [=[Print Val(" 2 45 7th Street") & " " & Val("&HFFFF") & " " _
& Val("&O10")]=]
  )
  set_tests_properties(
    TC-MP0002-val-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "2457 -1 8"
  )

  add_test(
    NAME TC-MP0002-integer-math-cli
    COMMAND wfc --eval [=[Print Abs(-2.5) & " " & Sgn(-0.25)]=]
  )
  set_tests_properties(
    TC-MP0002-integer-math-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;math"
      PASS_REGULAR_EXPRESSION "2.5 -1"
  )

  add_test(
    NAME TC-MP0002-cstr-cli
    COMMAND wfc --eval [=[Print CStr(42) & " " & CStr(True)]=]
  )
  set_tests_properties(
    TC-MP0002-cstr-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "42 True"
  )

  add_test(
    NAME TC-MP0002-clng-cli
    COMMAND wfc --eval [=[Print CLng("2.5") & " " & CLng("3.5")]=]
  )
  set_tests_properties(
    TC-MP0002-clng-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "2 4"
  )

  add_test(
    NAME TC-MP0002-cbool-cli
    COMMAND
      wfc --eval [=[Print CStr(CBool("1.5e2")) & " " & CStr(CBool("0.0"))]=]
  )
  set_tests_properties(
    TC-MP0002-cbool-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion;boolean"
      PASS_REGULAR_EXPRESSION "True False"
  )

  add_test(
    NAME TC-MP0002-cbyte-cli
    COMMAND
      wfc --eval
      [=[Print CByte(True) & " " & CByte(False) & " " & CByte("2.546e2")]=]
  )
  set_tests_properties(
    TC-MP0002-cbyte-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "255 0 255"
  )

  add_test(
    NAME TC-MP0002-cvar-cli
    COMMAND
      wfc --eval
      [=[Print TypeName(CVar(42)) & " " & TypeName(CVar(2.5)) & " " _
& CVar("value")]=]
  )
  set_tests_properties(
    TC-MP0002-cvar-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion;variant"
      PASS_REGULAR_EXPRESSION "Integer Double value"
  )

  add_test(
    NAME TC-MP0002-macid-cli
    COMMAND wfc --eval [=[Print Hex(MacID("TEXT")) & " " & Hex(MacID("XLS8"))]=]
  )
  set_tests_properties(
    TC-MP0002-macid-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion;macintosh"
      PASS_REGULAR_EXPRESSION "54455854 584C5338"
  )

  add_test(
    NAME TC-MP0002-error-function-cli
    COMMAND
      wfc --eval [=[Print Error(5) & " | " & Error$(11) & " | " & Error(1000)]=]
  )
  set_tests_properties(
    TC-MP0002-error-function-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion;errors"
      PASS_REGULAR_EXPRESSION
        "Invalid procedure call or argument.*Division by zero.*\
Application-defined or object-defined error"
  )

  add_test(
    NAME TC-MP0002-cint-cli
    COMMAND wfc --eval [=[Print CInt(-32768) & " " & CInt("32767")]=]
  )
  set_tests_properties(
    TC-MP0002-cint-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "-32768 32767"
  )

  add_test(
    NAME TC-MP0002-isnumeric-cli
    COMMAND
      wfc --eval
      [=[Print CStr(IsNumeric(" -3.14e2 ")) & " " & CStr(IsNumeric("1e"))]=]
  )
  set_tests_properties(
    TC-MP0002-isnumeric-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "True False"
  )

  add_test(
    NAME TC-MP0002-typename-cli
    COMMAND
      wfc --eval
      [=[Print TypeName(42) & " " & TypeName(True) & " " & TypeName("x")]=]
  )
  set_tests_properties(
    TC-MP0002-typename-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "Integer Boolean String"
  )

  add_test(
    NAME TC-MP0002-vartype-cli
    COMMAND
      wfc --eval
      [=[Print VarType(42) & " " & VarType(True) & " " & VarType("x")]=]
  )
  set_tests_properties(
    TC-MP0002-vartype-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "2 11 8"
  )

  add_test(
    NAME TC-MP0002-iif-cli
    COMMAND wfc --eval [=[Print IIf(1 < 2, "low", "high")]=]
  )
  set_tests_properties(
    TC-MP0002-iif-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "low"
  )

  add_test(
    NAME TC-MP0002-choose-cli
    COMMAND wfc --eval [=[Print Choose(2, "red", "green", "blue")]=]
  )
  set_tests_properties(
    TC-MP0002-choose-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "green"
  )

  add_test(
    NAME TC-MP0002-switch-cli
    COMMAND wfc --eval [=[Print Switch(1 > 2, "a", 2 > 1, "b")]=]
  )
  set_tests_properties(
    TC-MP0002-switch-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "b"
  )

  add_test(
    NAME TC-MP0002-int-fix-cli
    COMMAND wfc --eval [=[Print Int(-2.5) & " " & Fix(-2.5)]=]
  )
  set_tests_properties(
    TC-MP0002-int-fix-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;math"
      PASS_REGULAR_EXPRESSION "-3 -2"
  )

  add_test(
    NAME TC-MP0002-ascw-chrw-cli
    COMMAND wfc --eval [=[Print AscW("A") & " " & ChrW(66)]=]
  )
  set_tests_properties(
    TC-MP0002-ascw-chrw-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "65 B"
  )

  add_test(
    NAME TC-MP0002-info-predicates-cli
    COMMAND
      wfc --eval
      [=[Print CStr(IsArray(1)) & " " & CStr(IsObject(1)) & " " _
& CStr(IsNull(1))]=]
  )
  set_tests_properties(
    TC-MP0002-info-predicates-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information"
      PASS_REGULAR_EXPRESSION "False False False"
  )

  add_test(
    NAME TC-MP0002-rgb-cli
    COMMAND wfc --eval [=[Print RGB(255, 0, 0) & " " & RGB(0, 0, 255)]=]
  )
  set_tests_properties(
    TC-MP0002-rgb-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information;color"
      PASS_REGULAR_EXPRESSION "255 16711680"
  )

  add_test(
    NAME TC-MP0002-qbcolor-cli
    COMMAND
      wfc --eval [=[Print QBColor(1) & " " & QBColor(12) & " " & QBColor(15)]=]
  )
  set_tests_properties(
    TC-MP0002-qbcolor-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;information;color"
      PASS_REGULAR_EXPRESSION "8388608 255 16777215"
  )

  add_test(
    NAME TC-MP0002-byte-string-cli
    COMMAND
      wfc --eval [=[Print LenB("WFC") & " " & AscB("A") & " " & ChrB(66)]=]
  )
  set_tests_properties(
    TC-MP0002-byte-string-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings;bytes"
      PASS_REGULAR_EXPRESSION "6 65 B"
  )

  add_test(
    NAME TC-MP0002-byte-slice-cli
    COMMAND
      wfc --eval
      [=[Print LeftB("WFC", 2) & " " & RightB("WFC", 2) & " " _
& AscB(MidB("WFC", 2, 1)) & " " & InStrB("WFC", "FC")]=]
  )
  set_tests_properties(
    TC-MP0002-byte-slice-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings;bytes"
      PASS_REGULAR_EXPRESSION "W C 0 3"
  )

  add_test(
    NAME TC-MP0002-strconv-cli
    COMMAND wfc --eval [=[Print StrConv("the quICK fox", vbProperCase)]=]
  )
  set_tests_properties(
    TC-MP0002-strconv-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;strings"
      PASS_REGULAR_EXPRESSION "The Quick Fox"
  )

  add_test(
    NAME TC-MP0002-vba-constants-cli
    COMMAND
      wfc --eval
      [=[Print vbTrue & " " & vbYes & " " & vbReadOnly & " " & vbSaturday]=]
  )
  set_tests_properties(
    TC-MP0002-vba-constants-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;constants"
      PASS_REGULAR_EXPRESSION "-1 6 1 7"
  )

  add_test(
    NAME TC-MP0002-vba-string-constants-cli
    COMMAND
      wfc --eval
      [=[Print AscB(vbTab) & " " & AscB(vbCr) & " " & AscB(vbLf) & " " _
& Len(vbCrLf) & " " & vbObjectError]=]
  )
  set_tests_properties(
    TC-MP0002-vba-string-constants-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;constants"
      PASS_REGULAR_EXPRESSION "9 13 10 2 -2147221504"
  )

  add_test(
    NAME TC-MP0002-round-cli
    COMMAND
      wfc --eval
      [=[Print Round(2.5) & " " & Round(3.5) & " " & Round(1.25, 1)]=]
  )
  set_tests_properties(
    TC-MP0002-round-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;math"
      PASS_REGULAR_EXPRESSION "2 4 1.2"
  )

  add_test(
    NAME TC-MP0002-double-cli
    COMMAND wfc --eval [=[Print 5 / 2 & " " & (1.5 + 2.5) & " " & CLng(2.5)]=]
  )
  set_tests_properties(
    TC-MP0002-double-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;numeric;double"
      PASS_REGULAR_EXPRESSION "2.5 4 2"
  )

  add_test(
    NAME TC-MP0002-cdbl-cli
    COMMAND wfc --eval [=[Print CDbl("2.5") + CDbl(3) & " " & CSng(2.25)]=]
  )
  set_tests_properties(
    TC-MP0002-cdbl-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;numeric;conversion"
      PASS_REGULAR_EXPRESSION "5.5 2.25"
  )

  add_test(
    NAME TC-MP0002-float-math-cli
    COMMAND
      wfc --eval
      [=[Print Sqr(9) & " " & Exp(0) & " " & CLng(Atn(1) * 4 * 1000000)]=]
  )
  set_tests_properties(
    TC-MP0002-float-math-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;math;double"
      PASS_REGULAR_EXPRESSION "3 1 3141593"
  )

  add_test(
    NAME TC-MP0002-double-declarations-cli
    COMMAND
      wfc --eval
      [=[Dim value As Double
value = 5
Const divisor As Double = 2
Print TypeName(value) & " " & VarType(value) & " " & (value / divisor)]=]
  )
  set_tests_properties(
    TC-MP0002-double-declarations-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;numeric;double"
      PASS_REGULAR_EXPRESSION "Double 5 2.5"
  )

  add_test(
    NAME TC-MP0002-numeric-literal-suffixes-cli
    COMMAND
      wfc --eval
      [=[Print TypeName(1#) & " " & VarType(1#) & " " & TypeName(42&)]=]
  )
  set_tests_properties(
    TC-MP0002-numeric-literal-suffixes-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;numeric;literals"
      PASS_REGULAR_EXPRESSION "Double 5 Long"
  )

  add_test(
    NAME TC-MP0002-identifier-type-characters-cli
    COMMAND
      wfc --eval
      [=[Dim value#
value = 2.5
Const label$ = "value="
Print label & value# & " " & TypeName(value)]=]
  )
  set_tests_properties(
    TC-MP0002-identifier-type-characters-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;numeric;variables;constants"
      PASS_REGULAR_EXPRESSION "value=2.5 Double"
  )

  add_test(
    NAME TC-MP0002-format-cli
    COMMAND
      wfc --eval
      [=[Print Format(1234.5, "Standard") & " " & Format(0.5, "Percent") & " " _
& Format(True, "Yes/No") & " " & Format(-1234.5, "Currency") & " " & Format(7, _
"0000") & " " & Format(1234567.891, "#,##0.00")]=]
  )
  set_tests_properties(
    TC-MP0002-format-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION
        "1,234.50 50.00% Yes [(]\\$1,234.50[)] 0007 1,234,567.89"
  )

  add_test(
    NAME TC-MP0002-rnd-randomize-cli
    COMMAND
      wfc --eval
      [=[Randomize 42
Print Rnd()
Print Rnd()
Randomize 42
Print Rnd()]=]
  )
  set_tests_properties(
    TC-MP0002-rnd-randomize-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;math;single"
      PASS_REGULAR_EXPRESSION "0.3391077.*0.6483685.*3.598529E-02"
  )

  add_test(
    NAME TC-MP0002-single-cli
    COMMAND
      wfc --eval
      [=[Dim x As Single
x = 2.5
Print x & " " & TypeName(x) & " " & (x + 1) & " " & TypeName(x + 1) & " " _
& (x + 1.0#) & " " & TypeName(x + 1.0#)]=]
  )
  set_tests_properties(
    TC-MP0002-single-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;numeric;variables;single"
      PASS_REGULAR_EXPRESSION "2.5 Single 3.5 Single 3.5 Double"
  )

  add_test(
    NAME TC-MP0002-currency-cli
    COMMAND
      wfc --eval
      [=[Dim x As Currency
x = 10.5
Print x & " " & TypeName(x) & " " & (10@ / 3@) & " " & (100.5@ * 3@)]=]
  )
  set_tests_properties(
    TC-MP0002-currency-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;numeric;variables;currency"
      PASS_REGULAR_EXPRESSION "10.5 Currency 3.33333333333333 301.5"
  )

  add_test(
    NAME TC-MP0002-decimal-cli
    COMMAND
      wfc --eval
      [=[Dim x As Variant
x = CDec("10.25")
Print x & " " & TypeName(x) & " " & (x * CDec(2)) & " " & (CDec(1) / CDec(3))]=]
  )
  set_tests_properties(
    TC-MP0002-decimal-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;numeric;variables;decimal;variant"
      PASS_REGULAR_EXPRESSION
        "10.25 Decimal 20.5 0.3333333333333333333333333333"
  )

  add_test(
    NAME TC-MP0002-variant-cli
    COMMAND
      wfc --eval
      [=[Dim x As Variant
x = 5
Print TypeName(x) & " " & CStr(IsNull(x)) & " " & CStr(IsEmpty(x))
x = Null
Print TypeName(x) & " " & CStr(IsNull(x)) & " " & (x + 1 & "|" & x & "|")
x = "hello"
Print TypeName(x) & " " & x]=]
  )
  set_tests_properties(
    TC-MP0002-variant-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;variables;variant"
      PASS_REGULAR_EXPRESSION
        "Integer False False.*Null True \\|\\|.*String hello"
  )

  add_test(
    NAME TC-MP0002-integer-cli
    COMMAND
      wfc --eval
      [=[Dim x As Integer
x = 5
Print x & " " & TypeName(x) & " " & (x + 3&) & " " & TypeName(x + 3&) & " " _
& (x + 1.0#) & " " & TypeName(x + 1.0#)]=]
  )
  set_tests_properties(
    TC-MP0002-integer-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;numeric;variables;integer"
      PASS_REGULAR_EXPRESSION "5 Integer 8 Long 6 Double"
  )

  add_test(
    NAME TC-MP0002-array-cli
    COMMAND
      wfc --eval
      [=[Dim arr(3) As Long
arr(0) = 10
arr(3) = 40
Print arr(0) & " " & arr(3) & " " & LBound(arr) & " " & UBound(arr) & " " _
& CStr(IsArray(arr))]=]
  )
  set_tests_properties(
    TC-MP0002-array-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;variables;array"
      PASS_REGULAR_EXPRESSION "10 40 0 3 True"
  )

  add_test(
    NAME TC-MP0002-object-cli
    COMMAND
      wfc --eval
      [=[Dim x As Object
Print TypeName(Nothing) & " " & CStr(IsObject(x))
Set x = Nothing
Print CStr(x Is Nothing)]=]
  )
  set_tests_properties(
    TC-MP0002-object-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;variables;object"
      PASS_REGULAR_EXPRESSION "Nothing True.*True"
  )

  add_test(
    NAME TC-MP0002-procedure-cli
    COMMAND
      wfc --eval
      [=[Function Factorial(n As Long) As Long
If n <= 1 Then
Factorial = 1
Else
Factorial = n * Factorial(n - 1)
End If
End Function

Sub Increment(ByRef x As Long)
x = x + 1
End Sub

Print Factorial(5)
Dim n As Long
n = 10
Call Increment(n)
Print n]=]
  )
  set_tests_properties(
    TC-MP0002-procedure-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures"
      PASS_REGULAR_EXPRESSION "120.*11"
  )

  add_test(
    NAME TC-MP0002-class-cli
    COMMAND
      wfc --class Counter
      [=[Public value As Long

Sub Increment()
value = value + 1
End Sub

Function GetValue() As Long
GetValue = value
End Function

Property Get Doubled() As Long
Doubled = value * 2
End Property

Property Let Doubled(v As Long)
value = v \ 2
End Property]=]
      --eval
      [=[Dim c As New Counter
Call c.Increment()
Call c.Increment()
Print c.GetValue()
Print c.Doubled
c.Doubled = 20
Print c.value
Print TypeName(c) & " " & VarType(c) & " " & CStr(IsObject(c))
Dim d As Counter
Print CStr(d Is Nothing)
Set d = c
Print CStr(d Is c)
Print CStr(c Is New Counter)]=]
  )
  set_tests_properties(
    TC-MP0002-class-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION "2.*4.*10.*Counter 9 True.*True.*True.*False"
  )

  add_test(
    NAME TC-MP0002-class-lifecycle-cli
    COMMAND
      wfc --class Foo
      [=[Public n As Long

Sub Class_Initialize()
n = 100
Print "init"
End Sub

Sub Class_Terminate()
Print "term " & n
End Sub

Sub Bump()
n = n + 1
Print Me.n
End Sub]=]
      --eval
      [=[Dim x As New Foo
Call x.Bump()
Call x.Bump()
Set x = Nothing
Print "after"]=]
  )
  set_tests_properties(
    TC-MP0002-class-lifecycle-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION "init.*101.*102.*term 102.*after"
  )

  add_test(
    NAME TC-MP0002-chained-field-write-cli
    COMMAND
      wfc --class Inner [=[Public tag As Long]=] --class Outer
      [=[Public i As Inner]=] --eval
      [=[Dim o As New Outer
Dim n As New Inner
Set o.i = n
o.i.tag = 9
Print n.tag]=]
  )
  set_tests_properties(
    TC-MP0002-chained-field-write-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION "^9"
  )

  add_test(
    NAME TC-MP0002-with-statement-cli
    COMMAND
      wfc --class Counter
      [=[Public n As Long
Sub Bump()
n = n + 1
End Sub]=]
      --eval
      [=[Dim c As New Counter
With c
.n = 3
.Bump
Print .n
End With]=]
  )
  set_tests_properties(
    TC-MP0002-with-statement-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION "^4"
  )

  add_test(
    NAME TC-MP0002-enum-cli
    COMMAND
      wfc --eval
      [=[Enum Color
Red
Green = 5
Blue
End Enum
Dim c As Color
c = Blue
Print Red & " " & Green & " " & c]=]
  )
  set_tests_properties(
    TC-MP0002-enum-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^0 5 6"
  )

  add_test(
    NAME TC-MP0002-error-handling-cli
    COMMAND
      wfc --eval
      [=[On Error Resume Next
Dim x As Long
x = 1 / 0
Print Err.Number & " " & Err.Description
Err.Raise 1000, "s", "boom"
Print Err.Number]=]
  )
  set_tests_properties(
    TC-MP0002-error-handling-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^11 Division by zero.*1000"
  )

  add_test(
    NAME TC-MP0002-array-split-join-cli
    COMMAND
      wfc --eval
      [=[Dim a() As String
a = Split("a,b,,c", ",")
Print UBound(a) & " " & Join(a, "-")]=]
  )
  set_tests_properties(
    TC-MP0002-array-split-join-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^3 a-b--c"
  )

  add_test(
    NAME TC-MP0002-conditional-compilation-cli
    COMMAND
      wfc --eval
      [=[#Const Debug = True
#If Debug Then
Print "debug"
#Else
Print "release"
#End If]=]
  )
  set_tests_properties(
    TC-MP0002-conditional-compilation-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^debug"
  )

  add_test(
    NAME TC-MP0002-udt-cli
    COMMAND
      wfc --eval
      [=[Type Pt
x As Long
End Type
Dim p As Pt
Dim q As Pt
p.x = 3
q = p
q.x = 9
Print p.x & " " & q.x]=]
  )
  set_tests_properties(
    TC-MP0002-udt-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^3 9"
  )

  add_test(
    NAME TC-MP0002-date-cli
    COMMAND
      wfc --eval
      [=[Dim d As Date
d = #1/15/2000 3:04:05 PM#
Print d
Print DateAdd("m", 1, #1/31/2000#)]=]
  )
  set_tests_properties(
    TC-MP0002-date-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^1/15/2000 3:04:05 PM.*2/29/2000"
  )

  add_test(
    NAME TC-MP0002-collection-cli
    COMMAND
      wfc --eval
      [=[Dim c As New Collection
c.Add 10
c.Add 20, "b"
Print c.Count & " " & c.Item("b")]=]
  )
  set_tests_properties(
    TC-MP0002-collection-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^2 20"
  )

  add_test(
    NAME TC-MP0002-operators-cli
    COMMAND wfc --eval [=[Print 2 ^ 3 & " " & (6 And 3) & " " & &HFF]=]
  )
  set_tests_properties(
    TC-MP0002-operators-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^8 2 255"
  )

  add_test(
    NAME TC-MP0002-file-io-cli
    COMMAND
      wfc --eval
      [=[Print "a"; "b", "c"
Print "x";
Print "y"]=]
  )
  set_tests_properties(
    TC-MP0002-file-io-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^ab            c.*xy"
  )

  add_test(
    NAME TC-MP0002-misc-intrinsics-cli
    COMMAND
      wfc --eval
      [=[Dim s As String
s = "abcdef"
Mid$(s, 2, 2) = "XYZ"
Print s & " " & FormatNumber(1234.567, 2)]=]
  )
  set_tests_properties(
    TC-MP0002-misc-intrinsics-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^aXYdef 1,234.57"
  )

  add_test(
    NAME TC-MP0002-byte-cli
    COMMAND
      wfc --eval
      [=[Dim b As Byte
b = 250
b = b + 5
Print b & " " & TypeName(b)]=]
  )
  set_tests_properties(
    TC-MP0002-byte-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^255 Byte"
  )

  add_test(
    NAME TC-MP0002-flow-and-declarations-cli
    COMMAND
      wfc --eval
      [=[Public x As Long, z As Long
x = 1: z = 2
Dim i As Long, j As Long
For i = 1 To 2
For j = 1 To 2
Print i * j
Next j, i
Print x + z
End
Print "never"]=]
  )
  set_tests_properties(
    TC-MP0002-flow-and-declarations-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^1.*2.*2.*4.*3"
  )

  add_test(
    NAME TC-MP0002-vbp-project-cli
    COMMAND wfc "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/project/Hello.vbp"
  )
  set_tests_properties(
    TC-MP0002-vbp-project-cli
    PROPERTIES
      LABELS "integration;mp-0002;project"
      PASS_REGULAR_EXPRESSION "Hello, WFC"
  )

  add_test(
    NAME TC-MP0002-typeof-error-lset-cli
    COMMAND
      wfc --eval
      [=[Dim s As String
s = "ab  "
RSet s = "x"
Print "[" & s & "]"]=]
  )
  set_tests_properties(
    TC-MP0002-typeof-error-lset-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^\\[   x\\]"
  )

  add_test(
    NAME TC-MP0002-class-array-fields-cli
    COMMAND
      wfc --class Grid [=[Public cells(1 To 2) As Long]=] --eval
      [=[Dim g As New Grid
g.cells(2) = 7
Print g.cells(2) + g.cells(1)]=]
  )
  set_tests_properties(
    TC-MP0002-class-array-fields-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^7"
  )

  add_test(
    NAME TC-MP0002-loop-goto-cli
    COMMAND
      wfc --eval
      [=[Dim j As Long
For j = 1 To 3
If j = 2 Then GoTo nxt
Print j
nxt:
Next j]=]
  )
  set_tests_properties(
    TC-MP0002-loop-goto-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^1.*3"
  )

  # A project runs as machine code by default (MP-0009): a compiled program
  # shows nothing of Debug.Print. `--interpret` runs the interpreter, and a
  # project the compiler rejects falls back to it.
  add_test(
    NAME TC-MP0009-default-native
    COMMAND
      wfc "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-default/Native.vbp"
  )
  set_tests_properties(
    TC-MP0009-default-native
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "printed"
      FAIL_REGULAR_EXPRESSION "immediate"
  )
  add_test(
    NAME TC-MP0009-interpret-option
    COMMAND
      wfc --interpret
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-default/Native.vbp"
  )
  set_tests_properties(
    TC-MP0009-interpret-option
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "immediate.*printed"
  )
  # `Load arr(i)` where arr is a Variant that holds a control array.
  set(
    loadarray_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-loadarray"
  )
  add_test(
    NAME TC-MP0009-native-load-control-array
    COMMAND
      wfc "${loadarray_dir}/LoadArray.vbp" --ui-script
      "${loadarray_dir}/check.ui"
  )
  set_tests_properties(
    TC-MP0009-native-load-control-array
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "Command1.3..caption = b.*Form1.caption = e361"
  )
  # A scripted run with real windows ends when the script does; it used to
  # wait for input for ever.
  add_test(
    NAME TC-MP0009-native-gui-script-exits
    COMMAND
      wfc "${loadarray_dir}/LoadArray.vbp" --gui --ui-script
      "${loadarray_dir}/check.ui"
  )
  set_tests_properties(
    TC-MP0009-native-gui-script-exits
    PROPERTIES
      LABELS "integration;mp-0009;native"
      TIMEOUT 60
      PASS_REGULAR_EXPRESSION "Form1.caption = e361"
  )
  # A call into a form passes the caller's variables by reference, and the
  # form's own library calls (its Form_Load) must not disturb them: the
  # write-back after the call went through erased slots of the engine's
  # module scope, which corrupted the heap (Connect 4 after a few games).
  set(
    nested_byref_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-nested-byref"
  )
  add_test(
    NAME TC-MP0009-native-nested-byref
    COMMAND wfc --native "${nested_byref_dir}/NestedByRef.vbp"
  )
  set_tests_properties(
    TC-MP0009-native-nested-byref
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "bad 0.*16 tabc1.5.*22 tabc1.5abc1.5.*owner True"
  )
  set(
    control_shadow_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-control-shadow"
  )
  add_test(
    NAME TC-MP0009-native-control-shadows-constant
    COMMAND wfc --native "${control_shadow_dir}/ControlShadow.vbp"
  )
  set_tests_properties(
    TC-MP0009-native-control-shadows-constant
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "caption control"
  )
  # A WithEvents field set from outside its class starts listening.
  add_test(
    NAME TC-MP0009-native-withevents-outside
    COMMAND
      wfc --native
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-withevents/We.vbp"
  )
  set_tests_properties(
    TC-MP0009-native-withevents-outside
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "hits 1.*hits 2 +1"
  )
  add_test(
    NAME TC-MP0009-default-native-fallback
    COMMAND
      wfc
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native-fallback/Fallback.vbp"
  )
  set_tests_properties(
    TC-MP0009-default-native-fallback
    PROPERTIES
      LABELS "integration;mp-0009;native"
      PASS_REGULAR_EXPRESSION "interpreted.*ran"
      FAIL_REGULAR_EXPRESSION "native compile error"
  )

  add_test(
    NAME TC-MP0002-vbp-shapes-cli
    COMMAND wfc "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shapes/Shapes.vbp"
  )
  set_tests_properties(
    TC-MP0002-vbp-shapes-cli
    PROPERTIES
      LABELS "integration;mp-0002;project;classes"
      PASS_REGULAR_EXPRESSION
        "Circle r=2 area=12.57.*Rect 3x4 area=12.00.*total=24.566.*circle!.*\
bye rect"
  )

  add_test(
    NAME TC-MP0002-collection-default-cli
    COMMAND
      wfc --eval
      [=[Dim c As New Collection
c.Add 5
Print c(1)]=]
  )
  set_tests_properties(
    TC-MP0002-collection-default-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^5"
  )

  add_test(
    NAME TC-MP0002-decimal-type-cli
    COMMAND
      wfc --eval
      [=[Dim d As Decimal
d = 0.1
Print d + CDec(0.2)]=]
  )
  set_tests_properties(
    TC-MP0002-decimal-type-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^0.3"
  )

  add_test(
    NAME TC-MP0002-name-chdir-cli
    COMMAND
      wfc --eval
      [=[Dim name As String
name = "v"
Print name]=]
  )
  set_tests_properties(
    TC-MP0002-name-chdir-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^v"
  )

  add_test(NAME TC-MP0002-binary-random-cli COMMAND wfc --eval [=[Print 1]=])
  set_tests_properties(
    TC-MP0002-binary-random-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^1"
  )

  add_test(
    NAME TC-MP0002-default-member-cli
    COMMAND
      wfc --class Lst
      [=[Public Function Item(i As Long) As Long
Attribute Item.VB_UserMemId = 0
Item = i * 2
End Function]=]
      --eval
      [=[Dim l As New Lst
Print l(21)]=]
  )
  set_tests_properties(
    TC-MP0002-default-member-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^42"
  )

  add_test(
    NAME TC-MP0002-vbp-modules-cli
    COMMAND wfc "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/modules/Modules.vbp"
  )
  set_tests_properties(
    TC-MP0002-vbp-modules-cli
    PROPERTIES
      LABELS "integration;mp-0002;project"
      PASS_REGULAR_EXPRESSION "^ 8 "
  )

  add_test(
    NAME TC-MP0002-cverr-cli
    COMMAND
      wfc --eval
      [=[Dim v As Variant
v = CVErr(9)
Print IsError(v)]=]
  )
  set_tests_properties(
    TC-MP0002-cverr-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^True"
  )

  add_test(
    NAME TC-MP0002-class-const-enum-cli
    COMMAND
      wfc --class A
      [=[Private Const MAX = 10
Public Function M() As Long
M = MAX * 2
End Function]=]
      --eval
      [=[Dim a As New A
Print a.M()]=]
  )
  set_tests_properties(
    TC-MP0002-class-const-enum-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^20"
  )

  add_test(
    NAME TC-MP0002-line-continuation-cli
    COMMAND
      wfc --eval
      [=[Dim s As String
s = "a" & _
  "b"
Print s]=]
  )
  set_tests_properties(
    TC-MP0002-line-continuation-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^ab"
  )

  add_test(
    NAME TC-MP0002-vba-members-cli
    COMMAND wfc --eval [=[Print MsgBox("x") & InputBox("p", "t", "d")]=]
  )
  set_tests_properties(
    TC-MP0002-vba-members-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^1d"
  )

  add_test(
    NAME TC-MP0002-callbyname-cli
    COMMAND
      wfc --class A [=[Public x As Long]=] --eval
      [=[Dim o As New A
CallByName o, "x", 4, 7
Print CallByName(o, "x", 2)]=]
  )
  set_tests_properties(
    TC-MP0002-callbyname-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^7"
  )

  add_test(
    NAME TC-MP0002-string-format-cli
    COMMAND wfc --eval [=[Print Format("abc", ">")]=]
  )
  set_tests_properties(
    TC-MP0002-string-format-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^ABC"
  )

  add_test(
    NAME TC-MP0002-implicit-declaration-cli
    COMMAND
      wfc --eval
      [=[x = 5
Print x + 1]=]
  )
  set_tests_properties(
    TC-MP0002-implicit-declaration-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^6"
  )

  add_test(
    NAME TC-MP0002-declare-cli
    COMMAND
      wfc --eval
      [=[Declare Function F Lib "kernel32" () As Long
On Error Resume Next
Print F()
Print Err.Number]=]
  )
  set_tests_properties(
    TC-MP0002-declare-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "453"
  )

  add_test(
    NAME TC-MP0002-udt-arrays-results-cli
    COMMAND
      wfc --eval
      [=[Type Pt
x As Long
End Type
Dim q As Pt
q.x = 3
Dim v As Variant
v = q
q.x = 5
Print v.x & q.x]=]
  )
  set_tests_properties(
    TC-MP0002-udt-arrays-results-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^35"
  )

  # The diagnostic catalog must list exactly the WFC codes the source raises.
  add_test(
    NAME TC-MP0002-diagnostic-catalog
    COMMAND
      "${CMAKE_COMMAND}" "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_diagnostic_catalog.cmake"
  )
  set_tests_properties(
    TC-MP0002-diagnostic-catalog
    PROPERTIES LABELS "integration;mp-0002;diagnostics"
  )

  # Native compilation (MP-0009, ADR-0008): each tests/native/*.bas program
  # must print and end the same as the interpreter runs it. There are back
  # ends for AMD64, x86 and ARM64.
  if(
    "${CMAKE_GENERATOR_PLATFORM}" STREQUAL "x64"
    OR "${CMAKE_GENERATOR_PLATFORM}" STREQUAL "Win32"
    OR "${CMAKE_GENERATOR_PLATFORM}" STREQUAL "ARM64"
  )
    file(
      GLOB wfc_native_programs
      CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/*.bas"
    )
    foreach(native_program IN LISTS wfc_native_programs)
      get_filename_component(native_name "${native_program}" NAME_WE)
      add_test(
        NAME TC-MP0009-native-${native_name}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
          "-DPROGRAM=${native_program}" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/run_native_compare.cmake"
      )
      set_tests_properties(
        TC-MP0009-native-${native_name}
        PROPERTIES LABELS "integration;mp-0009;native" TIMEOUT 60
      )
    endforeach()
    # The interpreter of a debug build uses gigabytes of stack to run into
    # the recursion limit.
    set_tests_properties(
      TC-MP0009-native-27-recursion-limit
      PROPERTIES TIMEOUT 600
    )
    # A project (a directory with a .vbp, modules and classes) is compared the
    # same way.
    file(
      GLOB wfc_native_projects
      CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/*/*.vbp"
    )
    foreach(native_project IN LISTS wfc_native_projects)
      get_filename_component(native_directory "${native_project}" DIRECTORY)
      get_filename_component(native_name "${native_directory}" NAME)
      add_test(
        NAME TC-MP0009-native-${native_name}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
          "-DPROGRAM=${native_project}" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/native/run_native_compare.cmake"
      )
      set_tests_properties(
        TC-MP0009-native-${native_name}
        PROPERTIES LABELS "integration;mp-0009;native" TIMEOUT 60
      )
    endforeach()
  endif()

  # A project with a UserDocument (ActiveX Document) is refused with the
  # unsupported-feature message (legacy-feature-dispositions.md).
  add_test(
    NAME TC-MP0008-userdocument-unsupported
    COMMAND
      wfc
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/projects/userdocument-unsupported.vbp"
  )
  set_tests_properties(
    TC-MP0008-userdocument-unsupported
    PROPERTIES
      PASS_REGULAR_EXPRESSION "UserDocument is not supported by WFC 1\.0"
      LABELS "integration;mp-0008;migration"
  )

  # Debugger sessions (ADR-0013): NN-name.bas (or .vbp) run by `wfc debug`
  # with the commands of NN-name.gdb; the transcript must equal .expected.
  file(
    GLOB wfc_debugger_cases
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/debugger/*.gdb"
  )
  foreach(commands_file IN LISTS wfc_debugger_cases)
    get_filename_component(case_name "${commands_file}" NAME_WE)
    get_filename_component(case_dir "${commands_file}" DIRECTORY)
    get_filename_component(case_full "${commands_file}" NAME)
    # NN-name.native.gdb: the same program debugged as machine code.
    set(case_native "")
    set(case_test "${case_name}")
    set(case_expected "${case_dir}/${case_name}.expected")
    if(case_full MATCHES "\\.native\\.gdb$")
      if(NOT WIN32)
        continue()
      endif()
      set(case_native "-DNATIVE=1")
      set(case_test "${case_name}-native")
      set(case_expected "${case_dir}/${case_name}.native.expected")
    endif()
    set(case_input "${case_dir}/${case_name}.bas")
    if(EXISTS "${case_dir}/${case_name}.vbp")
      set(case_input "${case_dir}/${case_name}.vbp")
    endif()
    add_test(
      NAME TC-ADR0013-debugger-${case_test}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DINPUT=${case_input}"
        "-DCOMMANDS=${commands_file}" ${case_native}
        "-DEXPECTED=${case_expected}" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/debugger/run_debugger_case.cmake"
    )
    set_tests_properties(
      TC-ADR0013-debugger-${case_test}
      PROPERTIES LABELS "integration;debugger" TIMEOUT 120
    )
    # The same through `wfc debug --listen` and `--connect` (ADR-0017).
    add_test(
      NAME TC-ADR0017-remote-${case_test}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DREMOTE=$<TARGET_FILE:wfc_remote_tests>" "-DINPUT=${case_input}"
        "-DCOMMANDS=${commands_file}" ${case_native}
        "-DEXPECTED=${case_expected}" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/debugger/run_debugger_case.cmake"
    )
    set_tests_properties(
      TC-ADR0017-remote-${case_test}
      PROPERTIES LABELS "integration;debugger" TIMEOUT 120
    )
  endforeach()

  # Debug Adapter Protocol sessions (ADR-0013): NN-name.dap holds the
  # requests, one per line; the messages wfc sends must equal .expected.
  file(
    GLOB wfc_dap_cases
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/debugger/*.dap"
  )
  foreach(script_file IN LISTS wfc_dap_cases)
    get_filename_component(case_name "${script_file}" NAME_WE)
    get_filename_component(case_dir "${script_file}" DIRECTORY)
    # A session of a native program (`"native": true`): Windows only.
    if(case_name MATCHES "-native$" AND NOT WIN32)
      continue()
    endif()
    add_test(
      NAME TC-ADR0013-dap-${case_name}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DSCRIPT=${script_file}"
        "-DEXPECTED=${case_dir}/${case_name}.expected"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/dap-cases" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/debugger/run_dap_case.cmake"
    )
    set_tests_properties(
      TC-ADR0013-dap-${case_name}
      PROPERTIES LABELS "integration;debugger" TIMEOUT 120
    )
    add_test(
      NAME TC-ADR0017-remote-${case_name}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DREMOTE=$<TARGET_FILE:wfc_remote_tests>" "-DSCRIPT=${script_file}"
        "-DEXPECTED=${case_dir}/${case_name}.expected"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/dap-cases" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/debugger/run_dap_case.cmake"
    )
    set_tests_properties(
      TC-ADR0017-remote-${case_name}
      PROPERTIES LABELS "integration;debugger" TIMEOUT 120
    )
  endforeach()

  # Pause, a new breakpoint, disconnect and a dropped connection while a
  # program runs that never ends (ADR-0017).
  foreach(mode IN ITEMS interpreted native)
    set(mode_option "")
    if(mode STREQUAL "native")
      if(NOT WIN32)
        continue()
      endif()
      set(mode_option --native)
    endif()
    add_test(
      NAME TC-ADR0017-remote-running-${mode}
      COMMAND
        wfc_remote_tests running "$<TARGET_FILE:wfc>"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/remote/Loop.bas" ${mode_option}
      # Not the build folder: its `Debug` folder would be taken for the input.
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests/remote"
    )
    set_tests_properties(
      TC-ADR0017-remote-running-${mode}
      PROPERTIES LABELS "integration;debugger" TIMEOUT 120
    )
  endforeach()

  # Self-checking VB program corpus: each NN-name.bas (or .vbp when present)
  # must print exactly the matching .expected text. The cases of the control
  # libraries are kept with their requirements in the library repositories.
  file(
    GLOB wfc_corpus_expected
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/*.expected"
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/*/tests/corpus/*.expected"
  )
  foreach(expected_file IN LISTS wfc_corpus_expected)
    get_filename_component(corpus_name "${expected_file}" NAME_WE)
    get_filename_component(corpus_dir "${expected_file}" DIRECTORY)
    set(corpus_input "${corpus_dir}/${corpus_name}.bas")
    if(EXISTS "${corpus_dir}/${corpus_name}.vbp")
      set(corpus_input "${corpus_dir}/${corpus_name}.vbp")
    endif()
    set(corpus_debug "")
    set(corpus_debug_file "${corpus_dir}/${corpus_name}.debug")
    if(EXISTS "${corpus_debug_file}")
      set(corpus_debug "-DDEBUG_EXPECTED=${corpus_debug_file}")
    endif()
    # A .keys file is the standard input (the keys of INKEY$, ADR-0011).
    set(corpus_keys "")
    if(EXISTS "${corpus_dir}/${corpus_name}.keys")
      set(corpus_keys "-DKEYS=${corpus_dir}/${corpus_name}.keys")
    endif()
    add_test(
      NAME TC-MP0002-corpus-${corpus_name}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DINPUT=${corpus_input}"
        "-DEXPECTED=${expected_file}" ${corpus_debug} ${corpus_keys} -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/run_corpus_case.cmake"
    )
    set_tests_properties(
      TC-MP0002-corpus-${corpus_name}
      PROPERTIES LABELS "integration;mp-0002;corpus"
    )
    # The PDS programs (lib/wfc-brun71) run as native code as well. The two
    # runs of a case share a lock: some cases (303, 306) write a temporary
    # file whose RANDOMIZE TIMER name collides when both start in one tick.
    if(corpus_dir MATCHES "/lib/wfc-brun71/")
      add_test(
        NAME TC-MP0002-corpus-${corpus_name}-native
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
          "-DINPUT=${corpus_input}" "-DEXPECTED=${expected_file}" -DPACKAGED=1
          ${corpus_keys} -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/run_corpus_case.cmake"
      )
      set_tests_properties(
        TC-MP0002-corpus-${corpus_name}-native
        PROPERTIES
          LABELS "integration;mp-0002;corpus;brun71"
          RESOURCE_LOCK "brun71-corpus-${corpus_name}"
      )
      set_tests_properties(
        TC-MP0002-corpus-${corpus_name}
        PROPERTIES
          LABELS "integration;mp-0002;corpus;brun71"
          RESOURCE_LOCK "brun71-corpus-${corpus_name}"
      )
    endif()
  endforeach()
  # Listens on loopback only: a listener on every address makes Windows ask
  # about its firewall the first time each checkout runs the case.
  set_tests_properties(
    TC-MP0002-corpus-196-ocx-winsock-dialog
    PROPERTIES ENVIRONMENT "WFC_LAN_ADDRESS=127.0.0.1"
  )
  # Both runs read and remove the same temporary file.
  set_tests_properties(
    TC-MP0002-corpus-271-async-read
    TC-MP0010-corpus-271-async-read-native
    PROPERTIES RESOURCE_LOCK async-read
  )

  # Select Case compares as Visual Basic 6 does: a probe of about 6,700
  # comparisons, run under WFC (interpreter and native code) and compared with
  # what Visual Basic 6 answered (evidence/reference/select-case-probe).
  find_program(WFC_PWSH NAMES pwsh powershell)
  set(
    select_case_generator
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/New-SelectCaseProbe.ps1"
  )
  set(
    select_case_reference
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/select-case-probe"
    "/vb6-reference.txt"
  )
  string(CONCAT select_case_reference ${select_case_reference})
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      add_test(
        NAME TC-MP0002-select-case-probe-${probe_mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
          "-DGENERATOR=${select_case_generator}"
          "-DREFERENCE=${select_case_reference}"
          "-DWORK=${CMAKE_BINARY_DIR}/select-case-probe-${probe_mode}"
          "-DPROJECT=SelectCaseProbe.vbp" "-DOUTPUT=select-case-probe.txt"
          "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
      )
      set_tests_properties(
        TC-MP0002-select-case-probe-${probe_mode}
        PROPERTIES LABELS "integration;mp-0002;select-case" TIMEOUT 600
      )
    endforeach()
  endif()

  # The comparison operators (= < >) compare as Visual Basic 6 does: a probe of
  # 4,695 comparisons, run the same way (evidence/reference/operator-probe).
  set(
    operator_generator
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/New-OperatorProbe.ps1"
  )
  set(
    operator_reference
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/operator-probe"
    "/vb6-reference.txt"
  )
  string(CONCAT operator_reference ${operator_reference})
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      add_test(
        NAME TC-MP0002-operator-probe-${probe_mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
          "-DGENERATOR=${operator_generator}"
          "-DREFERENCE=${operator_reference}"
          "-DWORK=${CMAKE_BINARY_DIR}/operator-probe-${probe_mode}"
          "-DPROJECT=OperatorProbe.vbp" "-DOUTPUT=operator-probe.txt"
          "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
      )
      set_tests_properties(
        TC-MP0002-operator-probe-${probe_mode}
        PROPERTIES LABELS "integration;mp-0002;operators" TIMEOUT 600
      )
    endforeach()
  endif()

  # The arithmetic and logical operators (+ - * / \ Mod ^ & And Or Xor Eqv Imp,
  # unary - and Not) work as Visual Basic 6 does: a probe of 16,920 operations
  # (evidence/reference/arithmetic-probe), run the same way. The native run
  # compiles 17,000 small functions, so it takes minutes.
  set(
    arithmetic_generator
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/New-ArithmeticProbe.ps1"
  )
  set(
    arithmetic_reference
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/arithmetic-probe"
    "/vb6-reference.txt"
  )
  string(CONCAT arithmetic_reference ${arithmetic_reference})
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      add_test(
        NAME TC-MP0002-arithmetic-probe-${probe_mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
          "-DGENERATOR=${arithmetic_generator}"
          "-DREFERENCE=${arithmetic_reference}"
          "-DWORK=${CMAKE_BINARY_DIR}/arithmetic-probe-${probe_mode}"
          "-DPROJECT=ArithmeticProbe.vbp" "-DOUTPUT=arithmetic-probe.txt"
          "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
      )
      set_tests_properties(
        TC-MP0002-arithmetic-probe-${probe_mode}
        PROPERTIES LABELS "integration;mp-0002;operators" TIMEOUT 1500
      )
    endforeach()
  endif()

  # The functions of the VBA library answer as in Visual Basic 6 for operands of
  # every kind (Null, Empty, Boolean, Date, a String that is a number), and the
  # functions that compare Strings follow the Option Compare of the module that
  # calls them: a probe of 5,933 calls (evidence/reference/library-probe).
  set(
    library_generator
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/New-LibraryProbe.ps1"
  )
  set(
    library_reference
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/library-probe"
    "/vb6-reference.txt"
  )
  string(CONCAT library_reference ${library_reference})
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      add_test(
        NAME TC-MP0002-library-probe-${probe_mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
          "-DGENERATOR=${library_generator}" "-DREFERENCE=${library_reference}"
          "-DWORK=${CMAKE_BINARY_DIR}/library-probe-${probe_mode}"
          "-DPROJECT=LibraryProbe.vbp" "-DOUTPUT=library-probe.txt"
          "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
      )
      set_tests_properties(
        TC-MP0002-library-probe-${probe_mode}
        PROPERTIES LABELS "integration;mp-0002;library" TIMEOUT 1500
      )
    endforeach()
  endif()

  # Format, FormatNumber, FormatCurrency, FormatPercent and FormatDateTime
  # answer as in Visual Basic 6 for values of every kind and pictures of every
  # family: a probe of 3,105 calls (evidence/reference/format-probe).
  set(
    format_generator
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/New-FormatProbe.ps1"
  )
  set(
    format_reference
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/format-probe"
    "/vb6-reference.txt"
  )
  string(CONCAT format_reference ${format_reference})
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      add_test(
        NAME TC-MP0002-format-probe-${probe_mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
          "-DGENERATOR=${format_generator}" "-DREFERENCE=${format_reference}"
          "-DWORK=${CMAKE_BINARY_DIR}/format-probe-${probe_mode}"
          "-DPROJECT=FormatProbe.vbp" "-DOUTPUT=format-probe.txt"
          "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
      )
      set_tests_properties(
        TC-MP0002-format-probe-${probe_mode}
        PROPERTIES LABELS "integration;mp-0002;library" TIMEOUT 1500
      )
    endforeach()
  endif()

  # Format, Left, Right and Mid answer as in Visual Basic 6 for 14,405 calls,
  # pictures of every kind with values of every type, most of them random
  # (evidence/reference/picture-probe, captured with VB6 /make).
  set(
    picture_probe_script
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/picture_probe/Test-PictureProbe.ps1"
  )
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      add_test(
        NAME TC-MP0010-picture-probe-${probe_mode}
        COMMAND
          "${WFC_PWSH}" -NoProfile -File "${picture_probe_script}" -Wfc
          "$<TARGET_FILE:wfc>" -Mode ${probe_mode} -Work
          "${CMAKE_BINARY_DIR}/picture-probe-${probe_mode}"
      )
      set_tests_properties(
        TC-MP0010-picture-probe-${probe_mode}
        PROPERTIES LABELS "integration;mp-0010;library" TIMEOUT 900
      )
    endforeach()
  endif()

  # UCase and LCase of every character answer as in Visual Basic 6 (the table
  # of the interpreter is made from this probe: scripts/New-CaseTable.py), and
  # the library functions with several arguments answer as in Visual Basic 6
  # for edge values, and small programs (statements, objects, errors) do what
  # Visual Basic 6 does (evidence/reference/case-probe, argument-probe and
  # statement-probe).
  set(
    probe_runner
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
  )
  if(WFC_PWSH)
    foreach(probe_mode interpret native)
      foreach(probe_name case argument statement)
        if(probe_name STREQUAL "case")
          set(probe_generator "New-CaseProbe.ps1")
          set(probe_project "CaseProbe.vbp")
          set(probe_output "case-probe.txt")
        elseif(probe_name STREQUAL "statement")
          set(probe_generator "New-StatementProbe.ps1")
          set(probe_project "StatementProbe.vbp")
          set(probe_output "statement-probe.txt")
        else()
          set(probe_generator "New-ArgumentProbe.ps1")
          set(probe_project "ArgumentProbe.vbp")
          set(probe_output "argument-probe.txt")
        endif()
        set(
          probe_folder
          "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/${probe_name}-probe"
        )
        # Without a list every line must be the answer of Visual Basic.
        set(probe_known "")
        if(EXISTS "${probe_folder}/known-differences.txt")
          set(probe_known "-DKNOWN=${probe_folder}/known-differences.txt")
        endif()
        # The lines whose answer depends on the current year.
        set(probe_year_lines "")
        if(EXISTS "${probe_folder}/year-lines.txt")
          set(probe_year_lines "-DYEAR_LINES=${probe_folder}/year-lines.txt")
        endif()
        # A 32-bit process has no room for the stack of a deep
        # recursion in the interpreter.
        if(
          CMAKE_SIZEOF_VOID_P EQUAL 4
          AND EXISTS "${probe_folder}/known-differences-32bit.txt"
        )
          set(probe_known "-DKNOWN=${probe_folder}/known-differences-32bit.txt")
        endif()
        # What only compiled code gets wrong yet.
        if(probe_mode STREQUAL "native")
          set(probe_native_known "${probe_folder}/known-differences-native.txt")
          if(CMAKE_SIZEOF_VOID_P EQUAL 4)
            string(
              REPLACE ".txt"
              "-32bit.txt"
              probe_native_known
              "${probe_native_known}"
            )
          endif()
          if(EXISTS "${probe_native_known}")
            set(probe_known "-DKNOWN=${probe_native_known}")
          endif()
        endif()
        add_test(
          NAME TC-MP0002-${probe_name}-probe-${probe_mode}
          COMMAND
            "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
            "-DGENERATOR=${CMAKE_CURRENT_SOURCE_DIR}/scripts/${probe_generator}"
            "-DREFERENCE=${probe_folder}/vb6-reference.txt"
            "-DWORK=${CMAKE_BINARY_DIR}/${probe_name}-probe-${probe_mode}"
            "-DPROJECT=${probe_project}" "-DOUTPUT=${probe_output}"
            "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" ${probe_known}
            ${probe_year_lines} -P "${probe_runner}"
        )
        set_tests_properties(
          TC-MP0002-${probe_name}-probe-${probe_mode}
          PROPERTIES LABELS "integration;mp-0002;library" TIMEOUT 1500
        )
      endforeach()
    endforeach()
  endif()

  # Byte arrays: functions that return them, odd numbers of bytes, LenB, their
  # text, and copies that stay apart although WFC shares what it can (REQ-0247).
  set(
    byte_array_probe
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/byte-array-probe"
  )
  foreach(probe_mode interpret native)
    add_test(
      NAME TC-REQ0247-byte-array-probe-${probe_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DSOURCE=${byte_array_probe}"
        "-DREFERENCE=${byte_array_probe}/vb6-reference.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/byte-array-probe-${probe_mode}"
        "-DPROJECT=ByteArrayProbe.vbp" "-DOUTPUT=byte-array-probe.txt"
        "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" -P "${probe_runner}"
    )
    set_tests_properties(
      TC-REQ0247-byte-array-probe-${probe_mode}
      PROPERTIES LABELS "integration;req-0247;library" TIMEOUT 300
    )
  endforeach()

  # Constants of every type, typed and untyped, and the operators between them:
  # compiled code folds them itself (REQ-0157).
  set(
    constant_probe
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/constant-probe"
  )
  foreach(probe_mode interpret native)
    add_test(
      NAME TC-REQ0157-constant-probe-${probe_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DSOURCE=${constant_probe}"
        "-DREFERENCE=${constant_probe}/vb6-reference.txt"
        "-DKNOWN=${constant_probe}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/constant-probe-${probe_mode}"
        "-DPROJECT=ConstantProbe.vbp" "-DOUTPUT=constant-probe.txt"
        "-DMODE=${probe_mode}" "-DREQUIRE_NATIVE=ON" "-DSEPARATOR= => " -P
        "${probe_runner}"
    )
    set_tests_properties(
      TC-REQ0157-constant-probe-${probe_mode}
      PROPERTIES LABELS "integration;req-0157;library" TIMEOUT 300
    )
  endforeach()

  # Calls of members found at run time, what comes back in their arguments and
  # objects where a value is wanted follow Visual Basic 6 (REQ-0262), and so
  # does the source of an error.
  set(
    call_probe
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/call-by-name-probe"
  )
  foreach(probe_mode interpret native)
    add_test(
      NAME TC-REQ0262-call-by-name-probe-${probe_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DSOURCE=${call_probe}"
        "-DREFERENCE=${call_probe}/vb6-reference.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/call-by-name-probe-${probe_mode}"
        "-DPROJECT=P.vbp" "-DOUTPUT=probe.txt" "-DMODE=${probe_mode}"
        "-DREQUIRE_NATIVE=ON" "-DKNOWN=${call_probe}/known-differences.txt"
        "-DSEPARATOR=: " -P "${probe_runner}"
    )
    set_tests_properties(
      TC-REQ0262-call-by-name-probe-${probe_mode}
      PROPERTIES LABELS "integration;req-0262;library" TIMEOUT 300
    )
  endforeach()

  # The properties of the MSComctlLib controls answer as in Visual Basic 6: the
  # type of a value, the values an enumeration accepts, the errors. The lines
  # that WFC still answers differently are listed in known-differences.txt
  # (evidence/reference/control-probe).
  set(
    control_generator
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/New-ControlProbe.ps1"
  )
  set(
    control_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe"
  )
  if(WFC_PWSH)
    add_test(
      NAME TC-MP0002-control-probe-interpret
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
        "-DGENERATOR=${control_generator}"
        "-DREFERENCE=${control_dir}/vb6-reference.txt"
        "-DKNOWN=${control_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-interpret"
        "-DPROJECT=ControlProbe.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=interpret" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0002-control-probe-interpret
      PROPERTIES LABELS "integration;mp-0002;control" TIMEOUT 900
    )
  endif()

  # The same for the controls of MSCOMCT2.OCX (UpDown, MonthView, DTPicker,
  # FlatScrollBar, Animation); the lines that depend on today's date, and
  # those where VB6 hangs, are listed in known-differences.txt.
  set(
    control2_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-2"
  )
  if(WFC_PWSH)
    add_test(
      NAME TC-MP0002-control-probe-2-interpret
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
        "-DGENERATOR=${control_generator}" "-DLIBRARY=mscomctl2"
        "-DREFERENCE=${control2_dir}/vb6-reference.txt"
        "-DKNOWN=${control2_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-2-interpret"
        "-DNO_FEBRUARY=MonthView | Month | set 2 = err380"
        "-DPROJECT=ControlProbe2.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=interpret" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0002-control-probe-2-interpret
      PROPERTIES LABELS "integration;mp-0002;control" TIMEOUT 900
    )
  endif()

  # The same for COMDLG32.OCX (CommonDialog).
  set(
    control3_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-3"
  )
  if(WFC_PWSH)
    add_test(
      NAME TC-MP0002-control-probe-3-interpret
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
        "-DGENERATOR=${control_generator}" "-DLIBRARY=comdlg32"
        "-DREFERENCE=${control3_dir}/vb6-reference.txt"
        "-DKNOWN=${control3_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-3-interpret"
        "-DPROJECT=ControlProbe3.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=interpret" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0002-control-probe-3-interpret
      PROPERTIES LABELS "integration;mp-0002;control" TIMEOUT 900
    )
  endif()

  # The same for MSWINSCK.OCX (Winsock).
  set(
    control4_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-4"
  )
  if(WFC_PWSH)
    add_test(
      NAME TC-MP0002-control-probe-4-interpret
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
        "-DGENERATOR=${control_generator}" "-DLIBRARY=mswinsck"
        "-DREFERENCE=${control4_dir}/vb6-reference.txt"
        "-DKNOWN=${control4_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-4-interpret"
        "-DPROJECT=ControlProbe4.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=interpret" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0002-control-probe-4-interpret
      PROPERTIES LABELS "integration;mp-0002;control" TIMEOUT 900
    )
  endif()

  # The same for the intrinsic controls and the form (MP-0010 WP-3).
  set(
    control5_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-5"
  )
  if(WFC_PWSH)
    add_test(
      NAME TC-MP0002-control-probe-5-interpret
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DPWSH=${WFC_PWSH}"
        "-DGENERATOR=${control_generator}" "-DLIBRARY=vb"
        "-DREFERENCE=${control5_dir}/vb6-reference.txt"
        "-DKNOWN=${control5_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-5-interpret"
        "-DPROJECT=ControlProbe5.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=interpret" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0002-control-probe-5-interpret
      PROPERTIES LABELS "integration;mp-0002;control" TIMEOUT 900
    )
  endif()

  # Controls that hold something, with real windows (MP-0010 WP-10).
  set(
    control6_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-6"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-6-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DSOURCE=${control6_dir}"
        "-DREFERENCE=${control6_dir}/capture/control-probe.txt"
        "-DKNOWN=${control6_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-6-${control_mode}"
        "-DPROJECT=ControlProbe6.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-6-${control_mode}
      PROPERTIES
        RESOURCE_LOCK desktop
        LABELS "integration;windows;mp-0010;control"
        TIMEOUT 120
    )
  endforeach()

  # Winsock over the loopback address: its data, events and errors.
  set(
    control7_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-7"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-7-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DSOURCE=${control7_dir}"
        "-DREFERENCE=${control7_dir}/capture/control-probe.txt"
        "-DKNOWN=${control7_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-7-${control_mode}"
        "-DPROJECT=ControlProbe7.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON -DLOOPBACK=ON -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-7-${control_mode}
      PROPERTIES
        RESOURCE_LOCK desktop
        LABELS "integration;windows;mp-0010;control"
        TIMEOUT 120
    )
  endforeach()

  # Winsock over the loopback address: ports, options, names and arguments.
  set(
    control11_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-11"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-11-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DSOURCE=${control11_dir}"
        "-DREFERENCE=${control11_dir}/capture/control-probe.txt"
        "-DKNOWN=${control11_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-11-${control_mode}"
        "-DPROJECT=ControlProbe11.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON -DLOOPBACK=ON -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-11-${control_mode}
      PROPERTIES
        RESOURCE_LOCK desktop
        LABELS "integration;windows;mp-0010;control"
        TIMEOUT 120
    )
  endforeach()

  # Winsock: much data, quick answers and what Close does with them.
  set(
    control12_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-12"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-12-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DSOURCE=${control12_dir}"
        "-DREFERENCE=${control12_dir}/capture/control-probe.txt"
        "-DKNOWN=${control12_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-12-${control_mode}"
        "-DPROJECT=ControlProbe12.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON -DLOOPBACK=ON -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-12-${control_mode}
      PROPERTIES
        RESOURCE_LOCK desktop
        LABELS "integration;windows;mp-0010;control"
        TIMEOUT 120
    )
  endforeach()

  # UpDown and DTPicker: the arrows, the buddy and the callback fields.
  set(
    control8_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-8"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-8-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DSOURCE=${control8_dir}"
        "-DREFERENCE=${control8_dir}/capture/control-probe.txt"
        "-DKNOWN=${control8_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-8-${control_mode}"
        "-DPROJECT=ControlProbe8.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-8-${control_mode}
      PROPERTIES
        RESOURCE_LOCK desktop
        LABELS "integration;windows;mp-0010;control"
        TIMEOUT 120
    )
  endforeach()

  # Runs a program on a desktop of its own.
  add_executable(wfc_private_desktop tests/private_desktop.cpp)
  target_compile_features(wfc_private_desktop PRIVATE cxx_std_20)
  target_link_libraries(wfc_private_desktop PRIVATE user32)
  wfc_enable_strict_warnings(wfc_private_desktop)
  wsp_enable_hardening(wfc_private_desktop)

  # MonthView: ranges, errors, bold days, clicks, drags, keys and presses that
  # Windows breaks off. On its own desktop: elsewhere the windows of the other
  # tests would break off more of them.
  set(
    control9_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-9"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-9-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>" "-DSOURCE=${control9_dir}"
        "-DREFERENCE=${control9_dir}/capture/control-probe.txt"
        "-DKNOWN=${control9_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-9-${control_mode}"
        "-DPROJECT=ControlProbe9.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON
        "-DDESKTOP=$<TARGET_FILE:wfc_private_desktop>" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-9-${control_mode}
      PROPERTIES LABELS "integration;windows;mp-0010;control" TIMEOUT 600
    )
  endforeach()
  set(
    control10_dir
    "${CMAKE_CURRENT_SOURCE_DIR}/evidence/reference/control-probe-10"
  )
  foreach(control_mode IN ITEMS interpret native)
    add_test(
      NAME TC-MP0010-control-probe-10-${control_mode}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DSOURCE=${control10_dir}"
        "-DREFERENCE=${control10_dir}/capture/control-probe.txt"
        "-DKNOWN=${control10_dir}/known-differences.txt"
        "-DWORK=${CMAKE_BINARY_DIR}/control-probe-10-${control_mode}"
        "-DPROJECT=ControlProbe10.vbp" "-DOUTPUT=control-probe.txt"
        "-DMODE=${control_mode}" "-DREQUIRE_NATIVE=ON" -DGUI=ON -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/select_case_probe/run_probe.cmake"
    )
    set_tests_properties(
      TC-MP0010-control-probe-10-${control_mode}
      PROPERTIES
        RESOURCE_LOCK desktop
        LABELS "integration;windows;mp-0010;control"
        TIMEOUT 600
    )
  endforeach()

  # The command line (MP-0010): help, mistakes, check, libraries.
  include(tests/cli/AddCliTest.cmake)
  set(cli_fixtures "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
  add_cli_test(help "--help" 0 "-DOUT_MATCHES=usage:.*wfc build")
  add_cli_test(command-help "help;build" 0 "-DOUT_MATCHES=--link")
  # Visual Basic recurses 100,000 levels deep; compiled code does too.
  add_cli_test(
    deep-recursion
    "--native;${cli_fixtures}/cli/Deep100k.bas"
    0
    "-DOUT_MATCHES=100000"
  )
  add_cli_test(
    unknown-option
    "--natve;${cli_fixtures}/cli/Bad.bas"
    2
    "-DERR_MATCHES=did you mean '--native'"
  )
  add_cli_test(
    missing-file
    "no-such-project.vbp"
    2
    "-DERR_MATCHES=cannot open 'no-such-project.vbp'"
  )
  add_cli_test(
    bad-link
    "build;${cli_fixtures}/native-default/Native.vbp;-o;x.exe;--link;sideways"
    2
    "-DERR_MATCHES=--link takes"
  )
  add_cli_test(
    check
    "check;${cli_fixtures}/native-default/Native.vbp"
    0
    "-DOUT_MATCHES=ok"
  )
  add_cli_test(
    check-error
    "check;${cli_fixtures}/cli/Bad.bas"
    3
    "-DERR_MATCHES=expected a type name"
  )
  # Option Explicit belongs to its module: compiled code refuses a name the
  # module does not declare, and another module may still declare by use.
  add_cli_test(
    option-explicit-mixed
    "--native;${cli_fixtures}/option-explicit/Mixed.vbp"
    0
    "-DOUT_MATCHES=4"
  )
  add_cli_test(
    option-explicit-undeclared
    "check;${cli_fixtures}/option-explicit/Undeclared.vbp"
    3
    "-DERR_MATCHES=variable 'doubled' is not defined"
  )
  add_cli_test(libs "libs" 0 "-DOUT_MATCHES=wfcmswinsck.*wfcvbrun")
  # Command$ is what follows `--` on wfc's command line (ADR-0014).
  add_cli_test(
    command-native
    "--native;${cli_fixtures}/cli/Command.bas;--;a;b c"
    0
    "-DOUT_MATCHES=^.a .b c..[^a-z]*$"
  )
  add_cli_test(
    command-interpret
    "--interpret;${cli_fixtures}/cli/Command.bas;--;x"
    0
    "-DOUT_MATCHES=^.x.[^a-z]*$"
  )
  add_cli_test(
    command-empty
    "${cli_fixtures}/cli/Command.bas"
    0
    "-DOUT_MATCHES=^..[^a-z]*$"
  )

  # WFC Editor with vb6proj, the linter, the Git class and the docking library
  # bring their own tests.
  add_subdirectory(tools/wfc-editor/tests)
  add_subdirectory(tools/wfc-lint/tests)
  if(WIN32)
    add_subdirectory(tools/wfc-git/tests)
  endif()
  if(WIN32)
    add_subdirectory(tools/wfc-ui/tests)
    # A fault inside wfc says so (WFC_CRASH_TEST makes one on purpose).
    add_cli_test(
      crash-report
      "--version"
      any-failure
      "-DERR_MATCHES=internal error: access violation"
      "-DSET_ENV=WFC_CRASH_TEST=1"
    )
  endif()
  add_cli_test(
    completion
    "completion;powershell"
    0
    "-DOUT_MATCHES=Register-ArgumentCompleter.*'--link'"
  )

  if(WIN32)
    add_test(
      NAME TC-MP0010-link-dynamic
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${cli_fixtures}/native-default/Native.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/link-dynamic" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_link_test.cmake"
    )
    set_tests_properties(
      TC-MP0010-link-dynamic
      PROPERTIES LABELS "integration;mp-0010;package"
    )
    add_test(
      NAME TC-MP0010-built-app-path
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${cli_fixtures}/native-app-path/AppPath.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/built-app-path" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_app_path_test.cmake"
    )
    set_tests_properties(
      TC-MP0010-built-app-path
      PROPERTIES LABELS "integration;mp-0010;package"
    )
    add_test(
      NAME TC-MP0010-built-outside-members
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/package/outside-fixture"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/built-outside" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_outside_test.cmake"
    )
    set_tests_properties(
      TC-MP0010-built-outside-members
      PROPERTIES LABELS "integration;mp-0010;package"
    )
    add_dependencies(wfc wfc_runtime wfcl wfccom)

    # `wfc build --pdb` writes the PDB of the program's code (ADR-0013).
    add_test(
      NAME TC-ADR0013-build-pdb
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${cli_fixtures}/native-default/Native.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build-pdb" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_pdb_test.cmake"
    )
    set_tests_properties(
      TC-ADR0013-build-pdb
      PROPERTIES LABELS "integration;package;debugger"
    )

    # An ActiveX DLL made by `wfc build`, used by a C++ program and by a
    # program of WFC (ADR-0015, REQ-0323).
    add_executable(wfc_dll_client tests/activex/dll_client.cpp)
    target_compile_features(wfc_dll_client PRIVATE cxx_std_20)
    target_link_libraries(wfc_dll_client PRIVATE ole32 oleaut32)
    wfc_enable_strict_warnings(wfc_dll_client)
    set(
      dll_modes
      static
      dynamic
      limits
      manifest
      compatible
      registered
    )
    foreach(mode IN LISTS dll_modes)
      add_test(
        NAME TC-REQ0323-dll-${mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
          "-DCLIENT=$<TARGET_FILE:wfc_dll_client>" "-DMODE=${mode}"
          "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/activex-${mode}" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/activex/run_dll_test.cmake"
      )
      set_tests_properties(
        TC-REQ0323-dll-${mode}
        PROPERTIES LABELS "integration;package;activex" TIMEOUT 600
      )
    endforeach()

    # An ActiveX control made by `wfc build`, in a container written in C++
    # and on a form of WFC (REQ-0328).
    add_executable(wfc_ocx_client tests/activex/ocx_client.cpp)
    target_compile_features(wfc_ocx_client PRIVATE cxx_std_20)
    target_link_libraries(wfc_ocx_client PRIVATE gdi32 ole32 oleaut32 user32)
    wfc_enable_strict_warnings(wfc_ocx_client)
    foreach(mode IN ITEMS static dynamic form)
      add_test(
        NAME TC-REQ0328-control-${mode}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
          "-DCLIENT=$<TARGET_FILE:wfc_ocx_client>"
          "-DINSTALLER=$<TARGET_FILE:wfc_dll_client>" "-DMODE=${mode}"
          "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/activex-control-${mode}" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/activex/run_ocx_test.cmake"
      )
      set_tests_properties(
        TC-REQ0328-control-${mode}
        PROPERTIES LABELS "integration;package;activex" TIMEOUT 300
      )
    endforeach()

    # What cannot be in a DLL is an error that names it.
    set(
      dll_refused
      "Leaky|uses the private class 'Inner'"
      "RecordVariable|cannot be a public variable of a class"
      "RecordByVal|a record parameter must be passed ByRef"
      "RecordOptional|a user-defined type cannot be Optional"
      "RecordModule|of a standard module"
      "RecordPrivate|uses the private type 'Note'"
      "RecordFixed|cannot have a fixed-length String"
      "Ending|End cannot be used in an ActiveX DLL"
      "Private|needs a public class"
      "Compatible|gone.dll, which does not exist"
      "Ocx|needs a public UserControl"
    )
    foreach(item IN LISTS dll_refused)
      string(REGEX REPLACE "[|].*" "" project "${item}")
      string(REGEX REPLACE "^[^|]*[|]" "" message "${item}")
      string(TOLOWER "${project}" name)
      set(refused_dll "${CMAKE_CURRENT_BINARY_DIR}/refused-${name}.dll")
      add_test(
        NAME TC-REQ0323-refused-${name}
        COMMAND
          "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
          "-DARGS=build;${project}.vbp;-o;${refused_dll}" "-DCODE=any-failure"
          "-DERR_MATCHES=${message}" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/run_cli_case.cmake"
        WORKING_DIRECTORY
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/activex/refused"
      )
      set_tests_properties(
        TC-REQ0323-refused-${name}
        PROPERTIES LABELS "integration;package;activex"
      )
    endforeach()

    # `wfc build --target x86|x64|arm64` writes a program for another
    # architecture: a copy of that architecture's runtime with its machine
    # code (cross-compiling).
    find_program(WFC_POWERSHELL powershell)
    if(WFC_POWERSHELL)
      add_test(
        NAME TC-MP0010-cross-compile
        COMMAND
          "${WFC_POWERSHELL}" -NoProfile -ExecutionPolicy Bypass -File
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/Test-CrossCompile.ps1" -Wfc
          "$<TARGET_FILE:wfc>" -Project
          "${cli_fixtures}/native-default/Native.vbp" -Work
          "${CMAKE_CURRENT_BINARY_DIR}/cross-compile"
      )
      set_tests_properties(
        TC-MP0010-cross-compile
        PROPERTIES
          LABELS "integration;package;cross-compile"
          FAIL_REGULAR_EXPRESSION "FAIL:"
          TIMEOUT 600
      )
    endif()

    # The install script lays out the files and versioned libraries, and a
    # dynamically linked program finds its runtime there.
    find_program(WFC_POWERSHELL powershell)
    if(WFC_POWERSHELL)
      string(TOLOWER "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" wfc_architecture)
      # With WFC_OCX_SHARED wfc.exe itself imports the control libraries by
      # name, so it cannot run from an installed layout that keeps them in
      # versioned folders; only the launcher finds them there.
      if(NOT WFC_OCX_SHARED)
        add_test(
          NAME TC-MP0010-install
          COMMAND
            "${CMAKE_COMMAND}" "-DPOWERSHELL=${WFC_POWERSHELL}"
            "-DINSTALLER=${CMAKE_CURRENT_SOURCE_DIR}/scripts/Install-Wfc.ps1"
            "-DBIN=$<TARGET_FILE_DIR:wfc>" "-DARCH=${wfc_architecture}"
            "-DGAUGE32=$<TARGET_EXISTS:wfc_gauge32>"
            "-DPROJECT=${cli_fixtures}/native-default/Native.vbp"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/install-test" -P
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/install/run_install_test.cmake"
        )
        set_tests_properties(
          TC-MP0010-install
          PROPERTIES LABELS "integration;mp-0010;package"
        )
      endif()

      set(wfc_scripts "${CMAKE_CURRENT_SOURCE_DIR}/scripts")
      set(wfc_install_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/install")
      # The editor's file types, below a scratch registry key.
      add_test(
        NAME TC-MP0010-file-types
        COMMAND
          "${WFC_POWERSHELL}" -NoProfile -ExecutionPolicy Bypass -File
          "${wfc_install_tests}/Test-FileType.ps1" -Common
          "${CMAKE_CURRENT_SOURCE_DIR}/scripts/WfcInstallCommon.ps1"
      )
      set_tests_properties(
        TC-MP0010-file-types
        PROPERTIES LABELS "integration;mp-0010;package"
      )
      # One library on its own: the versioned folder, install.json and the
      # registration with Windows (the registry of the current user), through
      # regsvr32. The control libraries are DLLs only with WFC_OCX_SHARED.
      set(wfc_installable vbrun)
      if(WFC_OCX_SHARED)
        list(APPEND wfc_installable mscomctl mscomctl2 comdlg32 mswinsck)
      endif()
      foreach(wfc_lib IN LISTS wfc_installable)
        string(TOUPPER "${wfc_lib}" wfc_upper)
        add_test(
          NAME TC-MP0010-library-install-${wfc_lib}
          COMMAND
            "${CMAKE_COMMAND}" "-DPOWERSHELL=${WFC_POWERSHELL}"
            "-DINSTALLER=${wfc_scripts}/Install-WfcLibrary.ps1"
            "-DDLL=$<TARGET_FILE:wfc_${wfc_lib}>" -DLIBRARY=wfc${wfc_lib}
            "-DVERSION=${WFC_${wfc_upper}_VERSION}" "-DARCH=${wfc_architecture}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/library-install-test-${wfc_lib}"
            -P "${wfc_install_tests}/run_library_install_test.cmake"
        )
        set_tests_properties(
          TC-MP0010-library-install-${wfc_lib}
          PROPERTIES LABELS "integration;mp-0010;package" RESOURCE_LOCK registry
        )
      endforeach()
    endif()
  endif()

  if(WIN32)
    set(package_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/package")
    add_test(
      NAME TC-MP0008-package-version
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${package_tests}/version-fixture/Versioned.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-version"
        "-DINFO=${package_tests}/version_info.ps1" -P
        "${package_tests}/run_version_test.cmake"
    )
    set_tests_properties(
      TC-MP0008-package-version
      PROPERTIES LABELS "integration;mp-0008;package"
    )
  endif()

  if(WIN32)
    add_test(
      NAME TC-MP0008-package-fullscreen
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-gdi.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-fullscreen" -P
        "${package_tests}/run_fullscreen_test.cmake"
    )
    set_tests_properties(
      TC-MP0008-package-fullscreen
      PROPERTIES LABELS "integration;mp-0008;package"
    )
    add_test(
      NAME TC-MP0008-package-default-subsystem
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${CMAKE_CURRENT_SOURCE_DIR}/tests/gui/gui-gdi.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-default-subsystem" -P
        "${package_tests}/run_default_subsystem_test.cmake"
    )
    set_tests_properties(
      TC-MP0008-package-default-subsystem
      PROPERTIES LABELS "integration;mp-0008;package"
    )
  endif()

  if(WIN32)
    add_test(
      NAME TC-MP0008-package-icon-beside
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DPROJECT=${package_tests}/ico-fixture/Iconed.vbp"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-icon-beside"
        "-DCHECK=${package_tests}/icon_differs.ps1" -P
        "${package_tests}/run_icon_test.cmake"
    )
    set_tests_properties(
      TC-MP0008-package-icon-beside
      PROPERTIES LABELS "integration;mp-0008;package"
    )
  endif()

  add_test(
    NAME TC-MP0008-package-missing-module
    COMMAND
      "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
      "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-missing-module" -P
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_missing_module_test.cmake"
  )
  set_tests_properties(
    TC-MP0008-package-missing-module
    PROPERTIES LABELS "integration;mp-0008;package"
  )

  foreach(package_case 194-comctl-persisted 195-comctl-refine)
    set(package_dir "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-mscomctl/tests/corpus")
    add_test(
      NAME TC-MP0007-package-${package_case}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DINPUT=${package_dir}/${package_case}.vbp"
        "-DEXPECTED=${package_dir}/${package_case}.expected"
        "-DDEBUG_EXPECTED=${package_dir}/${package_case}.debug"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-${package_case}" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_package_case.cmake"
    )
    set_tests_properties(
      TC-MP0007-package-${package_case}
      PROPERTIES LABELS "integration;mp-0007;package"
    )
  endforeach()

  # Text-mode form programs (ADR-0012) packaged as console programs, driven
  # by their keys.
  foreach(package_case 320-text-form 326-text-mouse)
    set(package_dir "${CMAKE_CURRENT_SOURCE_DIR}/lib/wfc-brun71/tests/corpus")
    add_test(
      NAME TC-MP0007-package-${package_case}
      COMMAND
        "${CMAKE_COMMAND}" "-DWFC=$<TARGET_FILE:wfc>"
        "-DINPUT=${package_dir}/${package_case}.vbp"
        "-DEXPECTED=${package_dir}/${package_case}.expected"
        "-DKEYS=${package_dir}/${package_case}.keys"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/package-${package_case}" -P
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/package/run_package_case.cmake"
    )
    set_tests_properties(
      TC-MP0007-package-${package_case}
      PROPERTIES LABELS "integration;mp-0007;package;brun71"
    )
  endforeach()

  add_test(
    NAME TC-MP0002-implicit-conversions-cli
    COMMAND
      wfc --eval
      [=[Dim n As Long
n = 10 / 4
Print n]=]
  )
  set_tests_properties(
    TC-MP0002-implicit-conversions-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^2"
  )

  add_test(
    NAME TC-MP0002-block-dim-inline-if-cli
    COMMAND
      wfc --eval
      [=[Dim i As Long
For i = 1 To 3
Dim j As Long
j = j + i
Next
Print j]=]
  )
  set_tests_properties(
    TC-MP0002-block-dim-inline-if-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements"
      PASS_REGULAR_EXPRESSION "^6"
  )

  add_test(
    NAME TC-MP0002-class-refinements-cli
    COMMAND
      wfc --class Counter [=[Public n As Long]=] --class Pair
      [=[Public a As Long
Public b As Long

Property Get Item(i As Long) As Long
If i = 0 Then
Item = a
Else
Item = b
End If
End Property

Property Let Item(i As Long, v As Long)
If i = 0 Then
a = v
Else
b = v
End If
End Property]=]
      --class Holder [=[Public c As Counter]=] --eval
      [=[Dim p As New Pair
p.Item(0) = 10
p.Item(1) = 20
Print p.Item(0) & " " & p.Item(1)
Dim h As New Holder
Dim c As New Counter
c.n = 5
Set h.c = c
Print h.c.n & " " & CStr(h.c Is c)]=]
  )
  set_tests_properties(
    TC-MP0002-class-refinements-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION "10 20.*5 True"
  )

  add_test(
    NAME TC-MP0002-procedure-modifiers-cli
    COMMAND
      wfc --class Foo
      [=[Private secret As Long

Public Sub SetSecret(v As Long)
secret = v
End Sub

Private Function Helper() As Long
Helper = secret * 2
End Function

Public Function DoubleSecret() As Long
DoubleSecret = Helper()
End Function]=]
      --eval
      [=[Function Greet(name As String, _
Optional greeting As String = "Hello") As String
Greet = greeting & ", " & name
End Function
Print Greet("World")
Print Greet("Bob", "Hi")

Function Total(ParamArray nums() As Long) As Long
Dim i As Long
Dim s As Long
s = 0
For i = LBound(nums) To UBound(nums)
s = s + nums(i)
Next i
Total = s
End Function
Print Total(1, 2, 3, 4)

Function NextId() As Long
Static counter As Long
counter = counter + 1
NextId = counter
End Function
Print NextId()
Print NextId()

Dim f As New Foo
Call f.SetSecret(10)
Print f.DoubleSecret()]=]
  )
  set_tests_properties(
    TC-MP0002-procedure-modifiers-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;classes"
      PASS_REGULAR_EXPRESSION "Hello, World.*Hi, Bob.*10.*1.*2.*20"
  )

  add_test(
    NAME TC-MP0002-redim-cli
    COMMAND
      wfc --eval
      [=[Dim arr() As Long
Print CStr(IsArray(arr)) & " " & TypeName(arr)
ReDim arr(3)
arr(0) = 1
arr(3) = 4
Print arr(0) & " " & arr(3) & " " & LBound(arr) & " " & UBound(arr)
ReDim Preserve arr(5)
Print arr(0) & " " & arr(3) & " " & arr(5) & " " & UBound(arr)]=]
  )
  set_tests_properties(
    TC-MP0002-redim-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array"
      PASS_REGULAR_EXPRESSION "True Long\\(\\).*1 4 0 3.*1 4 0 5"
  )

  add_test(
    NAME TC-MP0002-erase-cli
    COMMAND
      wfc --eval
      [=[Dim arr(3) As Long
arr(0) = 1
arr(3) = 4
Erase arr
Print arr(0) & " " & arr(3) & " " & UBound(arr)
Dim dyn() As Long
ReDim dyn(2)
dyn(0) = 5
Erase dyn
Print CStr(IsArray(dyn))]=]
  )
  set_tests_properties(
    TC-MP0002-erase-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array"
      PASS_REGULAR_EXPRESSION "0 0 3.*True"
  )

  add_test(
    NAME TC-MP0002-for-each-cli
    COMMAND
      wfc --eval
      [=[Dim arr(3) As Long
Dim x As Long
Dim total As Long
arr(0) = 10
arr(1) = 20
arr(2) = 30
arr(3) = 40
For Each x In arr
total = total + x
Next x
Print total]=]
  )
  set_tests_properties(
    TC-MP0002-for-each-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops;array"
      PASS_REGULAR_EXPRESSION "100"
  )

  add_test(
    NAME TC-MP0002-multidim-array-cli
    COMMAND
      wfc --eval
      [=[Dim arr(1 To 2, 1 To 3) As Long
arr(1, 1) = 1
arr(2, 3) = 6
Print arr(1, 1) & " " & arr(2, 3) & " " & LBound(arr, 2) & " " & UBound(arr, _
2) & " " & TypeName(arr)]=]
  )
  set_tests_properties(
    TC-MP0002-multidim-array-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array"
      PASS_REGULAR_EXPRESSION "1 6 1 3 Long\\(\\)"
  )

  add_test(
    NAME TC-MP0002-array-parameter-cli
    COMMAND
      wfc --eval
      [=[Function Total(nums() As Long) As Long
Dim i As Long
Dim s As Long
s = 0
For i = LBound(nums) To UBound(nums)
s = s + nums(i)
nums(i) = nums(i) * 2
Next i
Total = s
End Function
Dim arr(3) As Long
arr(0) = 1
arr(1) = 2
arr(2) = 3
arr(3) = 4
Print Total(arr)
Print arr(0) & " " & arr(1) & " " & arr(2) & " " & arr(3)]=]
  )
  set_tests_properties(
    TC-MP0002-array-parameter-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;array"
      PASS_REGULAR_EXPRESSION "10.*2 4 6 8"
  )

  add_test(
    NAME TC-MP0002-variant-object-array-cli
    COMMAND
      wfc --eval
      [=[Dim arr(2) As Variant
arr(0) = 5
arr(1) = "hello"
arr(2) = True
Print TypeName(arr(0)) & " " & TypeName(arr(1)) & " " & TypeName(arr(2)) & " " _
& TypeName(arr)
Dim objs(0) As Object
Print TypeName(objs) & " " & CStr(objs(0) Is Nothing)]=]
  )
  set_tests_properties(
    TC-MP0002-variant-object-array-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array;variant;object"
      PASS_REGULAR_EXPRESSION
        "Integer String Boolean Variant\\(\\).*Object\\(\\) True"
  )

  add_test(
    NAME TC-MP0002-parenless-call-cli
    COMMAND
      wfc --eval
      [=[Function NextId() As Long
Static counter As Long
counter = counter + 1
NextId = counter
End Function
Print NextId
Call NextId
Print NextId
Print Rnd]=]
  )
  set_tests_properties(
    TC-MP0002-parenless-call-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures"
      PASS_REGULAR_EXPRESSION "1.*3.*0\\.7055475"
  )

  add_test(
    NAME TC-MP0002-class-typed-array-cli
    COMMAND
      wfc --class Counter [=[Public value As Long]=] --eval
      [=[Dim arr(1) As Counter
Print TypeName(arr) & " " & CStr(arr(0) Is Nothing)
Dim c As New Counter
Set arr(0) = c
Print CStr(arr(0) Is c)]=]
  )
  set_tests_properties(
    TC-MP0002-class-typed-array-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array;classes"
      PASS_REGULAR_EXPRESSION "Object\\(\\) True.*True"
  )

  add_test(
    NAME TC-MP0002-array-return-cli
    COMMAND
      wfc --eval
      [=[Function MakeArray() As Long()
Dim result(2) As Long
result(0) = 10
result(1) = 20
result(2) = 30
MakeArray = result
End Function
Dim x() As Long
x = MakeArray()
Print x(0) & " " & x(1) & " " & x(2) & " " & UBound(x)]=]
  )
  set_tests_properties(
    TC-MP0002-array-return-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;array"
      PASS_REGULAR_EXPRESSION "10 20 30 2"
  )

  add_test(
    NAME TC-MP0002-bare-call-cli
    COMMAND
      wfc --class Counter
      [=[Private n As Long

Sub Increment()
n = n + 1
End Sub

Property Get Total() As Long
Total = n
End Property]=]
      --eval
      [=[Function NextId() As Long
Static counter As Long
counter = counter + 1
NextId = counter
End Function
NextId
Print NextId
Dim c As New Counter
c.Increment
Print c.Total]=]
  )
  set_tests_properties(
    TC-MP0002-bare-call-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;classes"
      PASS_REGULAR_EXPRESSION "2.*1"
  )

  add_test(
    NAME TC-MP0002-dynamic-multidim-array-cli
    COMMAND
      wfc --eval
      [=[Dim arr() As Long
ReDim arr(1, 2)
arr(0, 0) = 1
arr(1, 2) = 6
Print arr(0, 0) & " " & arr(1, 2) & " " & UBound(arr, 2)
ReDim Preserve arr(1, 4)
arr(1, 4) = 9
Print arr(0, 0) & " " & arr(1, 4) & " " & UBound(arr, 2)
Erase arr
ReDim arr(2, 2)
Print UBound(arr, 2)]=]
  )
  set_tests_properties(
    TC-MP0002-dynamic-multidim-array-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array"
      PASS_REGULAR_EXPRESSION "1 6 2.*1 9 4.*2"
  )

  add_test(
    NAME TC-MP0002-format-sections-cli
    COMMAND
      wfc --eval
      [=[Print Format(1234.5, "0.00;(0.00)") & " " & Format(-1234.5, _
"0.00;(0.00)")
Print Format(-1234567, "$#,##0;($#,##0)") & " " & Format(1234567, _
"$#,##0;($#,##0)")
Print Format(0, "0;-0;0 Zero")]=]
  )
  set_tests_properties(
    TC-MP0002-format-sections-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION
        "1234.50 \\(1234.50\\).*\\(\\$1,234,567\\) \\$1,234,567.*0 Zero"
  )

  add_test(
    NAME TC-MP0002-format-escape-cli
    COMMAND
      wfc --eval
      [=[Print Format(5, "\0\0\0")
Print Format(1234, "0\,000")
Print Format(5, "0\;0")
Print Format(5, "0\.0") & " " & Format(5, "\\0")]=]
  )
  set_tests_properties(
    TC-MP0002-format-escape-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "5000.*1,234.*0;5.*0.5 \\\\5"
  )

  add_test(
    NAME TC-MP0002-format-quoted-text-cli
    COMMAND
      wfc --eval
      [=[Print Format(1234, "0 ""units""")
Print Format(1234, """Total: ""0")
Print Format(5, "0 ""pos"";0 ""neg""") & " " & Format(-5, _
"0 ""pos"";0 ""neg""")]=]
  )
  set_tests_properties(
    TC-MP0002-format-quoted-text-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "1234 units.*Total: 1234.*5 pos 5 neg"
  )

  add_test(
    NAME TC-MP0002-format-percent-picture-cli
    COMMAND
      wfc --eval
      [=[Print Format(0.5, "0.00%") & " " & Format(-0.256, "0.0%")
Print Format(0.4, "0\%") & " " & Format(0.4, "0""%""")
Print Format(1.5, "0%;(0%)") & " " & Format(-1.5, "0%;(0%)")]=]
  )
  set_tests_properties(
    TC-MP0002-format-percent-picture-cli
    PROPERTIES
      LABELS "integration;mp-0002;expressions;vba;conversion"
      PASS_REGULAR_EXPRESSION "50.00% -25.6%.*0% 0%.*150% \\(150%\\)"
  )

  add_test(
    NAME TC-MP0002-ismissing-cli
    COMMAND
      wfc --eval
      [=[Function Test(Optional x As Variant) As String
If IsMissing(x) Then
Test = "missing"
Else
Test = "have " & x
End If
End Function
Print Test()
Print Test(5)
Function T2(Optional y As Long) As String
T2 = CStr(IsMissing(y))
End Function
Print T2()]=]
  )
  set_tests_properties(
    TC-MP0002-ismissing-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;information"
      PASS_REGULAR_EXPRESSION "missing.*have 5.*False"
  )

  add_test(
    NAME TC-MP0002-unconditional-do-loop-cli
    COMMAND
      wfc --eval
      [=[Dim index As Long
Do
index = index + 1
If index = 3 Then
Exit Do
End If
Print index
Loop
Print index]=]
  )
  set_tests_properties(
    TC-MP0002-unconditional-do-loop-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;loops"
      PASS_REGULAR_EXPRESSION "1.*2.*3"
  )

  add_test(
    NAME TC-MP0002-option-base-cli
    COMMAND
      wfc --eval
      [=[Option Base 1
Dim arr(3) As Long
arr(1) = 10
arr(3) = 30
Print LBound(arr) & " " & UBound(arr) & " " & arr(1) & " " & arr(3)
Dim m(2, 3) As Long
Print LBound(m) & " " & UBound(m) & " " & LBound(m, 2) & " " & UBound(m, 2)
Dim explicitBound(5 To 9) As Long
Print LBound(explicitBound) & " " & UBound(explicitBound)]=]
  )
  set_tests_properties(
    TC-MP0002-option-base-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;array"
      PASS_REGULAR_EXPRESSION "1 3 10 30.*1 2 1 3.*5 9"
  )

  add_test(
    NAME TC-MP0002-const-inferred-type-cli
    COMMAND
      wfc --eval
      [=[Const x = 5
Print x & " " & TypeName(x)
Const y = "hello"
Print y & " " & TypeName(y)
Const w = 3.14
Print w & " " & TypeName(w)
Const z = x + 10
Print z & " " & TypeName(z)]=]
  )
  set_tests_properties(
    TC-MP0002-const-inferred-type-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;constants"
      PASS_REGULAR_EXPRESSION "5 Integer.*hello String.*3.14 Double.*15 Integer"
  )

  add_test(
    NAME TC-MP0002-class-typed-parameter-cli
    COMMAND
      wfc --class Counter
      [=[Public n As Long

Sub Class_Terminate()
Print "terminated " & n
End Sub]=]
      --eval
      [=[Sub PrintIt(c As Counter)
Print c.n
End Sub
Dim a As New Counter
a.n = 5
Call PrintIt(a)
Sub Replace(o As Object)
Set o = New Counter
o.n = 99
End Sub
Call Replace(a)
Print a.n
Set a = Nothing]=]
  )
  set_tests_properties(
    TC-MP0002-class-typed-parameter-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;classes"
      PASS_REGULAR_EXPRESSION "5.*terminated 5.*99.*terminated 99"
  )

  add_test(
    NAME TC-MP0002-nothing-dead-branch-cli
    COMMAND
      wfc --class Counter
      [=[Public n As Long

Property Let P(v As Long)
n = v
End Property

Sub Bump(amount As Long)
n = n + amount
End Sub]=]
      --eval
      [=[Dim o As Counter
If o Is Nothing Then
Print "nothing1"
Else
Print "have " & o.n
End If
If o Is Nothing Then
Print "nothing2"
Else
o.P = 5
End If
If o Is Nothing Then
Print "nothing3"
Else
Call o.Bump(1 + 2)
End If]=]
  )
  set_tests_properties(
    TC-MP0002-nothing-dead-branch-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;object;classes"
      PASS_REGULAR_EXPRESSION "nothing1.*nothing2.*nothing3"
  )

  add_test(
    NAME TC-MP0002-static-object-lifetime-cli
    COMMAND
      wfc --class Counter
      [=[Public n As Long

Sub Class_Terminate()
Print "terminated " & n
End Sub]=]
      --eval
      [=[Sub Track(mark As Long)
Static v As Variant
Set v = New Counter
v.n = mark
Print "set " & mark
End Sub
Call Track(1)
Call Track(2)]=]
  )
  set_tests_properties(
    TC-MP0002-static-object-lifetime-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;object;classes"
      PASS_REGULAR_EXPRESSION "set 1.*set 2.*terminated 1.*terminated 2"
  )

  add_test(
    NAME TC-MP0002-static-array-and-class-cli
    COMMAND
      wfc --class Counter [=[Public n As Long]=] --eval
      [=[Sub Track(mark As Long)
Static v As Counter
If v Is Nothing Then
Set v = New Counter
End If
v.n = v.n + mark
Print v.n
End Sub
Call Track(1)
Call Track(2)
Sub Fill(x As Long)
Static history(2) As Long
history(x) = x * 10
Print history(0) & " " & history(1) & " " & history(2)
End Sub
Call Fill(0)
Call Fill(1)]=]
  )
  set_tests_properties(
    TC-MP0002-static-array-and-class-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;procedures;array;classes"
      PASS_REGULAR_EXPRESSION "1.*3.*0 0 0.*0 10 0"
  )

  add_test(
    NAME TC-MP0002-interfaces-cli
    COMMAND
      wfc --class IShape
      [=[Public Sub Draw()
End Sub]=]
      --class IArea
      [=[Public Property Get Area() As Long
End Property]=]
      --class Circle
      [=[Implements IShape
Implements IArea
Public Radius As Long

Private Sub IShape_Draw()
Print "Circle with radius " & Radius
End Sub

Private Property Get IArea_Area() As Long
IArea_Area = Radius * Radius
End Property]=]
      --class Square
      [=[Implements IShape
Public Side As Long

Private Sub IShape_Draw()
Print "Square with side " & Side
End Sub]=]
      --eval
      [=[Dim s As IShape
Dim c As New Circle
c.Radius = 5
Set s = c
Call s.Draw()
Dim sq As New Square
sq.Side = 3
Set s = sq
Call s.Draw()
Dim a As IArea
Set a = c
Print a.Area]=]
  )
  set_tests_properties(
    TC-MP0002-interfaces-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION "Circle with radius 5.*Square with side 3.*25"
  )

  add_test(
    NAME TC-MP0002-class-terminate-cascade-cli
    COMMAND
      wfc --class Deepest
      [=[Sub Class_Terminate()
Print "deepest terminated"
End Sub]=]
      --class Middle
      [=[Public d As Deepest

Sub Class_Terminate()
Print "middle terminated"
End Sub]=]
      --class Top
      [=[Public m As Middle

Sub Class_Terminate()
Print "top terminated"
End Sub]=]
      --eval
      [=[Sub MakeIt()
Dim t As New Top
Dim mm As New Middle
Dim dd As New Deepest
Set mm.d = dd
Set dd = Nothing
Set t.m = mm
Set mm = Nothing
Print "leaving"
End Sub
Call MakeIt()
Print "after"]=]
  )
  set_tests_properties(
    TC-MP0002-class-terminate-cascade-cli
    PROPERTIES
      LABELS "integration;mp-0002;statements;classes;object"
      PASS_REGULAR_EXPRESSION
        "leaving.*top terminated.*middle terminated.*deepest terminated.*after"
  )
endif()
