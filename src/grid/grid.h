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

}  // namespace numerical_sandbox   