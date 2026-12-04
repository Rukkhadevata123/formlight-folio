execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --config "${CONFIG}" --target "template_${FIXTURE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
)
set(log "${output}\n${errors}")
if(result STREQUAL "0" OR NOT log MATCHES "${FIXTURE}\\.html\\.tmpl(:${LINE}(:[0-9]+)?|\\(${LINE}(,[0-9]+)?\\)):[^\n]*${DETAIL}")
    message(FATAL_ERROR "Expected a C++ diagnostic mentioning ${DETAIL} on ${FIXTURE}.html.tmpl line ${LINE}:\n${log}")
endif()
