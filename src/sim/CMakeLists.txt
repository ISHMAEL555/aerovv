# Simulation models: test equipment (CLAUDE.md rule 5). Clean warnings, no -Werror.
add_library(aerovv_sim_models STATIC
  plant.cpp
  actuator.cpp
  dynamics.cpp
  sensors.cpp
  fault_injector.cpp)
target_include_directories(aerovv_sim_models PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(aerovv_sim_models PRIVATE -Wall -Wextra -Wpedantic)
