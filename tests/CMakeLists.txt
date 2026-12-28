include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(
    engine_tests 
    tests_board.cpp
    tests_evaluation.cpp
    tests_fen.cpp
    tests_move_gen.cpp
    tests_random.cpp
    tests_search.cpp
    tests_see.cpp
    tests_transposition_table.cpp
)

target_link_libraries(
    engine_tests 
    GTest::gtest_main
    engine
)

include(GoogleTest)
# Generating magics makes startup slow in debug, default limit is 5 seconds
gtest_discover_tests(engine_tests DISCOVERY_TIMEOUT 60)

set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O3 -g -fno-omit-frame-pointer")