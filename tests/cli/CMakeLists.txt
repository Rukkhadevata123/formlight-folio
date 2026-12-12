foreach(command IN ITEMS new build theme_reference)
    add_test(NAME cli_${command} COMMAND ${CMAKE_COMMAND} "-DCASE=${command}"
        "-DGENERATED=${PROJECT_BINARY_DIR}/src/theme_schema"
        "-DFOLIO=$<TARGET_FILE:folio>" "-DVERSION=${FOLIO_VERSION}" -P "${CMAKE_CURRENT_SOURCE_DIR}/run.cmake")
endforeach()

find_package(Python3 3.9 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    foreach(command IN ITEMS preview dev live_reload theme_pack)
        add_test(NAME cli_${command} COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/${command}.py" "$<TARGET_FILE:folio>")
    endforeach()
else()
    message(STATUS "Python 3.9+ not found; skipping CLI HTTP tests")
endif()
