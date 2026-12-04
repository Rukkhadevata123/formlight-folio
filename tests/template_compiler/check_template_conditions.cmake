set(dir "${CMAKE_CURRENT_BINARY_DIR}/condition-test")
file(MAKE_DIRECTORY "${dir}")

function(reject_template text diagnostic)
    file(WRITE "${dir}/post.tmpl" "${text}")
    execute_process(COMMAND "${COMPILER}" post.tmpl post.cpp ${ARGN} WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE result ERROR_VARIABLE error)
    string(FIND "${error}" "post.tmpl:${diagnostic}" location)
    if(NOT result STREQUAL "1" OR location EQUAL -1)
        message(FATAL_ERROR "Expected '${diagnostic}', got '${error}' for:\n${text}")
    endif()
endfunction()

reject_template("<article>\n    @endif\n</article>" "2: unmatched @endif")
reject_template("\n@if (post.show_sidebar)\n@if(post.show_sidebar)\n@endif" "2: missing @endif")
reject_template("@if ()\n@endif" "1: expected @if (post.member)")
reject_template("@if (post.head..title)\n@endif" "1: expected @if (post.member)")
reject_template("@if (post.head.)\n@endif" "1: expected @if (post.member)")
reject_template("@if (post.show_sidebar ||)\n@endif" "1: expected @if (post.member)")
reject_template("@if (|| post.show_sidebar)\n@endif" "1: expected @if (post.member)")
reject_template("@if (post.show_sidebar || unknown())\n@endif" "1: expected @if (post.member)")
reject_template("@if (post.show_sidebar) extra\n@endif" "1: expected @if (post.member)")
reject_template("@if (post.show_sidebar)\n@endif extra" "2: unexpected text after @endif")
reject_template("<div title=\"\n@if (post.show_sidebar)\ntext\n@endif\n\">x</div>" "2: @if requires HTML element content")
reject_template("@if (post.show_sidebar)\n<style>\n@endif\n</style>" "3: @endif requires HTML element content")

reject_template("@for (auto tag : post.tags)\n@endfor" "1: expected @for (const auto& item : post.member)")
reject_template("@for (const auto& item : missing.entries)\n@endfor" "1: unknown loop variable")
reject_template("@for (const auto& item : post.tags)\n@endfor\n@(item.href)" "3: unknown loop variable")
reject_template("@endfor" "1: unmatched @endfor")
reject_template("<article>\n@for (const auto& tag : post.tags)" "2: missing @endfor")
reject_template("@for (const auto& tag : post.tags)\n@endif" "2: expected @endfor for block on line 1")
reject_template("@if (post.show_sidebar)\n@endfor" "2: expected @endif for block on line 1")
reject_template("@for (const auto& tag : post.tags)\n@endfor\n@(tag)" "3: unknown loop variable 'tag'")
reject_template("<style>\n@for (const auto& tag : post.tags)\n@endfor\n</style>" "2: @for requires HTML element content")

reject_template("<article>\n@include(sidebar)\n</article>" "2: expected @include(name, model)")
reject_template("<div title=\"\n@include(sidebar, post)\n\">x</div>" "2: @include requires HTML element content")
reject_template("@include(sidebar, post)" "1: partial 'sidebar' includes itself" --partial sidebar)

reject_template("<main>empty</main>" " layout requires one @body" --layout)
reject_template("<main>\n@body\n@body\n</main>" "3: duplicate @body (first on line 2)" --layout)
reject_template("@if (post.show_sidebar)\n@body\n@endif" "2: @body must be outside control blocks" --layout)
reject_template("@for (const auto& tag : post.tags)\n@body\n@endfor" "2: @body must be outside control blocks" --layout)
reject_template("<title>\n@body\n</title>" "2: @body requires HTML element content" --layout)
reject_template("@body(post)" "1: unexpected text after @body" --layout)
reject_template("@body" "1: @body requires a layout")
reject_template("@body" "1: @body requires a layout" --partial sidebar)

# Keep CRLF in static text; consume the indented control lines, including an @endif at EOF.
file(CONFIGURE OUTPUT "${dir}/post.tmpl"
    CONTENT "mail@if.example\n\t@if (post.show_sidebar)\n@if(post.show_sidebar)\n@(post.title)\n@endif\n"
    @ONLY NEWLINE_STYLE CRLF)
file(APPEND "${dir}/post.tmpl" "@endif")
execute_process(COMMAND "${COMPILER}" post.tmpl post.cpp WORKING_DIRECTORY "${dir}" COMMAND_ERROR_IS_FATAL ANY)
file(READ "${dir}/post.cpp" code)
foreach(fragment IN ITEMS [=[out.append_literal("mail@if.example\r\n"sv);]=]
                          "#line 2 \"post.tmpl\"\n    if (post.show_sidebar) {"
                          "#line 3 \"post.tmpl\"\n    if (post.show_sidebar) {"
                          "#line 4 \"post.tmpl\"\n    out.append_html(post.title);"
                          [=[out.append_literal("\r\n"sv);]=])
    string(FIND "${code}" "${fragment}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Missing generated code '${fragment}':\n${code}")
    endif()
endforeach()
