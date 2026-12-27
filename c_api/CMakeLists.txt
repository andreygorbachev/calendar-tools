project("${PROJECT_NAME}_c-api" LANGUAGES CXX)

# the C API (a DLL), used by the Excel add-in in excel/, which refers to it by its name (calendar-tools_c-api) in its Declare statements

add_subdirectory(src)
add_subdirectory(test)
