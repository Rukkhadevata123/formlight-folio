cmake_minimum_required(VERSION 4.5)
project(formlight-folio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(md4c CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(tomlplusplus CONFIG REQUIRED)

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
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        DEPENDS template_compiler "${CMAKE_CURRENT_SOURCE_DIR}/${input}"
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
add_library(formlight_theme STATIC src/render/html_writer.cpp "${post_source}" "${sidebar_source}" "${layout_source}")
target_sources(formlight_theme PUBLIC FILE_SET CXX_MODULES FILES
    src/render/html_writer.cppm
    src/theme/post.cppm
)

include(CTest)
if(BUILD_TESTING)
    add_executable(dependency_smoke tests/dependency_smoke.cpp)
    target_link_libraries(dependency_smoke PRIVATE
        md4c::md4c
        nlohmann_json::nlohmann_json
        tomlplusplus::tomlplusplus
    )
    add_test(NAME dependency_smoke COMMAND dependency_smoke)

    add_executable(render_post_test tests/render_post.cpp)
    target_link_libraries(render_post_test PRIVATE formlight_theme)
    add_test(NAME render_post COMMAND render_post_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/expected")

    function(add_template_diagnostic test_name fixture line detail)
        set(source "${CMAKE_CURRENT_BINARY_DIR}/${fixture}.generated.cpp")
        generate_post_template("tests/templates/${fixture}.html.tmpl" "${source}" ${ARGN})
        add_library(template_${fixture} OBJECT EXCLUDE_FROM_ALL "${source}")
        target_link_libraries(template_${fixture} PRIVATE formlight_theme)
        add_test(NAME "${test_name}" COMMAND "${CMAKE_COMMAND}"
            "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            "-DFIXTURE=${fixture}" "-DLINE=${line}" "-DDETAIL=${detail}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_template_diagnostic.cmake")
        set_tests_properties("${test_name}" PROPERTIES RUN_SERIAL TRUE)
    endfunction()

    add_template_diagnostic(template_diagnostic missing_member 3 titel)
    add_template_diagnostic(template_raw_requires_fragment raw_string 2 HtmlFragment)
    add_template_diagnostic(template_condition_diagnostic missing_condition_member 2 show_sidebra)
    add_template_diagnostic(template_loop_diagnostic missing_loop_range 2 tagz)
    add_template_diagnostic(template_partial_diagnostic wrong_partial_model 2 render_partial_sidebar)
    add_template_diagnostic(template_layout_diagnostic missing_layout_member 2 titel --layout)
    add_test(NAME template_conditions COMMAND "${CMAKE_COMMAND}"
        "-DCOMPILER=$<TARGET_FILE:template_compiler>" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_template_conditions.cmake")
    add_test(NAME template_raw_context COMMAND "${CMAKE_COMMAND}"
        "-DCOMPILER=$<TARGET_FILE:template_compiler>" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_raw_context.cmake")
endif()
