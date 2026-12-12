# Keep a blank line between fragments, independent of their final line endings.
set(css "")
set(separator "")
foreach(input IN LISTS INPUTS)
    file(READ "${input}" fragment)
    string(REGEX REPLACE "\n+$" "" fragment "${fragment}")
    string(APPEND css "${separator}${fragment}")
    set(separator "\n\n")
endforeach()

# Preserve @relative/path@ for EmbedThemeAssets, which knows the final asset URLs.
file(READ "${DARK_COLORS}" dark_colors)
string(REPLACE "@dark_colors@" "${dark_colors}" css "${css}")
file(READ "${THEME_DEFAULTS}" theme_defaults)
string(REPLACE "@theme_defaults@" "${theme_defaults}" css "${css}")
file(READ "${THEME_PALETTES}" theme_palettes)
string(REPLACE "@theme_palettes@" "${theme_palettes}" css "${css}")
file(CONFIGURE OUTPUT "${OUTPUT}" CONTENT "@css@\n" @ONLY NEWLINE_STYLE UNIX)
