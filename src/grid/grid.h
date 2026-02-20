#pragma once

#include "grid_point.h"
#include "uniform_axis.h"
#include "grid_point.h"

namespace numerical_sandbox {

// Template-based Mesh
template <std::size_t SpatialDimension>
class Grid {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Grid only supports dimensions 1, 2, or 3.");
 public:
  virtual ~Grid() = default;
  //std::size_t SpatialDimension() const { return spatial_dimension_; }
  virtual std::size_t NumPoints() const = 0;

private:
  static constexpr std::size_t spatial_dimension_ = SpatialDimension;
};

// Template-based StructuredGrid
template <std::size_t SpatialDimension>
class StructuredGrid : public Grid<SpatialDimension> {
};

// 1D specialization
template <>
class StructuredGrid<1> : public Grid<1> {
 public:
  StructuredGrid() = default;
  virtual ~StructuredGrid() = default;
};

//// 2D specialization
//template <>
//class StructuredGrid<2> : public Grid<2> {
// public:
//  virtual ~StructuredGrid() = default;
//};
//
//// 3D specialization
//template <>
//class StructuredGrid<3> : public Grid<3> {
// public:
//  virtual ~StructuredGrid() = default;
//};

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