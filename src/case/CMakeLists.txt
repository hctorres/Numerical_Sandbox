add_library(simulation_case)
target_sources(simulation_case
    PUBLIC
    FILE_SET CXX_MODULES FILES simulation_case.cppm
)
# The Case owns its HDF5 output handles (hid_t members), so it includes
# <hdf5.h> directly; hdf5_helpers carries HDF5::HDF5 through publicly.
target_link_libraries(simulation_case
    PUBLIC structured_domain field grid field_io grid_io hdf5_helpers
)
set_strict_target_flags(simulation_case)

add_gtest(simulation_case_test.cpp simulation_case)
