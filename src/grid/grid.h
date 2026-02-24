#pragma once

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


}  // namespace numerical_sandbox   