cmake_minimum_required(VERSION 3.20)
project(parallel_bfs_segtree LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(parlay
    GIT_REPOSITORY https://github.com/cmuparlay/parlaylib.git
    GIT_TAG 51017699dcc421f80479cdb238d3092233ad0d26
)
FetchContent_MakeAvailable(parlay)

add_compile_options(-Wall -Wextra -Wpedantic -march=native)
if(SANITIZER)
    add_compile_options(-O1 -g -fno-omit-frame-pointer -fsanitize=${SANITIZER})
    add_link_options(-fsanitize=${SANITIZER})
endif()

add_executable(seq src/bench.cpp)
add_executable(par src/bench.cpp)
add_executable(seq_test tests/test.cpp)
add_executable(par_test tests/test.cpp)
target_compile_definitions(seq PRIVATE PARLAY_SEQUENTIAL)
target_compile_definitions(seq_test PRIVATE PARLAY_SEQUENTIAL)

foreach(target seq par seq_test par_test)
    target_include_directories(${target} PRIVATE src)
    target_include_directories(${target} SYSTEM PRIVATE "${parlay_SOURCE_DIR}/include")
    target_link_libraries(${target} PRIVATE parlay)
endforeach()

enable_testing()
add_test(NAME sequential COMMAND seq_test)
foreach(workers 1 4)
    add_test(NAME workers_${workers} COMMAND par_test)
    set_tests_properties(workers_${workers} PROPERTIES ENVIRONMENT "PARLAY_NUM_THREADS=${workers}")
endforeach()
