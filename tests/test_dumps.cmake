string(RANDOM LENGTH 12 run_id)
set(work_dir "${CMAKE_CURRENT_BINARY_DIR}/dumps-${run_id}")
file(MAKE_DIRECTORY "${work_dir}")

foreach(mode IN ITEMS disabled enabled)
    set(args "")
    if(mode STREQUAL "enabled")
        set(args --dump)
    endif()

    execute_process(COMMAND "${DIFF_EXECUTABLE}" ${args} -e "x*x"
        WORKING_DIRECTORY "${work_dir}"
        RESULT_VARIABLE status OUTPUT_VARIABLE result OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT status EQUAL 0 OR NOT result STREQUAL "(2*x)")
        message(FATAL_ERROR "Unexpected differentiation result: ${result}")
    endif()

    foreach(name IN ITEMS original differentiated optimized)
        set(path "${work_dir}/${name}.dot")
        if(EXPECT_DUMPS AND mode STREQUAL "enabled")
            file(READ "${path}" contents)
            if(NOT contents MATCHES "^digraph Tree")
                message(FATAL_ERROR "Invalid DOT file: ${path}")
            endif()
        elseif(EXISTS "${path}")
            message(FATAL_ERROR "Unexpected dump: ${path}")
        endif()
    endforeach()
endforeach()

file(REMOVE_RECURSE "${work_dir}")
