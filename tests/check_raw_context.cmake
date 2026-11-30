set(dir "${CMAKE_CURRENT_BINARY_DIR}/raw-context-test")
file(MAKE_DIRECTORY "${dir}")

function(reject_raw snippet)
    file(WRITE "${dir}/post.tmpl" "<article>\n${snippet}\n</article>\n")
    execute_process(COMMAND "${COMPILER}" post.tmpl post.cpp WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE result ERROR_VARIABLE error)
    if(NOT result STREQUAL "1" OR NOT error MATCHES "post\\.tmpl:2: @raw requires HTML element content")
        message(FATAL_ERROR "Expected a placement error on line 2 for ${snippet}:\n${error}")
    endif()
endfunction()

reject_raw([=[<div title="a > b @raw(post.html_content)">title</div>]=])
reject_raw([=[<!-- @raw(post.html_content) -->]=])
reject_raw([=[<ScRiPt>@raw(post.html_content)</sCrIpT>]=])
reject_raw([=[<style>@raw(post.html_content)</style>]=])
reject_raw([=[<textarea>@raw(post.html_content)</textarea>]=])
reject_raw([=[<svg><svg></svg>@raw(post.html_content)</svg>]=])

file(WRITE "${dir}/post.tmpl" [=[<article data-label="a > b">
<!-- note --> <style>p { color: black }</style> <svg></svg>
<p>@(post.title)@raw(post.html_content)@raw(post.html_content)</p>
</article>
]=])
execute_process(COMMAND "${COMPILER}" post.tmpl post.cpp WORKING_DIRECTORY "${dir}" COMMAND_ERROR_IS_FATAL ANY)
file(READ "${dir}/post.cpp" code)
string(REGEX MATCHALL "out\\.append_raw\\(post\\.html_content\\)" raw_calls "${code}")
list(LENGTH raw_calls count)
if(NOT count EQUAL 2 OR NOT code MATCHES "out\\.append_html\\(post\\.title\\)")
    message(FATAL_ERROR "Expected one escaped title and two raw fragments:\n${code}")
endif()
