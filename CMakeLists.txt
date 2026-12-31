cmake_minimum_required(VERSION 3.28)

project("calendar-tools" VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED On)
set(CMAKE_CXX_EXTENSIONS Off)

# calendar-tools_c-api is a shared library, so the static libraries linked into it (calendar, calendar_static-data) must be position independent too
# (not needed on Windows, but on Linux the link fails without it)
set(CMAKE_POSITION_INDEPENDENT_CODE On)

set(CALENDAR_BUILD_TESTS_AND_EXAMPLES FALSE)

#find_package(Calendar)
include(FetchContent)
FetchContent_Declare(
  calendar
  GIT_REPOSITORY https://github.com/andreygorbachev/calendar.git
  GIT_TAG        main
)
FetchContent_MakeAvailable(calendar)

include(FetchContent)

set(BUILD_GMOCK Off) # I am not sure if this meant to be used outside of googletest

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.18.0
)

FetchContent_MakeAvailable(googletest)

# cpp-httplib (header-only), for calendar-server in server/: a release, not its main branch, as its changes are not ours;
# HTTP only, so none of the libraries it can use if they are there (OpenSSL for HTTPS, and compression), whatever the machine has
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE Off)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE Off)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE Off)
set(HTTPLIB_USE_ZSTD_IF_AVAILABLE Off)
set(HTTPLIB_INSTALL Off)

FetchContent_Declare(
  httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG        v0.52.0
)

FetchContent_MakeAvailable(httplib)

enable_testing()

add_subdirectory(parser) # reading dates and calendars (from ICS files) from text, for c_api and cli
add_subdirectory(c_api) # the C API (a DLL), used by the Excel add-in (excel/calendar.xlam) and the Python bindings in python/
add_subdirectory(cli) # command line tools (e.g. is-business-day)
add_subdirectory(server) # an HTTP server (calendar-server)
add_subdirectory(python) # Python bindings, through the C API
add_subdirectory(example) # the same example for each tool (is today a business day in London), for Excel and Python
