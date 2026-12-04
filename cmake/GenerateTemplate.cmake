function(generate_template input output)
    add_custom_command(
        OUTPUT "${output}"
        COMMAND template_compiler "${input}" "${output}.tmp" ${ARGN}
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${output}.tmp" "${output}"
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        DEPENDS template_compiler "${PROJECT_SOURCE_DIR}/${input}"
        BYPRODUCTS "${output}.tmp"
        VERBATIM
    )
endfunction()
