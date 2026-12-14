# Flight software (docs/plans/standards.md coding standard): strict warnings as errors.
add_library(aerovv_fsw STATIC
  validation.cpp
  monitor.cpp
  mode_manager.cpp
  controller.cpp
  display_out.cpp
  pcf.cpp)
target_include_directories(aerovv_fsw PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(aerovv_fsw PRIVATE -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti)
