#pragma once

#include "structured_grid.h"
#include "grid_point.h"

namespace numerical_sandbox {

template <std::size_t SpatialDimension>
class CartesianGrid : public StructuredGrid<SpatialDimension> {
public:
    virtual ~CartesianGrid() = default;
};

// 1D specialization
template <>
class CartesianGrid<1> : public StructuredGrid<1> {
public:
    CartesianGrid(std::size_t num_points_i) : StructuredGrid<1>(num_points_i) {}
    virtual ~CartesianGrid() = default;

    // CartesianGrid specific methods
    std::size_t NumPointsX() const { return NumPointsI(); }

    virtual double Dx(std::size_t i) const = 0;

};

}  // namespace numerical_sandbox   