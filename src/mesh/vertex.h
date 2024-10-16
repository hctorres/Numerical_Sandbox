#ifndef NUMERICAL_SANDBOX_MESH_VERTEX_H_
#define NUMERICAL_SANDBOX_MESH_VERTEX_H_

#include <vector>

namespace numerical_sandbox {

class Vertex {
 public:

  Vertex(double x, double y, double z);

  double x, y, z;

 private:
  //std::vector<double> verts_;

};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_MESH_VERTEX_H_