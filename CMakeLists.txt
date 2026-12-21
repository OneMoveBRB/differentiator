cmake_minimum_required(VERSION 3.20)

project(differentiator VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

option(DIFF_SANITIZE "Enable ASan and UBSan with GCC or Clang" OFF)

add_library(project_warnings INTERFACE)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(project_warnings INTERFACE -Wall -Wextra -Wpedantic)

    if(DIFF_SANITIZE)
        target_compile_options(project_warnings INTERFACE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(project_warnings INTERFACE -fsanitize=address,undefined)
    endif()
endif()

add_subdirectory(libs)
add_subdirectory(src)

add_executable(diff
    cli/main.c
    cli/io.c
)

target_link_libraries(diff PRIVATE differentiator project_warnings)

if(BUILD_TESTING)
    enable_language(CXX)
    add_subdirectory(tests)
endif()
