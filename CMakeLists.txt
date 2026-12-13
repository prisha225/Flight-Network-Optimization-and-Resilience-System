cmake_minimum_required(VERSION 3.14)
project(flight_network CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra)
endif()

add_library(flightlib
  src/routing.cpp src/flow.cpp src/airport_flow.cpp
  src/resilience.cpp src/generator.cpp src/loader.cpp)
target_include_directories(flightlib PUBLIC include)

add_executable(flightnet src/main.cpp)
target_link_libraries(flightnet flightlib)

add_executable(stress_test bench/stress_test.cpp)
target_link_libraries(stress_test flightlib)

enable_testing()
foreach(t test_routing test_flow test_resilience)
  add_executable(${t} tests/${t}.cpp)
  target_include_directories(${t} PRIVATE tests)
  target_link_libraries(${t} flightlib)
  add_test(NAME ${t} COMMAND ${t})
endforeach()
