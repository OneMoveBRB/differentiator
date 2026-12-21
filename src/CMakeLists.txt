add_library(differentiator STATIC
    differentiator.c
    ast/diff_tree.c
    frontend/parser.c
    middleend/optimizations.c
    backend/differentiation.c
    backend/printer.c
    debug/dump.c
)
target_include_directories(differentiator PUBLIC ../include PRIVATE .)
target_link_libraries(differentiator PRIVATE project_warnings clibs::dyn_arr)
if(UNIX)
    target_link_libraries(differentiator PRIVATE m)
endif()
