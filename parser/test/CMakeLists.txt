project("${PROJECT_NAME}_test" LANGUAGES CXX)

configure_file(data/england-and-wales.ics england-and-wales.ics COPYONLY)
configure_file(data/scotland.ics scotland.ics COPYONLY)
configure_file(data/northern-ireland.ics northern-ireland.ics COPYONLY)

add_executable(${PROJECT_NAME}
  parse.cpp
  ics.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  calendar-tools_parser
  calendar_static-data # to compare the published bank holidays with static data
  GTest::gtest_main
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  data/england-and-wales.ics
  data/scotland.ics
  data/northern-ireland.ics
)

include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME})
