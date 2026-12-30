project("${PROJECT_NAME}_python" LANGUAGES NONE)

# Python bindings: calendar_tools.py calls the C API (calendar-tools_c-api) through ctypes, so they need nothing but Python itself;
# the module looks for the library in its own folder, so the build copies it there together with the module, the example and the test
# (to python/ in the build)

add_custom_target(${PROJECT_NAME} ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_FILE:calendar-tools_c-api>
    ${CMAKE_CURRENT_SOURCE_DIR}/calendar_tools.py
    ${CMAKE_CURRENT_SOURCE_DIR}/example.py
    ${CMAKE_CURRENT_SOURCE_DIR}/test/test_calendar_tools.py
    ${CMAKE_CURRENT_BINARY_DIR}
  # to make IDE to show these files as part of the project
  SOURCES
    calendar_tools.py
    example.py
    test/test_calendar_tools.py
)
add_dependencies(${PROJECT_NAME} calendar-tools_c-api)

# the tests (with unittest, from Python's standard library), if there is a Python;
# not with the sanitizers (as in CI), as their runtime would have to be loaded into Python before anything else
# (the C API itself is tested with them in c_api/test)
find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_Interpreter_FOUND)
  message(STATUS "No Python found, so the Python tests are not run")
elseif(CMAKE_CXX_FLAGS MATCHES "-fsanitize=")
  message(STATUS "Built with sanitizers, so the Python tests are not run")
else()
  add_test(
    NAME python
    COMMAND Python3::Interpreter -m unittest -v test_calendar_tools
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  )
endif()
