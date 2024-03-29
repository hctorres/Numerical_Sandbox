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

target_link_libraries(0_structured_mesh Mesh)

#target_include_directories(0_structured_mesh PRIVATE ../mesh)
#target_include_directories(0_structured_mesh PRIVATE ../utils)
