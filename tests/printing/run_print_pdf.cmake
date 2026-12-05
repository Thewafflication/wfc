# REQ-0321: runs PrintPdf.vbp on the system printers with its documents
# written to a file, and checks the PDF "Microsoft Print to PDF" made: two
# pages, portrait then landscape, with the picture. Skipped (the program
# prints nothing) when that printer is not installed.
# Usage: cmake -DWFC=<wfc> -DPROJECT=<PrintPdf.vbp> -DWORK=<dir> -P ...
get_filename_component(WORK "${WORK}" ABSOLUTE)
file(MAKE_DIRECTORY "${WORK}")
set(pdf "${WORK}/PrintPdf.pdf")
file(REMOVE "${pdf}")
file(TO_NATIVE_PATH "${pdf}" native_pdf)
set(ENV{WFC_PRINTER} system)
set(ENV{WFC_PRINTER_OUTPUT} "${native_pdf}")
execute_process(
  COMMAND "${WFC}" --interpret "${PROJECT}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE output
  ERROR_VARIABLE errors
)
if(output MATCHES "SKIP: [^\n]*")
  message("${CMAKE_MATCH_0}")
  return()
endif()
if(NOT code EQUAL 0 OR NOT output MATCHES "printed  1  1  2")
  message(FATAL_ERROR "the program failed (${code}):\n${output}\n${errors}")
endif()
# The spooler may finish writing the file after EndDoc returns.
foreach(attempt RANGE 60)
  if(EXISTS "${pdf}")
    file(STRINGS "${pdf}" tail REGEX "^%%EOF")
    if(tail)
      break()
    endif()
  endif()
  execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
if(NOT EXISTS "${pdf}")
  message(FATAL_ERROR "no PDF was written to ${pdf}")
endif()
file(STRINGS "${pdf}" header LIMIT_COUNT 1)
file(STRINGS "${pdf}" pages REGEX "^/Type /Page$")
file(STRINGS "${pdf}" boxes REGEX "^/MediaBox")
file(STRINGS "${pdf}" images REGEX "^/Subtype /Image$")
list(LENGTH pages page_count)
list(LENGTH images image_count)
if(NOT header MATCHES "^%PDF-" OR NOT page_count EQUAL 2 OR image_count LESS 1)
  message(
    FATAL_ERROR
    "unexpected PDF: ${header}, ${page_count} pages, ${image_count} images"
  )
endif()
string(REGEX MATCHALL [=[[0-9.]+ [0-9.]+ \]]=] sizes "${boxes}")
if(NOT sizes MATCHES [=[612(\.0)? 792(\.0)? \];792(\.0)? 612(\.0)? \]]=])
  message(FATAL_ERROR "page sizes are not portrait then landscape: ${boxes}")
endif()
message(STATUS "PDF with ${page_count} pages: ${boxes}")
