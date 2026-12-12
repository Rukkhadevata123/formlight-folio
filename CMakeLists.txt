cmake_minimum_required(VERSION 4.5)
if(NOT DEFINED FOLIO_VERSION)
    set(FOLIO_VERSION "0.1.0")
endif()
set(number "(0|[1-9][0-9]*)")
set(label "(0|[1-9][0-9]*|[0-9]*[A-Za-z-][A-Za-z0-9-]*)")
if(NOT FOLIO_VERSION MATCHES "^(${number}\\.${number}\\.${number})(-${label}(\\.${label})*)?$")
    message(FATAL_ERROR "Expected a version such as 1.0.0 or 1.0.0-rc.1")
endif()
# CMake project versions are numeric. The CLI and archives also carry the prerelease suffix.
project(formlight-folio VERSION "${CMAKE_MATCH_1}" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(third_party)

include(cmake/GenerateTemplate.cmake)
include(cmake/GenerateThemeOptions.cmake)
add_subdirectory(tools/template_compiler)
add_subdirectory(tools/theme_schema_compiler)
add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

include(cmake/Packaging.cmake)
