function(generate_theme_options schema directory)
    set(reference theme_reference.generated.md theme_example.generated.toml theme.schema.json)
    set(files theme_options.generated.cppm theme_reader.generated.cpp theme_css.generated.cpp
        theme_defaults.css.inc theme_palettes.css.inc ${reference})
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
    # The options, configuration reader and embedded stylesheet share this rule.
    add_custom_target(theme_schema_sources DEPENDS ${outputs})

    # Only an explicit sync may update the checked-in copies.
    list(TRANSFORM reference PREPEND "${directory}/")
    add_custom_target(sync_theme_reference
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${reference} "${PROJECT_SOURCE_DIR}/examples/reference/"
        VERBATIM)
    add_dependencies(sync_theme_reference theme_schema_sources)
endfunction()
