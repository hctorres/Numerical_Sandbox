module;
#include <cstddef>

export module cartesian_grid;

import structured_grid;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class CartesianGrid : public StructuredGrid<SpatialDimension> {
public:
    virtual ~CartesianGrid() = default;
};

// 1D specialization
export template <>
class CartesianGrid<1> : public StructuredGrid<1> {
public:
    CartesianGrid(std::size_t num_points_i) : StructuredGrid<1>(num_points_i) {}
    virtual ~CartesianGrid() = default;

    // CartesianGrid specific methods
    std::size_t NumPointsX() const { return NumPointsI(); }

    virtual double Dx(std::size_t i) const = 0;

};

// 2D specialization
export template <>
class CartesianGrid<2> : public StructuredGrid<2> {
public:    CartesianGrid(std::size_t num_points_i, std::size_t num_points_j) : StructuredGrid<2>(num_points_i, num_points_j) {}
    virtual ~CartesianGrid() = default;

    // CartesianGrid specific methods
    std::size_t NumPointsX() const { return NumPointsI(); }
    std::size_t NumPointsY() const { return NumPointsJ(); } 

    virtual double Dx(std::size_t i) const = 0;
    virtual double Dy(std::size_t j) const = 0; 
};

}  // namespace numerical_sandbox   