# Fingerprint the exact bytes that are embedded, including line endings.
set(code "module formlight.folio.theme_assets;\nimport std;\nnamespace formlight::folio {\n")
string(APPEND code "std::span<const ThemeAsset> theme_stylesheets() {\n"
    "    using namespace std::string_view_literals;\n    static constexpr ThemeAsset sheets[]{\n")
foreach(file IN LISTS STYLESHEETS)
    get_filename_component(stem "${file}" NAME_WE)
    file(SHA256 "${file}" digest)
    string(SUBSTRING "${digest}" 0 16 fingerprint)
    string(APPEND code "        {\"assets/${stem}.css\", \"assets/${stem}.${fingerprint}.css\", \"\"\n")

    file(READ "${file}" bytes HEX)
    string(LENGTH "${bytes}" length)
    # Bound individual C++ literals and keep the generated source ASCII-only.
    set(offset 0)
    while(offset LESS length)
        string(SUBSTRING "${bytes}" ${offset} 1024 block)
        string(REGEX REPLACE "(..)" "\\\\x\\1" escaped "${block}")
        string(APPEND code "            \"${escaped}\"\n")
        math(EXPR offset "${offset} + 1024")
    endwhile()
    string(APPEND code "            \"\"sv},\n")
endforeach()
string(APPEND code "    };\n    return sheets;\n}\n}\n")
file(CONFIGURE OUTPUT "${OUTPUT}" CONTENT "${code}" @ONLY NEWLINE_STYLE UNIX)
