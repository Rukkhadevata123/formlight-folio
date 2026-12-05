cmake_minimum_required(VERSION 4.5)
project(formlight-folio VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(third_party)

include(cmake/GenerateTemplate.cmake)
add_subdirectory(tools/template_compiler)
add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

include(cmake/Packaging.cmake)
