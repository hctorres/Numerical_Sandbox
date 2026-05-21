module;
#include <array>
#include <cstddef>
#include <stdexcept>

export module cartesian_grid;

import structured_grid;

namespace numerical_sandbox {

// One coordinate family. Adds the Cartesian coordinate mapping (Point() is
// still pure virtual here — implemented at the concrete leaf) and per-axis
// spacing. Spacing<K>() is the coordinate-neutral canonical; Dx()/Dy()/Dz()
// are Cartesian-only aliases living *here*, not on StructuredGrid. Future
// SphericalGrid<N> / CylindricalGrid<N> would be sibling subclasses of
// StructuredGrid<N> with their own alias sets.
export template <std::size_t N>
  requires (N >= 1 && N <= 3)
class CartesianGrid : public StructuredGrid<N> {
 public:
  explicit CartesianGrid(std::array<std::size_t, N> num_points_per_axis)
      : StructuredGrid<N>(num_points_per_axis) {}

  // Coordinate-neutral canonical: spacing along axis Axis.
  template <std::size_t Axis>
    requires (Axis < N)
  double Spacing() const { return SpacingAlong(Axis); }

  // Index-checked spacing-at-i along axis Axis. Throws if (i + 1) is not a
  // valid index along that axis (i.e. there is no "next point" to span).
  template <std::size_t Axis>
    requires (Axis < N)
  double Spacing(std::size_t i) const {
    if (i + 1 >= this->template NumPoints<Axis>()) {
      throw std::out_of_range("Spacing: axis index out of range.");
    }
    return SpacingAlong(Axis);
  }

  // Cartesian-named spacing aliases.
  double Dx() const requires (N >= 1) { return Spacing<0>(); }
  double Dy() const requires (N >= 2) { return Spacing<1>(); }
  double Dz() const requires (N >= 3) { return Spacing<2>(); }

  double Dx(std::size_t i) const requires (N >= 1) { return Spacing<0>(i); }
  double Dy(std::size_t j) const requires (N >= 2) { return Spacing<1>(j); }
  double Dz(std::size_t k) const requires (N >= 3) { return Spacing<2>(k); }

  // Cartesian-named per-axis point count aliases (forward to the
  // coordinate-neutral NumPoints<K>() on StructuredGrid<N>).
  std::size_t NumPointsX() const requires (N >= 1) { return this->template NumPoints<0>(); }
  std::size_t NumPointsY() const requires (N >= 2) { return this->template NumPoints<1>(); }
  std::size_t NumPointsZ() const requires (N >= 3) { return this->template NumPoints<2>(); }

 protected:
  // Runtime-axis virtual: keeps the per-axis surface non-virtual at the
  // template level while still dispatching to the concrete leaf for the
  // actual spacing values.
  virtual double SpacingAlong(std::size_t axis) const = 0;
};

}  // namespace numerical_sandbox
