#include <iostream>

#include "structured_mesh.h"

using namespace numerical_sandbox;

int main() {

  StructuredMesh mesh(0,1,10);
  
  std::cout << "Nverts = " << mesh.NVerts() << std::endl;

  for (std::size_t vertex_index = 0; vertex_index < mesh.NVerts(); ++vertex_index) {
      std::cout << " " << mesh.Vertex(vertex_index);
  }
  std::cout << std::endl;

  for (std::size_t cell_index = 0; cell_index < mesh.NCells(); ++cell_index) {
      std::cout << " " << mesh.CellCenter(cell_index);
  }
  std::cout << std::endl;

  mesh.Write("mesh.h5");

  return 0;
}