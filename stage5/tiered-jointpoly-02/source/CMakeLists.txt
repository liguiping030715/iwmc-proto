cmake_minimum_required(VERSION 3.16)
project(tiered LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
find_package(helib CONFIG REQUIRED)
add_executable(tiered_stock tiered_stock.cpp)
target_link_libraries(tiered_stock PRIVATE helib)
add_executable(tiered_raw tiered_raw.cpp)
target_link_libraries(tiered_raw PRIVATE helib)

add_executable(tiered_fixed tiered_fixed.cpp)
target_link_libraries(tiered_fixed PRIVATE helib)

add_executable(tiered_trace tiered_trace.cpp)
target_link_libraries(tiered_trace PRIVATE helib)
