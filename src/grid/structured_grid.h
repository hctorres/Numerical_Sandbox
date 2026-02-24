#pragma once

#include "grid.h"

namespace numerical_sandbox {

// Template-based StructuredGrid
template <std::size_t SpatialDimension>
class StructuredGrid : public Grid<SpatialDimension> {
 public:
  virtual ~StructuredGrid() = default;
};

// 1D specialization
template <>
class StructuredGrid<1> : public Grid<1> {
 public:
  StructuredGrid(std::size_t num_points_i) : num_points_i_(num_points_i) {}
  virtual ~StructuredGrid() = default;

  // From Grid interface
  std::size_t NumPoints() const override final { return NumPointsI(); }
  bool ValidIndex(std::size_t i) const override final { return i < NumPointsI(); }

  // Additional methods specific to 1D structured grids
  std::size_t NumPointsI() const { return num_points_i_; }

 private:
  std::size_t num_points_i_;  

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