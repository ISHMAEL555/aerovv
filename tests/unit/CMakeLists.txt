include(FetchContent)

# GoogleTest pinned to a release tarball and its SHA-256 hash, so every build
# (local and CI) uses byte-identical test-framework source.
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
  URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# Requirement-based unit and software-integration tests of src/fsw (LLR level).
add_executable(unit_tests
  test_validation.cpp
  test_monitor_mode.cpp
  test_controller_display.cpp
  test_pcf.cpp)
target_link_libraries(unit_tests PRIVATE aerovv_fsw GTest::gtest_main)
gtest_discover_tests(unit_tests)
