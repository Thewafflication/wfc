function(wfc_enable_strict_warnings target)
  if(MSVC)
    target_compile_options(
      "${target}"
      PRIVATE /W4 /WX /permissive- /Zc:__cplusplus /Zc:preprocessor
    )
  else()
    target_compile_options("${target}" PRIVATE -Wall -Wextra -Wpedantic -Werror)
    # REQ-0134 tailoring:
    # - WFC's aggregates leave members to their default member initializers on
    #   purpose; GCC reports every such initializer, MSVC /W4 has no such
    #   warning.
    # - GCC 12 reports false overlaps inside std::basic_string::replace (GCC
    #   bug 105651) once memcpy is inlined.
    target_compile_options(
      "${target}"
      PRIVATE
        -Wno-missing-field-initializers
        $<$<CXX_COMPILER_ID:GNU>:-Wno-restrict>
    )
  endif()
endfunction()
