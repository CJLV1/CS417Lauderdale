cmake_minimum_required(VERSION 3.16)
project(Assignment4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BACKEND src/Department.cpp src/Store.cpp)

add_executable(store_app src/main.cpp ${BACKEND})
add_executable(store_tests tests/tests.cpp ${BACKEND})
target_include_directories(store_tests PRIVATE src)

enable_testing()
add_test(NAME store_tests COMMAND store_tests)

foreach(t store_app store_tests)
    if (MSVC)
        target_compile_options(${t} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra -pedantic -Wshadow)
    endif()
endforeach()
