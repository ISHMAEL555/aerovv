# Model validation tests for the simulation (test equipment).
include(GoogleTest)

add_executable(model_tests test_models.cpp)
target_link_libraries(model_tests PRIVATE aerovv_sim_models GTest::gtest_main)
gtest_discover_tests(model_tests)
