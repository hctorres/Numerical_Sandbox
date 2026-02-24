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
    virtual ~CartesianGrid() = default;

};

}  // namespace numerical_sandbox   