cmake_minimum_required(VERSION 3.16)
project(TaskFlow LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

add_library(taskflow_core
    src/config.cpp
    src/validator.cpp
    src/logger.cpp
    src/manager.cpp
    src/storage.cpp
    src/analytics.cpp
    src/cli.cpp
)
target_include_directories(taskflow_core PUBLIC include)

add_executable(taskflow_cli main.cpp)
target_link_libraries(taskflow_cli PRIVATE taskflow_core)

add_executable(taskflow_tests tests/test_runner.cpp)
target_link_libraries(taskflow_tests PRIVATE taskflow_core)

add_executable(taskflow_benchmark benchmark.cpp)
target_link_libraries(taskflow_benchmark PRIVATE taskflow_core)

enable_testing()
add_test(NAME taskflow_cpp_tests COMMAND taskflow_tests)
