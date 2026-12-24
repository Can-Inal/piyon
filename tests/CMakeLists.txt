include(FetchContent)

# GoogleTest dependency
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.16.0
    GIT_SHALLOW TRUE
)

# Windows runtime compatibility
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

# Disable GoogleTest installation
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Test executable
add_executable(piyon_tests
    board_test.cpp
    attacks_test.cpp
    move_test.cpp
    position_test.cpp
    perft_test.cpp
)

target_link_libraries(piyon_tests PRIVATE
    piyon_core
    GTest::gtest_main
)

# Register tests with CTest
include(GoogleTest)

gtest_discover_tests(piyon_tests)
