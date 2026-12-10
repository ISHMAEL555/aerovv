# Analyses justifying flight-software constants (Phase 4).
include(GoogleTest)

add_executable(analysis_tests test_analysis.cpp)
target_link_libraries(analysis_tests PRIVATE aerovv_fsw aerovv_sim_models GTest::gtest_main)
gtest_discover_tests(analysis_tests)
