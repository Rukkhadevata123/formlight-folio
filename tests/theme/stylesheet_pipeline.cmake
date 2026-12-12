cmake_minimum_required(VERSION 4.5)

set(scripts "${CMAKE_CURRENT_LIST_DIR}/../../cmake")
set(root "${CMAKE_CURRENT_BINARY_DIR}/theme-stylesheet-pipeline")
set(merged "${root}/main.css.in")

# Two fragments with the same basename, CRLF, extra blank lines and no final newline.
file(WRITE "${root}/a/page.css" ":root {\r\n@theme_defaults@@dark_colors@}\r\n@theme_palettes@\r\n")
file(WRITE "${root}/palette.inc" ":root[data-seed=x] { --seed-h: 15; }")
file(WRITE "${root}/theme_defaults.css.inc" "    --size: 12px;\r\n")
file(WRITE "${root}/b/page.css" "a { background: url(@icons/link.svg@), url(../paper.png); }")
file(WRITE "${root}/dark.css.inc" "    color-scheme: dark;\r\n")
file(WRITE "${root}/vendor/icons/link.svg" "<svg/>")
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DINPUTS=${root}/a/page.css;${root}/b/page.css"
            "-DDARK_COLORS=${root}/dark.css.inc" "-DTHEME_DEFAULTS=${root}/theme_defaults.css.inc"
            "-DTHEME_PALETTES=${root}/palette.inc" "-DOUTPUT=${merged}" -P "${scripts}/MergeThemeStyles.cmake"
    COMMAND_ERROR_IS_FATAL ANY
)

function(embed stylesheets)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-Dstylesheet=${stylesheets}" "-Dvendor_dir=${root}/vendor"
                "-Dother=${root}/vendor/icons/link.svg" "-DOUTPUT=${root}/assets.cpp" -P "${scripts}/EmbedThemeAssets.cmake"
        WORKING_DIRECTORY "${root}" RESULT_VARIABLE status ERROR_VARIABLE error
    )
    if(ARGC EQUAL 1)
        if(NOT status EQUAL 0)
            message(FATAL_ERROR "${error}")
        endif()
    elseif(status EQUAL 0 OR NOT error MATCHES "${ARGV1}")
        message(FATAL_ERROR "Expected ${ARGV1}, got ${status} ${error}")
    endif()
endfunction()

embed("${merged}")
string(SHA256 icon "<svg/>")
string(SUBSTRING "${icon}" 0 16 icon)
set(expected ":root {\n    --size: 12px;\n    color-scheme: dark;\n}\n:root[data-seed=x] { --seed-h: 15; }\n\na { background: url(./icons/link.${icon}.svg), url(../paper.png); }\n")
string(SHA256 digest "${expected}")
file(SHA256 "${root}/prepared/main.css" actual)
if(NOT actual STREQUAL digest)
    message(FATAL_ERROR "Unexpected merged CSS bytes or relative references")
endif()

# Fragments have no URLs of their own, but published names must be unambiguous.
file(WRITE "${root}/b/Main.css" "p {}")
embed("${merged};${root}/b/Main.css" "Duplicate theme asset Main.css")
file(WRITE "${root}/missing.css.in" "p { background: url(@missing.svg@); }")
embed("${root}/missing.css.in" "Unresolved asset reference @missing.svg@")
