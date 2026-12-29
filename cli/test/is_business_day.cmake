# runs is-business-day (passed in as EXECUTABLE) and checks that it prints true with exit code 0, or false with exit code 1

execute_process(
  COMMAND ${EXECUTABLE} --calendar Europe/London # not the time zone of the machine, which might not be a calendar (e.g. UTC on a CI runner)
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

if(result EQUAL 0 AND output STREQUAL "true")
  message(STATUS "a business day")
elseif(result EQUAL 1 AND output STREQUAL "false")
  message(STATUS "not a business day")
else()
  message(FATAL_ERROR "unexpected: exit code ${result}, output '${output}', error '${error}'")
endif()
