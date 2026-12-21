add_library(differentiator STATIC
    differentiator.c
    common/error.c
    ast/diff_tree.c
    frontend/lexer.c
    frontend/parser.c
    middleend/optimizations.c
    middleend/algebra.c
    backend/differentiation.c
    backend/printer.c
    $<$<CONFIG:Debug>:debug/dump.c>
)

target_compile_definitions(differentiator PRIVATE $<$<CONFIG:Debug>:DIFF_DEBUG>)
target_include_directories(differentiator PUBLIC ../include PRIVATE .)

target_link_libraries(differentiator PRIVATE project_warnings clibs::dyn_arr)

if(UNIX)
    target_link_libraries(differentiator PRIVATE m)
endif()
