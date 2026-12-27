project("${PROJECT_NAME}_cli" LANGUAGES CXX)

# command line tools, linked statically to calendar (they do not use the C API in c_api)

add_subdirectory(src)
add_subdirectory(test)
