execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --config "${CONFIG}" --target template_missing_member
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
)
set(log "${output}\n${errors}")
if(result STREQUAL "0" OR NOT log MATCHES "missing_member\\.html\\.tmpl(:3(:[0-9]+)?|\\(3(,[0-9]+)?\\)):[^\n]*titel")
    message(FATAL_ERROR "Expected a C++ diagnostic for post.titel on template line 3:\n${log}")
endif()
