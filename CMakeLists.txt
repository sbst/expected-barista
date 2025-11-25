cmake_minimum_required(VERSION 3.15)
project(MyApp CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(fmt REQUIRED)
find_package(tl-expected REQUIRED)

add_executable(MyApp src/main.cpp)
target_link_libraries(MyApp fmt::fmt tl::expected)
