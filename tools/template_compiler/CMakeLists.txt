add_executable(template_compiler
    main.cpp
    compiler.cpp
    content_position.cpp
)
set_target_properties(template_compiler PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
target_link_libraries(template_compiler PRIVATE formlight_file_io)
target_sources(template_compiler PRIVATE FILE_SET CXX_MODULES FILES compiler.cppm)
