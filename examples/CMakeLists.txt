add_executable(
  0_structured_mesh
  0_structured_mesh.cc
)

#add_executable(
#  0_structured_mesh
#  0_structured_mesh.cc
#  ../mesh/structured_mesh.h
#  ../mesh/structured_mesh.cc
#  ../utils/utils.h
#)

# TODO remvoe hdf5 after field is working insided of mesh
find_package(HDF5 REQUIRED COMPONENTS C)

target_link_libraries(0_structured_mesh
                      Mesh
                      HDF5::HDF5)

#target_include_directories(0_structured_mesh PRIVATE ../mesh)
#target_include_directories(0_structured_mesh PRIVATE ../utils)

target_include_directories(0_structured_mesh PRIVATE HDF5::HDF5)