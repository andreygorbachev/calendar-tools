# the C API (a DLL called calendar-tools, as the Excel add-in in excel/ refers to it by this name)
# (no project() here, so that the names of the targets stay calendar-tools and calendar-tools_test)

add_subdirectory(src)
add_subdirectory(test)
