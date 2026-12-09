file(MAKE_DIRECTORY "${WORK}")
set(project "${WORK}/Project.vbp")
set(output "${WORK}/app.exe")
file(REMOVE "${output}")
file(
  WRITE "${project}"
  "Type=Exe\nModule=Main; AbsentModule.bas\nStartup=\"Sub Main\"\n"
)
execute_process(
  COMMAND "${WFC}" build "${project}" -o "${output}"
  RESULT_VARIABLE result
  ERROR_VARIABLE errors
)
if(
  NOT result STREQUAL "2"
  OR NOT errors MATCHES "cannot read module: .*AbsentModule[.]bas"
)
  message(
    FATAL_ERROR
    "Expected a missing module error, got exit ${result}: ${errors}"
  )
endif()
if(EXISTS "${output}")
  message(
    FATAL_ERROR
    "An executable was created for a project with a missing module"
  )
endif()
