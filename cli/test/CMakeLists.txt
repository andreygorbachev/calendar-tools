project("${PROJECT_NAME}_test" LANGUAGES CXX)

# the bank holidays as published on https://www.gov.uk/bank-holidays, the same files as in the parser's tests
configure_file(${PROJECT_SOURCE_DIR}/../../parser/test/data/england-and-wales.ics england-and-wales.ics COPYONLY)
configure_file(${PROJECT_SOURCE_DIR}/../../parser/test/data/scotland.ics scotland.ics COPYONLY)

add_executable(${PROJECT_NAME}
  is_business_day.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  calendar-tools_cli
  GTest::gtest_main
)

# the data next to the test executable too, for running it by itself (e.g. from Visual Studio's Test Explorer):
# with a multi-configuration generator (Visual Studio) it is in a folder of its configuration (e.g. Debug), while CTest runs it from this folder of the build
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${PROJECT_SOURCE_DIR}/../../parser/test/data/england-and-wales.ics
    ${PROJECT_SOURCE_DIR}/../../parser/test/data/scotland.ics
    $<TARGET_FILE_DIR:${PROJECT_NAME}>
)

include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME})


# and one end-to-end test of the command itself: it is run as it is, and the test checks what it prints against its exit code
# (which of the two it is depends on the day the test is run, but it must never be an error)
add_test(
  NAME is-business-day
  COMMAND ${CMAKE_COMMAND} -DEXECUTABLE=$<TARGET_FILE:calendar-tools_cli_is-business-day> -P ${CMAKE_CURRENT_SOURCE_DIR}/is_business_day.cmake
)
