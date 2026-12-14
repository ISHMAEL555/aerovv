# Simulation models: test equipment (docs/plans/standards.md rule 5). Clean warnings, no -Werror.
add_library(aerovv_sim_models STATIC
  plant.cpp
  actuator.cpp
  dynamics.cpp
  sensors.cpp
  fault_injector.cpp)
target_include_directories(aerovv_sim_models PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(aerovv_sim_models PRIVATE -Wall -Wextra -Wpedantic)

# JSON parser for scenario files, pinned by URL and SHA-256 (test equipment only).
include(FetchContent)
FetchContent_Declare(
  nlohmann_json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(aerovv_sim sim_main.cpp)
target_link_libraries(aerovv_sim PRIVATE aerovv_sim_models aerovv_fsw nlohmann_json::nlohmann_json)
target_compile_options(aerovv_sim PRIVATE -Wall -Wextra -Wpedantic)
