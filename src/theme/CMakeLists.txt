add_library(formlight_theme STATIC pages.cpp)

function(add_theme_template name)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/${name}.generated.cpp")
    generate_template("src/theme/default/${name}.html.tmpl" "${source}" ${ARGN})
    target_sources(formlight_theme PRIVATE "${source}")
endfunction()

add_theme_template(post)
add_theme_template(article_layout --partial article_layout ArticleLayout)
add_theme_template(toc --partial toc)
add_theme_template(layout --layout)
add_theme_template(search --partial search PageHead)
add_theme_template(header --partial header SiteHeader)
add_theme_template(navigation_items --partial navigation_items BrowseNav)
add_theme_template(sidebar --partial sidebar ArticleSidebar)
add_theme_template(sidebar_entries --partial sidebar_entries SidebarGroup)
add_theme_template(not_found --partial not_found NotFoundPage)
add_theme_template(home --partial home HomePage)
add_theme_template(home_hero --partial home_hero HomePage)
add_theme_template(home_sidebar --partial home_sidebar HomeSidebar)
add_theme_template(profile --partial profile AuthorProfile)
add_theme_template(article_card --partial article_card ArticleCard)
add_theme_template(browse_links --partial browse_links BrowseNav)
add_theme_template(archive --partial archive ArchivePage)
add_theme_template(tag_detail --partial tag_detail TagPage)

# The system preference and explicit dark mode must use the same palette, even without JS.
set(styles_dir "${CMAKE_CURRENT_SOURCE_DIR}/default/styles")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${styles_dir}/dark.css.inc")
file(READ "${styles_dir}/dark.css.inc" dark_colors)
configure_file("${styles_dir}/razorfolio.css.in" razorfolio.css @ONLY NEWLINE_STYLE UNIX)

# The list order is the default theme's CSS cascade.
set(stylesheets code.css search.css mermaid.css math.css images.css print.css)
list(TRANSFORM stylesheets PREPEND "${styles_dir}/")
list(PREPEND stylesheets "${CMAKE_CURRENT_BINARY_DIR}/razorfolio.css")
set(scripts theme.js search.js pagination.js)
list(TRANSFORM scripts PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/default/scripts/")
set(content_scripts vendor/highlight.min.js code-blocks.js mermaid.js.in math.js.in images.js print.js)
list(TRANSFORM content_scripts PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/default/scripts/")
set(vendor_dir "${CMAKE_CURRENT_SOURCE_DIR}/default/scripts/vendor")
# The vendored distribution includes WOFF2, WOFF and TTF versions of each face.
file(GLOB katex_fonts CONFIGURE_DEPENDS "${vendor_dir}/katex/fonts/*.woff2"
    "${vendor_dir}/katex/fonts/*.woff" "${vendor_dir}/katex/fonts/*.ttf")
set(other_assets highlight-LICENSE.txt mermaid.tiny.js mermaid-LICENSE.txt
    katex/katex.min.js katex/LICENSE.txt katex/katex.min.css.in)
list(TRANSFORM other_assets PREPEND "${vendor_dir}/")
list(PREPEND other_assets ${katex_fonts})
set(asset_source "${CMAKE_CURRENT_BINARY_DIR}/theme_assets.generated.cpp")
set(embed_script "${PROJECT_SOURCE_DIR}/cmake/EmbedThemeAssets.cmake")
add_custom_command(
    OUTPUT "${asset_source}"
    COMMAND "${CMAKE_COMMAND}" "-Dstylesheet=${stylesheets}" "-Dscript=${scripts}"
            "-Dcontent_script=${content_scripts}" "-Dother=${other_assets}" "-Dvendor_dir=${vendor_dir}" "-DOUTPUT=${asset_source}" -P "${embed_script}"
    DEPENDS ${stylesheets} ${scripts} ${content_scripts} ${other_assets} "${embed_script}"
    VERBATIM
)
target_sources(formlight_theme PRIVATE "${asset_source}")
target_sources(formlight_theme PUBLIC FILE_SET CXX_MODULES FILES pages.cppm assets.cppm)
target_link_libraries(formlight_theme PUBLIC formlight_html)
