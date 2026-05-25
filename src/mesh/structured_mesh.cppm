module;
#include <algorithm>
#include <array>
#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <utility>

export module structured_mesh;

import mesh;

namespace numerical_sandbox {

// Coordinate-agnostic structured topology. Stores per-axis cell counts;
// implements the flat NCells/NVerts/NFaces virtuals from
// Mesh<SpatialDimension>. Coordinate mapping (Cartesian/spherical/cylindrical)
// lives downstream.
//
// Per-axis semantics:
//   NCells<Axis>() = n_Axis            (1D cell count along Axis)
//   NVerts<Axis>() = n_Axis + 1        (1D vertex count along Axis)
//   NFaces<Axis>() = (n_Axis + 1) * prod(n_j for j != Axis)
//                                       (TOTAL faces perpendicular to Axis)
// Cells and vertices have no orientation, so per-axis is the 1D-along-axis
// count. Faces in N-D have orientation, so the natural per-axis decomposition
// is per-orientation (faces with Axis-normal). In 1D all three collapse to
// n + 1 for NVerts<0>() and NFaces<0>(), and to n for NCells<0>().
export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class StructuredMesh : public Mesh<SpatialDimension> {
 public:
  explicit StructuredMesh(std::array<std::size_t, SpatialDimension> num_cells)
      : num_cells_(num_cells) {
    if (std::ranges::any_of(num_cells_,
                            [](std::size_t num_cells_along_axis) { return num_cells_along_axis == 0; })) {
      throw std::invalid_argument(
          "Number of cells in each dimension must be greater than 0.");
    }
  }

  // 1D convenience constructor.
  explicit StructuredMesh(std::size_t num_cells_i)
    requires (SpatialDimension == 1)
      : StructuredMesh(std::array<std::size_t, 1>{num_cells_i}) {}

  // Flat virtual overrides.
  std::size_t NCells() const override {
    std::size_t total = 1;
    for (std::size_t n : num_cells_) {
      total *= n;
    }
    return total;
  }

  std::size_t NVerts() const override {
    std::size_t total = 1;
    for (std::size_t n : num_cells_) {
      total *= (n + 1);
    }
    return total;
  }

  // NFaces() decomposes into a sum over each axis of NFaces<Axis>() — the
  // total number of faces perpendicular to that axis.
  std::size_t NFaces() const override {
    return [this]<std::size_t... Axis>(std::index_sequence<Axis...>) {
      return (this->template NFaces<Axis>() + ...);
    }(std::make_index_sequence<SpatialDimension>{});
  }

  // Per-axis cell count (1D-along-axis).
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  std::size_t NCells() const { return num_cells_[Axis]; }

  // Per-axis vertex count (1D-along-axis).
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  std::size_t NVerts() const { return num_cells_[Axis] + 1; }

  // Total faces perpendicular to Axis. Decomposes the total NFaces() by
  // orientation: NFaces() = sum over Axis of NFaces<Axis>().
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  std::size_t NFaces() const {
    std::size_t total = 1;
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      total *= (k == Axis) ? (num_cells_[k] + 1) : num_cells_[k];
    }
    return total;
  }

  // Coordinate-neutral per-axis aliases (I/J/K — index labels, not coordinate
  // names). Cartesian-named X/Y/Z aliases live on CartesianMesh.
  std::size_t NCellsI() const requires (SpatialDimension >= 1) { return NCells<0>(); }
  std::size_t NCellsJ() const requires (SpatialDimension >= 2) { return NCells<1>(); }
  std::size_t NCellsK() const requires (SpatialDimension >= 3) { return NCells<2>(); }

  std::size_t NVertsI() const requires (SpatialDimension >= 1) { return NVerts<0>(); }
  std::size_t NVertsJ() const requires (SpatialDimension >= 2) { return NVerts<1>(); }
  std::size_t NVertsK() const requires (SpatialDimension >= 3) { return NVerts<2>(); }

  std::size_t NFacesI() const requires (SpatialDimension >= 1) { return NFaces<0>(); }
  std::size_t NFacesJ() const requires (SpatialDimension >= 2) { return NFaces<1>(); }
  std::size_t NFacesK() const requires (SpatialDimension >= 3) { return NFaces<2>(); }

 private:
  std::array<std::size_t, SpatialDimension> num_cells_;
};

}  // namespace numerical_sandbox
