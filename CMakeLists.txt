cmake_minimum_required(VERSION 3.25)

project(AeroVV
  VERSION 0.0.0
  DESCRIPTION "Pitch-control function with fault monitoring, verified software-in-the-loop"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_subdirectory(src/fsw)
add_subdirectory(src/sim)
add_subdirectory(tests/unit)
add_subdirectory(tests/sim)
add_subdirectory(tests/analysis)
