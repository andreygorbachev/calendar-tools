# project "calendar-tools_cli"

add_executable(${PROJECT_NAME}
  is_business_day.cpp
)

# the name of the command (rather than calendar-tools_cli)
set_target_properties(${PROJECT_NAME} PROPERTIES
  OUTPUT_NAME is-business-day
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  calendar
  calendar_static-data
)
