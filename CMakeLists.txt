cmake_minimum_required(VERSION 3.16)
project(iwmc_stage3 LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Upstream tag v2.3.0 still publishes package version 2.2.0.
find_package(helib CONFIG REQUIRED)

add_executable(iwmc_bench main_bench.cpp)
target_compile_features(iwmc_bench PRIVATE cxx_std_17)
target_link_libraries(iwmc_bench PRIVATE helib)
add_executable(iwmc_server_pair server_pair.cpp)
target_compile_features(iwmc_server_pair PRIVATE cxx_std_17)
target_link_libraries(iwmc_server_pair PRIVATE helib)
target_compile_options(iwmc_server_pair PRIVATE -O3 -march=native)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(iwmc_bench PRIVATE -Wall -Wextra
    $<$<CONFIG:Release>:-O3>
    $<$<CONFIG:Release>:-march=native>)
endif()

enable_testing()
add_test(NAME plaintext_oracle COMMAND iwmc_bench --oracle)
add_test(NAME stage3_check COMMAND iwmc_bench --check)

add_executable(iwmc_cross cross_bench.cpp)
target_compile_features(iwmc_cross PRIVATE cxx_std_17)
target_link_libraries(iwmc_cross PRIVATE helib)
target_compile_options(iwmc_cross PRIVATE -Wall -Wextra
  $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)

add_executable(iwmc_projection bridge_projection.cpp)
target_compile_features(iwmc_projection PRIVATE cxx_std_17)
target_link_libraries(iwmc_projection PRIVATE helib)
target_compile_options(iwmc_projection PRIVATE -Wall -Wextra
  $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)

add_executable(iwmc_reduction reduction_audit.cpp)
target_compile_features(iwmc_reduction PRIVATE cxx_std_17)
target_link_libraries(iwmc_reduction PRIVATE helib)
target_compile_options(iwmc_reduction PRIVATE -Wall -Wextra
  $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)

find_path(IWMC_JSON_INCLUDE_DIR json.hpp
  PATHS "$ENV{HOME}/iwmc-helib-v2.3.0/dependencies/json")
if(IWMC_JSON_INCLUDE_DIR)
  add_executable(iwmc_witness bridge_witness.cpp)
  target_compile_features(iwmc_witness PRIVATE cxx_std_17)
  target_include_directories(iwmc_witness PRIVATE ${IWMC_JSON_INCLUDE_DIR})
  target_link_libraries(iwmc_witness PRIVATE helib)
  target_compile_options(iwmc_witness PRIVATE -Wall -Wextra
    $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)
endif()

add_executable(iwmc_sampler_compare sampler_compare.cpp)
target_compile_features(iwmc_sampler_compare PRIVATE cxx_std_17)
target_link_libraries(iwmc_sampler_compare PRIVATE helib)
target_compile_options(iwmc_sampler_compare PRIVATE -Wall -Wextra
  $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)

if(IWMC_JSON_INCLUDE_DIR AND EXISTS "$ENV{HOME}/iwmc-lazer/liblazer.a")
  add_executable(iwmc_project bridge_project.cpp bridge_xof.c)
  target_compile_features(iwmc_project PRIVATE cxx_std_17)
  target_include_directories(iwmc_project PRIVATE ${IWMC_JSON_INCLUDE_DIR} "$ENV{HOME}/iwmc-lazer")
  target_link_libraries(iwmc_project PRIVATE helib "$ENV{HOME}/iwmc-lazer/liblazer.a"
    "$ENV{HOME}/iwmc-lazer/third_party/hexl-development/build/hexl/lib/libhexl.a" mpfr gmp m)
  target_compile_options(iwmc_project PRIVATE -Wall -Wextra
    $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)
endif()

# ---- Stage 4: source-grounded security audit ------------------------------
# Gate DECRYPT and Gate AUTH are self-contained; they link HElib only.
add_executable(gate_decrypt stage4/gate_decrypt.cpp)
target_compile_features(gate_decrypt PRIVATE cxx_std_17)
target_include_directories(gate_decrypt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gate_decrypt PRIVATE helib)
target_compile_options(gate_decrypt PRIVATE -Wall -Wextra
  $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)

add_executable(gate_auth stage4/gate_auth.cpp)
target_compile_features(gate_auth PRIVATE cxx_std_17)
target_include_directories(gate_auth PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gate_auth PRIVATE helib)
target_compile_options(gate_auth PRIVATE -Wall -Wextra
  $<$<CONFIG:Release>:-O3> $<$<CONFIG:Release>:-march=native>)
