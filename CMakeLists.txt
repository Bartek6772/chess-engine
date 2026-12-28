cmake_minimum_required(VERSION 3.28)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(chess)

enable_testing()

option(CHESS_SANITIZE "Enable ASan and UBSan" OFF)
option(CHESS_TSAN "Enable ThreadSanitizer" OFF)

if(CHESS_SANITIZE AND CHESS_TSAN)
    message(FATAL_ERROR "CHESS_SANITIZE and CHESS_TSAN can not be used together")
endif()

if(CHESS_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
endif()

if(CHESS_TSAN)
    add_compile_options(-fsanitize=thread)
    add_link_options(-fsanitize=thread)
endif()

add_subdirectory(src/engine)
add_subdirectory(src/cli)
add_subdirectory(src/gui)
add_subdirectory(tests/)

# set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O3 -g -fno-omit-frame-pointer")
