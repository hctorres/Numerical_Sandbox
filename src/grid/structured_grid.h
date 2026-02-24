#pragma once

#include "grid.h"

namespace numerical_sandbox {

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