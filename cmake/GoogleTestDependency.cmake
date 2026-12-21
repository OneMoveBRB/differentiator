find_package(GTest 1.11 CONFIG QUIET)

if(NOT TARGET GTest::gtest_main)
    include(FetchContent)

    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()

    set(BUILD_GMOCK OFF)
    set(INSTALL_GTEST OFF)

    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
        URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
    )

    FetchContent_MakeAvailable(googletest)
endif()

