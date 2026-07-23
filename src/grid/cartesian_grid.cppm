module;
#include <array>
#include <cstddef>

export module cartesian_grid;

import structured_grid;

namespace numerical_sandbox {

// One coordinate family. Inherits the structured topology and variable-
// spacing surface from StructuredGrid<SpatialDimension>; contributes only the
// Cartesian-named aliases (X/Y/Z point counts, Dx/Dy/Dz spacing). Sibling
// subclasses of StructuredGrid (SphericalGrid, CylindricalGrid) would
// contribute their own alias sets (Dr/Dtheta/Dphi, Dr/Dtheta/Dz) over the
// same Spacing<Axis>(i) API.
//
// NOTE: no no-arg Dx()/Dy()/Dz() here — those presume uniformity and live
// only on uniform leaves.
//
// Point() is still pure virtual here — coordinate mapping is implemented at
// the concrete leaf.
export template <std::size_t SpatialDimension>
  requires(SpatialDimension >= 1 && SpatialDimension <= 3)
class CartesianGrid : public StructuredGrid<SpatialDimension> {
 public:
  explicit CartesianGrid(
      std::array<std::size_t, SpatialDimension> num_points_per_axis,
      std::array<AxisTopology, SpatialDimension> topology = {})
      : StructuredGrid<SpatialDimension>(num_points_per_axis, topology) {}

  // Cartesian-named per-axis point count aliases (forward to the
  // coordinate-neutral NumPoints<Axis>() on StructuredGrid).
  std::size_t NumPointsX() const
    requires(SpatialDimension >= 1)
  {
    return this->template NumPoints<0>();
  }
  std::size_t NumPointsY() const
    requires(SpatialDimension >= 2)
  {
    return this->template NumPoints<1>();
  }
  std::size_t NumPointsZ() const
    requires(SpatialDimension >= 3)
  {
    return this->template NumPoints<2>();
  }

  // Cartesian-named spacing aliases (forward to the coordinate-neutral
  // Spacing<Axis>(i) on StructuredGrid).
  double Dx(std::size_t i) const
    requires(SpatialDimension >= 1)
  {
    return this->template Spacing<0>(i);
  }
  double Dy(std::size_t j) const
    requires(SpatialDimension >= 2)
  {
    return this->template Spacing<1>(j);
  }
  double Dz(std::size_t k) const
    requires(SpatialDimension >= 3)
  {
    return this->template Spacing<2>(k);
  }
};

}  // namespace numerical_sandbox
