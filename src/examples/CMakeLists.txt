add_executable(
  0_grid_with_field
  0_grid_with_field.cpp
)
target_link_libraries(0_grid_with_field PRIVATE
                      grid
                      grid_io
                      field
                      field_io
                      hdf5_helpers
                      differential_operators
                      finite_difference
                      )

add_executable(
  1_periodic_advection
  1_periodic_advection.cpp
)
# The Case now owns the HDF5 layout, so the example no longer links the io
# modules directly.
target_link_libraries(1_periodic_advection PRIVATE
                      structured_domain
                      simulation_case
                      grid
                      field
                      differential_operators
                      finite_difference
                      )

#add_executable(
#  0_structured_mesh
#  0_structured_mesh.cc
#)
#
#target_include_directories(0_structured_mesh PUBLIC "${PROJECT_SOURCE_DIR}/field")
#
## TODO remove hdf5 after field is working insided of mesh
#find_package(HDF5 REQUIRED COMPONENTS C)
#target_include_directories(0_structured_mesh PRIVATE HDF5::HDF5)
#
#target_link_libraries(0_structured_mesh
#                      Mesh
#                      Case
#                      HDF5::HDF5)
#
#
#
#
#add_executable(
#  1_heat_equation
#  1_heat_equation.cpp
#)
#
#target_link_libraries(1_heat_equation
#                      Mesh
#                      Case
#                      HDF5::HDF5)