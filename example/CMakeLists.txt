project("${PROJECT_NAME}_example" LANGUAGES NONE)

# the same example for each of the tools: is today a business day in London (for the command line tool it is in its help and the README;
# for the HTTP server it is a client which asks a running calendar-server)

add_subdirectory(excel)
add_subdirectory(python)
add_subdirectory(server)
