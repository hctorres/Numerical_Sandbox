module;
#include <cstddef>

export module grid;

import grid_point;

namespace numerical_sandbox {

// Template-based Mesh
export template <std::size_t SpatialDimension>
class Grid {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Grid only supports dimensions 1, 2, or 3.");
 public:
  virtual ~Grid() = default;
  constexpr std::size_t GetSpatialDimension() const { return spatial_dimension_; }
  virtual std::size_t NumPoints() const = 0;

private:
  static constexpr std::size_t spatial_dimension_ = SpatialDimension;
};

// 1D specialization
export template <>
class Grid<1> {
 public:
  Grid() = default;
  virtual ~Grid() = default;

  constexpr std::size_t GetSpatialDimension() const { return 1; }
  virtual std::size_t NumPoints() const = 0;
  virtual GridPoint<1> Point(std::size_t i) const = 0;
  virtual bool ValidIndex(std::size_t i) const = 0;
};

// 2D specialization
export template <>
class Grid<2> {
 public:
  Grid() = default;
  virtual ~Grid() = default;

  constexpr std::size_t GetSpatialDimension() const { return 2; }
  virtual std::size_t NumPoints() const = 0;
  // Mabybe add a way to get flat indexing for non-structured grids here? Or maybe just do that in unstructured grids?
  //virtual GridPoint<2> Point(std::size_t i) const = 0;
  //virtual bool ValidIndex(std::size_t i) const = 0;
};

}  // namespace numerical_sandbox   