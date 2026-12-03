add_library(md4c STATIC md4c/md4c.c md4c/md4c-html.c md4c/entity.c)
target_include_directories(md4c SYSTEM PUBLIC md4c)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE nlohmann-json/include)

add_library(tomlplusplus INTERFACE)
target_include_directories(tomlplusplus SYSTEM INTERFACE tomlplusplus/include)
