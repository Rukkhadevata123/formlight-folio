add_library(test_manifest_json STATIC manifest_json.cpp)
target_sources(test_manifest_json PUBLIC FILE_SET CXX_MODULES FILES manifest_json.cppm)
target_link_libraries(test_manifest_json PRIVATE nlohmann_json)

add_folio_test(publish_site publish_site.cpp formlight_site)
add_folio_test(output_manifest output_manifest.cpp formlight_site formlight_theme test_manifest_json hash_library)
add_folio_test(publication_plan publication_plan.cpp formlight_site formlight_theme hash_library)
add_folio_test(previous_outputs previous_outputs.cpp formlight_site)
add_folio_test(republish_site republish_site.cpp formlight_site formlight_theme test_manifest_json)

add_executable(publication_restart_worker publication_restart.cpp interrupt_move.cpp)
target_link_libraries(publication_restart_worker PRIVATE formlight_site formlight_theme test_manifest_json)

function(add_restart_test name)
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND}
        "-DWORKER=$<TARGET_FILE:publication_restart_worker>" "-DPHASES=${ARGN}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/publication_restart.cmake")
endfunction()

add_restart_test(publication_restart           setup_renames interrupt_retire verify_retire retry_renames)
add_restart_test(publication_restart_conflict  setup_renames interrupt_retire verify_retire replace_and_retry)
add_restart_test(publication_restart_committed setup_renames interrupt_commit verify_commit retry_renames)
add_restart_test(publication_restart_first     setup_first interrupt_add retry_first)
add_restart_test(publication_restart_invalid   reject_invalid_journal)

if(NOT WIN32)
    target_link_options(publication_restart_worker PRIVATE "LINKER:--wrap=renameat2,--wrap=link,--wrap=unlink")
    add_restart_test(publication_restart_link          setup_renames interrupt_link verify_link retry_renames)
    add_restart_test(publication_restart_link_conflict setup_renames interrupt_link verify_link replace_and_retry)
    add_restart_test(publication_restart_link_race     setup_renames link_race)
    add_restart_test(publication_restart_link_undo     setup_renames link_undo link_stuck verify_link retry_renames)
endif()
