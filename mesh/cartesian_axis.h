#ifndef NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_
#define NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_

namespace numerical_sandbox {

class CartesianAxis {
public:
    CartesianAxis(std::vector<double> verts) : verts_(verts) {

    }

private:
  std::vector<double> verts_;

};

}

#endif  // NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_