add_library(formlight_html STATIC render/html_writer.cpp)
target_sources(formlight_html PUBLIC FILE_SET CXX_MODULES FILES render/html_writer.cppm)

add_library(formlight_file_io STATIC content/file_io.cpp)
target_sources(formlight_file_io PUBLIC FILE_SET CXX_MODULES FILES content/file_io.cppm)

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
add_library(formlight_theme_options STATIC site/config/theme/font_family.cpp "${theme_generated}/theme_css.generated.cpp")
add_dependencies(formlight_theme_options theme_schema_sources)
target_sources(formlight_theme_options PUBLIC FILE_SET theme_options TYPE CXX_MODULES
    BASE_DIRS "${theme_generated}" FILES "${theme_generated}/theme_options.generated.cppm")
target_sources(formlight_theme_options PUBLIC FILE_SET CXX_MODULES FILES site/config/theme/font_family.cppm)
target_link_libraries(formlight_theme_options PRIVATE formlight_source_text)

# Markdown and site configuration share the URL, metadata and TOML rules.
add_library(formlight_inputs STATIC
    content/output_path.cpp
    content/links/content_urls.cpp
    content/metadata/frontmatter.cpp
    content/metadata/license_toml.cpp
)
target_sources(formlight_inputs PUBLIC FILE_SET CXX_MODULES FILES
    content/output_path.cppm
    content/links/content_urls.cppm
    content/metadata/frontmatter.cppm
    content/metadata/license.cppm
    content/metadata/license_toml.cppm
    content/metadata/toml_values.cppm
)
target_link_libraries(formlight_inputs PUBLIC formlight_source_text PRIVATE tomlplusplus)
if(WIN32)
    target_link_libraries(formlight_inputs PRIVATE ws2_32)
endif()

# Keep site-specific readers out of the Markdown and link test binaries.
add_library(formlight_config STATIC
    site/config/config_file.cpp
    site/config/navigation_toml.cpp
    site/config/site_config.cpp
    site/config/theme/palette_toml.cpp
    site/config/theme/theme_config.cpp
    "${theme_generated}/theme_reader.generated.cpp"
)
add_dependencies(formlight_config theme_schema_sources)
target_sources(formlight_config PUBLIC FILE_SET CXX_MODULES FILES
    site/config/config_error.cppm
    site/config/navigation.cppm
    site/config/site_config.cppm
)
target_sources(formlight_config PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
    site/config/config_file.cppm
    site/config/navigation_toml.cppm
    site/config/theme/palette_toml.cppm
    site/config/theme/theme_reader.cppm
)
target_link_libraries(formlight_config PUBLIC formlight_inputs formlight_palettes formlight_theme_options
    PRIVATE formlight_file_io tomlplusplus)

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
target_link_libraries(formlight_markdown PUBLIC formlight_inputs formlight_html PRIVATE formlight_file_io md4c)

add_subdirectory(theme)
add_library(formlight_site STATIC
    site/site_pages.cpp
    site/site_metadata.cpp
    site/content_directory.cpp
    site/site_files.cpp
    site/assets/fingerprinted_file.cpp
    site/assets/search_index.cpp
    site/pages/page_head.cpp
    site/pages/article_navigation.cpp
    site/pages/archive_pages.cpp
    site/pages/home_pages.cpp
    site/publication/output_manifest.cpp
    site/publication/publication.cpp
    site/publication/publication_install.cpp
    site/publication/publication_io.cpp
    site/publication/publication_plan.cpp
    site/publication/publication_recovery.cpp
)
target_sources(formlight_site PUBLIC FILE_SET CXX_MODULES FILES
    site/assets/site_assets.cppm
    site/site_pages.cppm
    site/publication/publication.cppm
    site/publication/publication_transaction.cppm
)
target_sources(formlight_site PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
    site/assets/asset_files.cppm
    site/site_files.cppm
    site/pages/article_listing.cppm
    site/pages/page_head.cppm
    site/site_metadata.cppm
    site/publication/output_manifest.cppm
    site/publication/publication_io.cppm
)
target_link_libraries(formlight_site PUBLIC formlight_config formlight_markdown
    PRIVATE formlight_file_io formlight_theme nlohmann_json hash_library)

add_subdirectory(cli)
