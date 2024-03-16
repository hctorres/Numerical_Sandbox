#ifndef NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_
#define NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_

namespace numerical_sandbox {

class CartesianAxis {
public:
    CartesianAxis(std::vector<double> verts);

    std::size_t NVerts(void);

    std::size_t NCells(void);

private:
  std::vector<double> verts_;

};

}

#endif  // NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_