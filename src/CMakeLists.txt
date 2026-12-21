add_library(differentiator STATIC
    differentiator.c
    common/error.c
    ast/diff_tree.c

    frontend/lexer.c
    frontend/parser.c

    middleend/algebra.c
    middleend/optimizations.c

    backend/differentiation.c
    backend/printer.c

    $<$<CONFIG:Debug>:debug/dump.c>
)

target_compile_definitions(differentiator PRIVATE $<$<CONFIG:Debug>:DIFF_DEBUG>)

target_include_directories(differentiator
    PUBLIC  "${PROJECT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(differentiator PRIVATE project_warnings clibs::dyn_arr)

if(UNIX)
    target_link_libraries(differentiator PRIVATE m)
endif()
