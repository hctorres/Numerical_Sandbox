module;
#include <array>
#include <cstddef>

export module cartesian_mesh;

import structured_mesh;

namespace numerical_sandbox {

// One coordinate family. Inherits the structured topology and adds
// Cartesian-named per-axis aliases. Sibling subclasses of
// StructuredMesh<SpatialDimension> would expose their own coordinate-family
// aliases (e.g. NCellR/NCellTheta).
export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class CartesianMesh : public StructuredMesh<SpatialDimension> {
 public:
  explicit CartesianMesh(std::array<std::size_t, SpatialDimension> num_cells)
      : StructuredMesh<SpatialDimension>(num_cells) {}

  // 1D convenience constructor.
  explicit CartesianMesh(std::size_t num_cells_x)
    requires (SpatialDimension == 1)
      : StructuredMesh<SpatialDimension>(num_cells_x) {}

  // Cartesian-named per-axis aliases (forward to the coordinate-neutral
  // NCells<Axis>/NVerts<Axis>/NFaces<Axis> on StructuredMesh).
  std::size_t NCellX() const requires (SpatialDimension >= 1) { return this->template NCells<0>(); }
  std::size_t NCellY() const requires (SpatialDimension >= 2) { return this->template NCells<1>(); }
  std::size_t NCellZ() const requires (SpatialDimension >= 3) { return this->template NCells<2>(); }

  std::size_t NVertX() const requires (SpatialDimension >= 1) { return this->template NVerts<0>(); }
  std::size_t NVertY() const requires (SpatialDimension >= 2) { return this->template NVerts<1>(); }
  std::size_t NVertZ() const requires (SpatialDimension >= 3) { return this->template NVerts<2>(); }

  std::size_t NFaceX() const requires (SpatialDimension >= 1) { return this->template NFaces<0>(); }
  std::size_t NFaceY() const requires (SpatialDimension >= 2) { return this->template NFaces<1>(); }
  std::size_t NFaceZ() const requires (SpatialDimension >= 3) { return this->template NFaces<2>(); }
};

}  // namespace numerical_sandbox
