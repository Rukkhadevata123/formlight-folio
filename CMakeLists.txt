cmake_minimum_required(VERSION 4.5)
project(formlight-folio LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(third_party)

add_library(formlight_html STATIC src/render/html_writer.cpp)
target_sources(formlight_html PUBLIC FILE_SET CXX_MODULES FILES src/render/html_writer.cppm)

add_library(formlight_markdown STATIC
    src/content/headings/markdown_headings.cpp
    src/content/links/article_links.cpp
    src/content/links/article_routes.cpp
    src/content/links/content_urls.cpp
    src/content/links/html_anchors.cpp
    src/content/html_entities.cpp
    src/content/links/markdown_references.cpp
    src/content/metadata/frontmatter.cpp
    src/content/metadata/license_toml.cpp
    src/content/source_text.cpp
    src/content/markdown_parser.cpp
    src/content/markdown_content.cpp
    src/content/markdown_html.cpp
    src/site/config_file.cpp
    src/site/navigation_toml.cpp
    src/site/site_config.cpp
    src/site/theme_config.cpp
)
target_sources(formlight_markdown PUBLIC FILE_SET CXX_MODULES FILES
    src/content/markdown_content.cppm
    src/content/links/article_links.cppm
    src/content/links/article_routes.cppm
    src/content/links/markdown_references.cppm
    src/content/metadata/frontmatter.cppm
    src/content/metadata/license.cppm
    src/site/config_error.cppm
    src/site/navigation.cppm
    src/site/site_config.cppm
)
target_sources(formlight_markdown PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
    src/content/html_entities.cppm
    src/content/markdown_parser.cppm
    src/content/links/content_urls.cppm
    src/content/metadata/license_toml.cppm
    src/content/metadata/toml_values.cppm
    src/content/source_text.cppm
    src/site/config_file.cppm
    src/site/navigation_toml.cppm
)
target_link_libraries(formlight_markdown PUBLIC formlight_html PRIVATE md4c tomlplusplus)
if(WIN32)
    target_link_libraries(formlight_markdown PRIVATE ws2_32)
endif()

add_executable(template_compiler
    tools/template_compiler/main.cpp
    tools/template_compiler/compiler.cpp
    tools/template_compiler/content_position.cpp
)
target_sources(template_compiler PRIVATE FILE_SET CXX_MODULES FILES tools/template_compiler/compiler.cppm)

function(generate_post_template input output)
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

set(post_template src/theme/default/post.html.tmpl)
set(post_source "${CMAKE_CURRENT_BINARY_DIR}/post.generated.cpp")
generate_post_template("${post_template}" "${post_source}")
set(sidebar_source "${CMAKE_CURRENT_BINARY_DIR}/sidebar.generated.cpp")
generate_post_template(src/theme/default/sidebar.html.tmpl "${sidebar_source}" --partial sidebar)
set(layout_source "${CMAKE_CURRENT_BINARY_DIR}/layout.generated.cpp")
generate_post_template(src/theme/default/layout.html.tmpl "${layout_source}" --layout)
add_library(formlight_theme STATIC "${post_source}" "${sidebar_source}" "${layout_source}")
target_sources(formlight_theme PUBLIC FILE_SET CXX_MODULES FILES src/theme/post.cppm)
target_link_libraries(formlight_theme PUBLIC formlight_html)

add_library(formlight_site STATIC src/site/article_pages.cpp)
target_sources(formlight_site PUBLIC FILE_SET CXX_MODULES FILES src/site/article_pages.cppm)
target_link_libraries(formlight_site PUBLIC formlight_markdown PRIVATE formlight_theme)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
