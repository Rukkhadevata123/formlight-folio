function(generate_theme_options schema directory)
    set(files theme_options.generated.cppm theme_reader.generated.cpp theme_css.generated.cpp
        theme_defaults.css.inc theme_palettes.css.inc)
    list(TRANSFORM files PREPEND "${directory}/" OUTPUT_VARIABLE outputs)
    list(TRANSFORM files PREPEND "${directory}/tmp/" OUTPUT_VARIABLE staged)
    add_custom_command(
        OUTPUT ${outputs}
        BYPRODUCTS ${staged}
        COMMAND theme_schema_compiler --generate "${schema}" "${directory}/tmp"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${staged} "${directory}"
        DEPENDS theme_schema_compiler "${schema}"
        VERBATIM
    )
    # The input library and the stylesheet pipeline in the theme subdirectory share this rule.
    add_custom_target(theme_schema_sources DEPENDS ${outputs})
endfunction()
