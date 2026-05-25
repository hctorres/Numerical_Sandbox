module;
#include <cstddef>
#include <ranges>

export module grid;

import grid_point;

namespace numerical_sandbox {

// Abstract grid base. Flat-index virtual interface — the only signature
// uniform across every SpatialDimension AND across structured/unstructured
// grids. Multi-index access and per-axis access live non-virtually on the
// StructuredGrid/CartesianGrid subtree (variadic templates and per-dim return
// types cannot be virtual).
export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class Grid {
 public:
  virtual ~Grid() = default;

  constexpr std::size_t GetSpatialDimension() const { return SpatialDimension; }

  virtual std::size_t NumPoints() const = 0;
  virtual GridPoint<SpatialDimension> Point(std::size_t flat_index) const = 0;
  virtual bool ValidIndex(std::size_t flat_index) const = 0;

  // Flat linear range — non-virtual, uniform, yields std::size_t. Works for
  // every grid kind because it only depends on NumPoints().
  auto Indices() const {
    return std::views::iota(std::size_t{0}, NumPoints());
  }
};

}  // namespace numerical_sandbox
