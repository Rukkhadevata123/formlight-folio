cmake_minimum_required(VERSION 4.5)
project(formlight-folio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(md4c CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(tomlplusplus CONFIG REQUIRED)

include(CTest)
if(BUILD_TESTING)
    add_executable(dependency_smoke tests/dependency_smoke.cpp)
    target_link_libraries(dependency_smoke PRIVATE
        md4c::md4c
        nlohmann_json::nlohmann_json
        tomlplusplus::tomlplusplus
    )
    add_test(NAME dependency_smoke COMMAND dependency_smoke)
endif()
