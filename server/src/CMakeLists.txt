# project "calendar-tools_server"

# the logic of the server (header-only), so that the tests can use it too
add_library(${PROJECT_NAME} INTERFACE)

target_include_directories(${PROJECT_NAME} INTERFACE
  ../include
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  ../include/calendar_server.h
)

target_link_libraries(${PROJECT_NAME} INTERFACE
  calendar-tools_parser
  calendar
  calendar_static-data
  httplib::httplib
)


add_executable(${PROJECT_NAME}_calendar-server
  main.cpp
)

# the name of the command (rather than calendar-tools_server_calendar-server)
set_target_properties(${PROJECT_NAME}_calendar-server PROPERTIES
  OUTPUT_NAME calendar-server
)

target_link_libraries(${PROJECT_NAME}_calendar-server PRIVATE
  ${PROJECT_NAME}
)
