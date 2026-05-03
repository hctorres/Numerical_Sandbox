add_library(hdf5_helpers)
target_sources(hdf5_helpers
    PUBLIC
    FILE_SET CXX_MODULES FILES hdf5_helpers.cppm
)
target_link_libraries(hdf5_helpers PUBLIC HDF5::HDF5)
set_strict_target_flags(hdf5_helpers)

add_gtest(hdf5_helpers_test.cpp hdf5_helpers)
