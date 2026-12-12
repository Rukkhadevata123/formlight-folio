add_folio_test(theme_schema schema.cpp formlight_theme_schema)
add_test(NAME theme_schema_cli COMMAND "${CMAKE_COMMAND}"
    "-DCOMPILER=$<TARGET_FILE:theme_schema_compiler>"
    "-DSCHEMA=${PROJECT_SOURCE_DIR}/src/theme/default/schema.toml"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/check_cli.cmake")
add_test(NAME theme_reference COMMAND "${CMAKE_COMMAND}"
    "-DGENERATED=${PROJECT_BINARY_DIR}/src/theme_schema"
    "-DREFERENCE=${PROJECT_SOURCE_DIR}/examples/reference"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/reference.cmake")
add_dependencies(theme_tests theme_schema_test theme_schema_sources)
set_tests_properties(theme_schema theme_schema_cli theme_reference PROPERTIES LABELS theme)
