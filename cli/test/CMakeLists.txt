# project "calendar-tools_cli"

# is-business-day is run as it is, and the test checks what it prints against its exit code
# (which of the two it is depends on the day the test is run, but it must never be an error)
add_test(
  NAME is-business-day
  COMMAND ${CMAKE_COMMAND} -DEXECUTABLE=$<TARGET_FILE:${PROJECT_NAME}> -P ${CMAKE_CURRENT_SOURCE_DIR}/is_business_day.cmake
)
