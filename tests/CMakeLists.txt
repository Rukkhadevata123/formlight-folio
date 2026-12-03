add_executable(dependency_smoke dependency_smoke.cpp)
target_link_libraries(dependency_smoke PRIVATE
    md4c
    nlohmann_json
    tomlplusplus
)
add_test(NAME dependency_smoke COMMAND dependency_smoke)

add_executable(markdown_references_test markdown_references.cpp)
target_link_libraries(markdown_references_test PRIVATE formlight_markdown)
add_test(NAME markdown_references COMMAND markdown_references_test)

add_executable(markdown_headings_test markdown_headings.cpp)
target_link_libraries(markdown_headings_test PRIVATE formlight_markdown)
add_test(NAME markdown_headings COMMAND markdown_headings_test)

add_executable(markdown_search_text_test markdown_search_text.cpp)
target_link_libraries(markdown_search_text_test PRIVATE formlight_markdown)
add_test(NAME markdown_search_text COMMAND markdown_search_text_test)

add_executable(reading_time_test reading_time.cpp)
target_link_libraries(reading_time_test PRIVATE formlight_markdown)
add_test(NAME reading_time COMMAND reading_time_test)

add_executable(table_of_contents_test table_of_contents.cpp)
target_link_libraries(table_of_contents_test PRIVATE formlight_markdown)
add_test(NAME table_of_contents COMMAND table_of_contents_test)

add_executable(article_routes_test article_routes.cpp)
target_link_libraries(article_routes_test PRIVATE formlight_markdown)
add_test(NAME article_routes COMMAND article_routes_test)

add_executable(article_links_test article_links.cpp)
target_link_libraries(article_links_test PRIVATE formlight_markdown)
add_test(NAME article_links COMMAND article_links_test)

add_executable(link_diagnostics_test link_diagnostics.cpp)
target_link_libraries(link_diagnostics_test PRIVATE formlight_markdown)
add_test(NAME link_diagnostics COMMAND link_diagnostics_test)

add_executable(page_anchors_test page_anchors.cpp)
target_link_libraries(page_anchors_test PRIVATE formlight_markdown formlight_theme)
add_test(NAME page_anchors COMMAND page_anchors_test)

add_executable(article_pages_test article_pages.cpp)
target_link_libraries(article_pages_test PRIVATE formlight_site)
add_test(NAME article_pages COMMAND article_pages_test)

add_executable(frontmatter_test frontmatter.cpp)
target_link_libraries(frontmatter_test PRIVATE formlight_markdown)
add_test(NAME frontmatter COMMAND frontmatter_test)

add_executable(site_config_test site_config.cpp)
target_link_libraries(site_config_test PRIVATE formlight_markdown)
add_test(NAME site_config COMMAND site_config_test)

add_executable(render_post_test render_post.cpp)
target_link_libraries(render_post_test PRIVATE formlight_theme)
add_test(NAME render_post COMMAND render_post_test "${CMAKE_CURRENT_SOURCE_DIR}/expected")

add_executable(markdown_html_test markdown_html.cpp)
target_link_libraries(markdown_html_test PRIVATE formlight_markdown formlight_theme)
add_test(NAME markdown_html COMMAND markdown_html_test)

add_executable(markdown_tables_test markdown_tables.cpp)
target_link_libraries(markdown_tables_test PRIVATE formlight_markdown)
add_test(NAME markdown_tables COMMAND markdown_tables_test)

add_executable(markdown_task_lists_test markdown_task_lists.cpp)
target_link_libraries(markdown_task_lists_test PRIVATE formlight_markdown)
add_test(NAME markdown_task_lists COMMAND markdown_task_lists_test)

add_executable(markdown_math_test markdown_math.cpp)
target_link_libraries(markdown_math_test PRIVATE formlight_markdown)
add_test(NAME markdown_math COMMAND markdown_math_test)

add_executable(markdown_notices_test markdown_notices.cpp)
target_link_libraries(markdown_notices_test PRIVATE formlight_markdown)
add_test(NAME markdown_notices COMMAND markdown_notices_test)

add_executable(markdown_footnotes_test markdown_footnotes.cpp)
target_link_libraries(markdown_footnotes_test PRIVATE formlight_markdown)
add_test(NAME markdown_footnotes COMMAND markdown_footnotes_test)

function(add_template_diagnostic test_name fixture line detail)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/${fixture}.generated.cpp")
    generate_post_template("tests/templates/${fixture}.html.tmpl" "${source}" ${ARGN})
    add_library(template_${fixture} OBJECT EXCLUDE_FROM_ALL "${source}")
    target_link_libraries(template_${fixture} PRIVATE formlight_theme)
    add_test(NAME "${test_name}" COMMAND "${CMAKE_COMMAND}"
        "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
        "-DFIXTURE=${fixture}" "-DLINE=${line}" "-DDETAIL=${detail}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check_template_diagnostic.cmake")
    set_tests_properties("${test_name}" PROPERTIES RUN_SERIAL TRUE)
endfunction()

add_template_diagnostic(template_diagnostic missing_member 3 titel)
add_template_diagnostic(template_raw_requires_fragment raw_string 2 HtmlFragment)
add_template_diagnostic(template_condition_diagnostic missing_condition_member 2 show_sidebra)
add_template_diagnostic(template_loop_diagnostic missing_loop_range 2 tagz)
# GCC identifies the parameter types on the template line and names the partial in a subsequent note.
add_template_diagnostic(template_partial_diagnostic wrong_partial_model 2
    "(render_partial_sidebar|invalid initialization of reference[^\n]*Post[^\n]*string)")
add_template_diagnostic(template_layout_diagnostic missing_layout_member 2 titel --layout)
add_test(NAME template_conditions COMMAND "${CMAKE_COMMAND}"
    "-DCOMPILER=$<TARGET_FILE:template_compiler>" -P "${CMAKE_CURRENT_SOURCE_DIR}/check_template_conditions.cmake")
add_test(NAME template_raw_context COMMAND "${CMAKE_COMMAND}"
    "-DCOMPILER=$<TARGET_FILE:template_compiler>" -P "${CMAKE_CURRENT_SOURCE_DIR}/check_raw_context.cmake")
