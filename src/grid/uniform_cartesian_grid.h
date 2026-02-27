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
        : CartesianGrid<1>(n_steps_x+1), uniform_axes_({UniformAxis(x_min, x_max, n_steps_x)}) {}

    // Grid interface methods
    GridPoint<1> Point(std::size_t i) const override final{
        return GridPoint<1>(uniform_axes_[0].Point(i));
    }

    // CartesianGrid interface methods
    // Find the distance between the point at index i and the next point (i+1). 
    double Dx(std::size_t i) const override final { 
        if ( !ValidIndex(i) || !ValidIndex(i+1)) {
            throw std::out_of_range("Index out of range.");
        }
        return Dx(); 
    }

    // UniformCartesianGrid specific methods
    double Dx() const { return uniform_axes_[0].StepSize(); }

    auto Indices() const {
        return uniform_axes_[0].Indices();
    }

    //auto Points() const {
    //  return uniform_axes_[0].Points();
    //}
    

private:
    std::array<UniformAxis, 1> uniform_axes_;
};

}  // namespace numerical_sandbox   