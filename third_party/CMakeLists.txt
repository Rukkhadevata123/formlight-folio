add_library(md4c STATIC md4c/md4c.c md4c/md4c-html.c md4c/entity.c)
target_include_directories(md4c SYSTEM PUBLIC md4c)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE nlohmann-json/include)

add_library(tomlplusplus INTERFACE)
target_include_directories(tomlplusplus SYSTEM INTERFACE tomlplusplus/include)

add_library(hash_library STATIC hash-library/sha256.cpp)
set_target_properties(hash_library PROPERTIES CXX_SCAN_FOR_MODULES OFF CXX_MODULE_STD OFF)
target_include_directories(hash_library SYSTEM PUBLIC hash-library)
