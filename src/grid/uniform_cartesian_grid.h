#pragma once

#include "grid_point.h"
#include "uniform_axis.h"
#include "cartesian_grid.h"

namespace numerical_sandbox {

template <std::size_t SpatialDimension>
class UniformCartesianGrid : public CartesianGrid<SpatialDimension> {
public:
    virtual ~UniformCartesianGrid() = default;
private:
    std::array<UniformAxis, SpatialDimension> uniform_axes_;
};

template <>
class UniformCartesianGrid<1> : public CartesianGrid<1> {
public:
    UniformCartesianGrid(const double x_min, const double x_max, const std::size_t n_steps_x)
        : uniform_axes_({UniformAxis(x_min, x_max, n_steps_x)}) {}

    GridPoint<1> Point(std::size_t i) const {
        return GridPoint<1>(uniform_axes_[0].Point(i));
    }

    bool ValidIndex(std::size_t i) const { return uniform_axes_[0].ValidIndex(i); }

    double Dx() const { return uniform_axes_[0].StepSize(); }

    double Dx(std::size_t i) const { 
        if (!ValidIndex(i)) {
            throw std::out_of_range("Index out of range.");
        }
        return Dx(); 
    }

    std::size_t NumPoints() const override { return uniform_axes_[0].NumPoints(); }

private:
    std::array<UniformAxis, 1> uniform_axes_;
};

}  // namespace numerical_sandbox   