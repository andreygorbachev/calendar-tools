# project "calendar-tools_cli"

# the logic of the command line tools (header-only), so that the tests can use it too
add_library(${PROJECT_NAME} INTERFACE)

target_include_directories(${PROJECT_NAME} INTERFACE
  ../include
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  ../include/is_business_day.h
)

target_link_libraries(${PROJECT_NAME} INTERFACE
  calendar-tools_parser
  calendar
  calendar_static-data
)


add_executable(${PROJECT_NAME}_is-business-day
  main.cpp
)

# the name of the command (rather than calendar-tools_cli_is-business-day)
set_target_properties(${PROJECT_NAME}_is-business-day PROPERTIES
  OUTPUT_NAME is-business-day
)

target_link_libraries(${PROJECT_NAME}_is-business-day PRIVATE
  ${PROJECT_NAME}
)
