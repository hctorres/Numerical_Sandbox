add_library(utils utils.h)
target_include_directories(utils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(utils PROPERTIES LINKER_LANGUAGE CXX) # To avoid CMake warning about no language specified since this is a header-only library for now.
set_strict_target_flags(utils)

add_gtest(utils_test.cpp)