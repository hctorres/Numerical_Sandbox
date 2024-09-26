add_executable(
  0_structured_mesh
  0_structured_mesh.cc
)

target_include_directories(0_structured_mesh PUBLIC "${PROJECT_SOURCE_DIR}/field")

# TODO remove hdf5 after field is working insided of mesh
find_package(HDF5 REQUIRED COMPONENTS C)
target_include_directories(0_structured_mesh PRIVATE HDF5::HDF5)

target_link_libraries(0_structured_mesh
                      Mesh
                      Case
                      HDF5::HDF5)
