add_folio_test(theme_schema schema.cpp formlight_theme_schema)
add_test(NAME theme_schema_cli COMMAND "${CMAKE_COMMAND}"
    "-DCOMPILER=$<TARGET_FILE:theme_schema_compiler>"
    "-DSCHEMA=${PROJECT_SOURCE_DIR}/src/theme/default/schema.toml"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/check_cli.cmake")
