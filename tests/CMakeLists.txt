include("${PROJECT_SOURCE_DIR}/cmake/GoogleTestDependency.cmake")
include(GoogleTest)

function(add_diff_tests target)
    add_executable(${target} ${ARGN})

    target_compile_features(${target} PRIVATE cxx_std_17)
    target_link_libraries(${target} PRIVATE GTest::gtest_main project_warnings)

    gtest_discover_tests(${target}
        DISCOVERY_MODE PRE_TEST
        PROPERTIES TIMEOUT 15
        NO_PRETTY_VALUES
    )
endfunction()

add_diff_tests(diff_tests
    test_api.cpp
    test_ast.cpp
    test_latex.cpp
    test_numerical.cpp
    test_cli.cpp
    invalid_options.c
)

target_include_directories(diff_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(diff_tests PRIVATE differentiator)
target_compile_definitions(diff_tests PRIVATE
    DIFF_EXECUTABLE="$<TARGET_FILE:diff>"
    DIFF_EXAMPLES="${PROJECT_SOURCE_DIR}/examples"
    EXPECT_DUMPS=$<CONFIG:Debug>
)

add_dependencies(diff_tests diff)

# Keep linker wrappers out of the other tests.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_diff_tests(io_tests test_io.cpp ../cli/io.c)

    target_include_directories(io_tests PRIVATE "${PROJECT_SOURCE_DIR}/cli")
    target_link_options(io_tests PRIVATE
        LINKER:--wrap=read,--wrap=write,--wrap=fsync,--wrap=close
    )
endif()
