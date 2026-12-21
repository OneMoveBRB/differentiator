add_executable(test_api test_api.c)
target_link_libraries(test_api PRIVATE differentiator project_warnings)
add_test(NAME api COMMAND test_api)

add_test(NAME file_input COMMAND diff --input ${PROJECT_SOURCE_DIR}/examples/in.txt)
set_tests_properties(file_input PROPERTIES PASS_REGULAR_EXPRESSION "cos")

add_test(NAME missing_file COMMAND diff --input missing.txt)
set_tests_properties(missing_file PROPERTIES WILL_FAIL TRUE)

find_package(Python3 COMPONENTS Interpreter QUIET)

if(Python3_Interpreter_FOUND)
    add_test(NAME numerical COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/numerical.py $<TARGET_FILE:diff>)
endif()

add_executable(test_parser test_parser.c)
target_include_directories(test_parser PRIVATE ../src)
target_link_libraries(test_parser PRIVATE differentiator project_warnings)
add_test(NAME parser COMMAND test_parser)

add_executable(test_optimizations test_optimizations.c)
target_include_directories(test_optimizations PRIVATE ../src)
target_link_libraries(test_optimizations PRIVATE differentiator project_warnings)
add_test(NAME optimizations COMMAND test_optimizations)
set_tests_properties(optimizations PROPERTIES TIMEOUT 10)

add_executable(test_partials test_partials.c)
target_link_libraries(test_partials PRIVATE differentiator project_warnings)
add_test(NAME partials COMMAND test_partials)

add_test(NAME partial_cli COMMAND diff -e "x*y" --var x)
set_tests_properties(partial_cli PROPERTIES PASS_REGULAR_EXPRESSION "^y")

add_executable(test_latex test_latex.c)
target_link_libraries(test_latex PRIVATE differentiator project_warnings)
add_test(NAME latex COMMAND test_latex)

add_test(NAME latex_cli COMMAND diff --latex -e "\\sqrt{x}")
set_tests_properties(latex_cli PROPERTIES PASS_REGULAR_EXPRESSION "frac.*cdot.*sqrt")

add_executable(test_dump_api test_dump_api.c)
target_link_libraries(test_dump_api PRIVATE differentiator project_warnings)

add_test(NAME dumps COMMAND ${CMAKE_COMMAND}
    -DDIFF_EXECUTABLE=$<TARGET_FILE:diff>
    -DAPI_TEST=$<TARGET_FILE:test_dump_api>
    -DEXPECT_DUMPS=$<CONFIG:Debug>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/test_dumps.cmake)

if(Python3_Interpreter_FOUND)
    add_test(NAME cli_io COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/test_cli.py $<TARGET_FILE:diff>)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_executable(test_io test_io.c ../cli/io.c)
    target_include_directories(test_io PRIVATE ../cli)
    target_link_libraries(test_io PRIVATE project_warnings)
    target_link_options(test_io PRIVATE
        -Wl,--wrap=read -Wl,--wrap=write -Wl,--wrap=fsync -Wl,--wrap=close)
    add_test(NAME io_failures COMMAND test_io)
endif()
