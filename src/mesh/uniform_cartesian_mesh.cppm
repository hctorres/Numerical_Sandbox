module;
#include <cstddef>
#include <stdexcept>

export module uniform_cartesian_mesh;

import cartesian_mesh;
import uniform_cartesian_grid;
import grid_point;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class UniformCartesianMesh : public CartesianMesh<SpatialDimension> {
public:
    virtual ~UniformCartesianMesh() = default;
private:    
    UniformCartesianGrid<SpatialDimension> vertex_grid_;
};

// 1D specialization
export template <>
class UniformCartesianMesh<1> : public CartesianMesh<1> {
public:
    UniformCartesianMesh(double x_min, double x_max, std::size_t n_cell) : CartesianMesh<1>(n_cell), vertex_grid_(x_min, x_max, n_cell) {
        if (x_max <= x_min) {
            throw std::invalid_argument("x_max must be greater than x_min.");
        }
        if (n_cell == 0) {
            throw std::invalid_argument("n_cell must be greater than 0.");
        }
    }

    // CartesianMesh specific methods
    GridPoint<1> Vertex(std::size_t i) const {
        if (!ValidVertexIndex(i)) {
            throw std::out_of_range("Index out of range.");
        }
        return vertex_grid_.Point(i);
    }

private:
    UniformCartesianGrid<1> vertex_grid_;

};

}  // namespace numerical_sandbox   