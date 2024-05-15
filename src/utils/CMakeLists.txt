#add_library(utils utils.h)
#target_include_directories(utils INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(
  utils_test
  utils_test.cc
)

target_link_libraries(
  utils_test
  GTest::gtest_main
)

gtest_discover_tests(utils_test)