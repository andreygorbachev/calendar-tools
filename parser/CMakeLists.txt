project("${PROJECT_NAME}_parser" LANGUAGES CXX)

# reading dates and calendars (from ICS files) from text, and writing dates, used by c_api and cli (header-only)

add_library(${PROJECT_NAME} INTERFACE)

target_include_directories(${PROJECT_NAME} INTERFACE
  include
)

# to make IDE to show this file as part of the project
target_sources(${PROJECT_NAME} PRIVATE
  include/parse.h
  include/ics.h
)

target_link_libraries(${PROJECT_NAME} INTERFACE
  calendar
)

add_subdirectory(test)
