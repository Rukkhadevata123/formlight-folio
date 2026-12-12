add_library(formlight_html STATIC render/html_writer.cpp)
target_sources(formlight_html PUBLIC FILE_SET CXX_MODULES FILES render/html_writer.cppm)

# Keep source locations usable by build tools without depending on the site configuration reader.
add_library(formlight_source_text STATIC content/source_text.cpp)
target_sources(formlight_source_text PUBLIC FILE_SET CXX_MODULES FILES content/source_text.cppm)

# The build tool and the site use identical palette rules without importing site configuration.
add_library(formlight_palettes STATIC theme/palettes.cpp)
target_sources(formlight_palettes PUBLIC FILE_SET CXX_MODULES FILES theme/palettes.cppm)
target_link_libraries(formlight_palettes PRIVATE formlight_source_text)

# The renderer and configuration readers share generated types without sharing the TOML parser.
set(theme_generated "${CMAKE_CURRENT_BINARY_DIR}/theme_schema")
generate_theme_options("${CMAKE_CURRENT_SOURCE_DIR}/theme/default/schema.toml" "${theme_generated}")
add_library(formlight_theme_options STATIC site/config/font_family.cpp "${theme_generated}/theme_css.generated.cpp")
add_dependencies(formlight_theme_options theme_schema_sources)
target_sources(formlight_theme_options PUBLIC FILE_SET theme_options TYPE CXX_MODULES
    BASE_DIRS "${theme_generated}" FILES "${theme_generated}/theme_options.generated.cppm")
target_sources(formlight_theme_options PUBLIC FILE_SET CXX_MODULES FILES site/config/font_family.cppm)
target_link_libraries(formlight_theme_options PRIVATE formlight_source_text)

# Metadata and configuration readers share the TOML, text and URL rules.
add_library(formlight_inputs STATIC
    content/output_path.cpp
    content/links/content_urls.cpp
    content/metadata/frontmatter.cpp
    content/metadata/license_toml.cpp
    site/config/config_file.cpp
    site/config/navigation_toml.cpp
    site/config/palette_toml.cpp
    site/config/site_config.cpp
    site/config/theme_config.cpp
    "${theme_generated}/theme_reader.generated.cpp"
)
add_dependencies(formlight_inputs theme_schema_sources)
target_sources(formlight_inputs PUBLIC FILE_SET CXX_MODULES FILES
    content/output_path.cppm
    content/links/content_urls.cppm
    content/metadata/frontmatter.cppm
    content/metadata/license.cppm
    site/config/config_error.cppm
    site/config/navigation.cppm
    site/config/site_config.cppm
)
target_sources(formlight_inputs PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
    content/metadata/license_toml.cppm
    content/metadata/toml_values.cppm
    site/config/config_file.cppm
    site/config/navigation_toml.cppm
    site/config/palette_toml.cppm
    site/config/theme_reader.cppm
)
target_link_libraries(formlight_inputs PUBLIC formlight_source_text formlight_palettes formlight_theme_options PRIVATE tomlplusplus)
if(WIN32)
    target_link_libraries(formlight_inputs PRIVATE ws2_32)
endif()

add_library(formlight_markdown STATIC
    content/html_entities.cpp
    content/markdown/markdown_content.cpp
    content/markdown/markdown_headings.cpp
    content/markdown/markdown_html.cpp
    content/markdown/markdown_parser.cpp
    content/links/article_links.cpp
    content/links/article_routes.cpp
    content/links/html_anchors.cpp
    content/links/link_diagnostics.cpp
    content/links/markdown_references.cpp
)
target_sources(formlight_markdown PUBLIC FILE_SET CXX_MODULES FILES
    content/markdown/markdown_content.cppm
    content/links/article_links.cppm
    content/links/article_routes.cppm
    content/links/link_diagnostics.cppm
    content/links/markdown_references.cppm
)
target_sources(formlight_markdown PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
    content/html_entities.cppm
    content/markdown/markdown_parser.cppm
)
target_link_libraries(formlight_markdown PUBLIC formlight_inputs formlight_html PRIVATE md4c)

add_subdirectory(theme)
add_library(formlight_site STATIC
    site/site_pages.cpp
    site/site_metadata.cpp
    site/fingerprinted_file.cpp
    site/search_index.cpp
    site/page_head.cpp
    site/article_navigation.cpp
    site/archive_pages.cpp
    site/home_pages.cpp
    site/content_directory.cpp
    site/publication/output_manifest.cpp
    site/publication/publication.cpp
    site/publication/publication_install.cpp
    site/publication/publication_io.cpp
    site/publication/publication_plan.cpp
    site/publication/publication_recovery.cpp
)
target_sources(formlight_site PUBLIC FILE_SET CXX_MODULES FILES
    site/site_assets.cppm
    site/site_pages.cppm
    site/publication/publication.cppm
    site/publication/publication_transaction.cppm
)
target_sources(formlight_site PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
    site/article_listing.cppm
    site/page_head.cppm
    site/site_metadata.cppm
    site/publication/output_manifest.cppm
    site/publication/publication_io.cppm
)
target_link_libraries(formlight_site PUBLIC formlight_markdown PRIVATE formlight_theme nlohmann_json hash_library)

add_subdirectory(cli)
